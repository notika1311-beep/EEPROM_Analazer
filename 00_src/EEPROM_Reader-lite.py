import sys
import time
import os
import serial
import serial.tools.list_ports
import re
import threading
import html
import openpyxl  # Replaced pandas with openpyxl for lightweight execution
import struct
from PyQt6.QtWidgets import (QApplication, QMainWindow, QWidget, QVBoxLayout, 
                             QHBoxLayout, QListWidget, QTableWidget, QTableWidgetItem,
                             QPushButton, QLabel, QLineEdit, QSplitter, 
                             QComboBox, QTextEdit, QFileDialog, QMessageBox, QInputDialog, QProgressBar,
                             QCheckBox,
                             QTabWidget)
from PyQt6.QtCore import QThread, pyqtSignal, Qt, QSettings, QEvent
from PyQt6.QtGui import QColor, QFont, QIcon

try:
    from version import APP_NAME, APP_VERSION
except Exception:
    APP_NAME = "AMI EEPROM Analyzer & Writer (Lightweight)"
    APP_VERSION = "0.0.0"

class SerialWorker(QThread):
    line_received = pyqtSignal(str)
    log_signal = pyqtSignal(str)
    connection_status = pyqtSignal(bool)

    def __init__(self, port, baud=921600):
        super().__init__()
        self.port, self.baud = port, baud
        self.ser, self.is_running = None, False
        self.tx_lock = threading.Lock()
        self.needs_wakeup = True
        self.last_tx_time = 0.0
        self.xmodem_active = False
        self.rx_stash = bytearray()

        self.XMODEM_STX = 0x02
        self.XMODEM_SOH = 0x01
        self.XMODEM_ACK = 0x06
        self.XMODEM_NAK = 0x15
        self.XMODEM_EOT = 0x04
        self.XMODEM_CAN = 0x18
        self.XMODEM_PACKET_SIZE = 1024
        self.XMODEM_PACKET_SIZE_128 = 128

    def run(self):
        try:
            self.ser = serial.Serial(
                port=self.port,
                baudrate=self.baud,
                timeout=0.1,
                write_timeout=None,
                bytesize=serial.EIGHTBITS,
                parity=serial.PARITY_NONE,
                stopbits=serial.STOPBITS_ONE,
                rtscts=False,
                dsrdtr=False,
                xonxoff=False,
            )
            if self.ser.is_open:
                # Keep control lines disabled like AlphaDM to avoid bootloader side effects.
                try:
                    self.ser.setDTR(False)
                    self.ser.setRTS(False)
                except Exception:
                    pass
                self.ser.reset_input_buffer()
                self.ser.reset_output_buffer()
                self.rx_stash.clear()
                self.is_running = True
                self.connection_status.emit(True)
                self.log_signal.emit(f"SYSTEM: {self.port} connected")
                while self.is_running:
                    if self.xmodem_active:
                        time.sleep(0.001)
                        continue
                    if self.ser.in_waiting:
                        line = self.ser.readline().decode('utf-8', errors='ignore').strip()
                        if line:
                            self.line_received.emit(line)
                            self.log_signal.emit(f"    ← {line}")
                    time.sleep(0.001)
        except Exception as e:
            self.log_signal.emit(f"ERROR: {e}")
            self.connection_status.emit(False)
        finally:
            if self.ser: self.ser.close()

    def send_cmd(self, cmd):
        if self.ser and self.ser.is_open:
            now = time.time()
            clean_cmd = cmd.strip()
            with self.tx_lock:
                # Some targets need a bare ENTER after idle/attach before accepting a full command.
                if clean_cmd and (self.needs_wakeup or (now - self.last_tx_time) > 1.0):
                    self.ser.write(b"\r\n")
                    self.ser.flush()
                    time.sleep(0.02)
                    self.needs_wakeup = False

                payload = b"\r\n" if not clean_cmd else f"{clean_cmd}\r\n".encode()
                self.ser.write(payload)
                self.ser.flush()
                self.last_tx_time = time.time()

            self.log_signal.emit(f"▶ {clean_cmd if clean_cmd else '<ENTER>'}")

    def _crc16_xmodem(self, data):
        crc = 0
        for b in data:
            crc = ((crc >> 8) | ((crc << 8) & 0xFFFF)) & 0xFFFF
            crc ^= b
            crc ^= (crc & 0xFF) >> 4
            crc ^= (crc << 12) & 0xFFFF
            crc ^= ((crc & 0xFF) << 5) & 0xFFFF
        return crc & 0xFFFF

    def _read_byte(self):
        if self.rx_stash:
            b = self.rx_stash[0]
            del self.rx_stash[0]
            return b
        raw = self.ser.read(1)
        if raw:
            return raw[0]
        return None

    def _pushback_bytes(self, data):
        if not data:
            return
        self.rx_stash = bytearray(data) + self.rx_stash

    def _consume_if_cm3_prompt_after_c(self):
        # If 'C' is followed by "M3 >", it's likely the "CM3 >" prompt, not XMODEM 'C'.
        old_timeout = self.ser.timeout
        look = bytearray()
        try:
            self.ser.timeout = 0.01
            for _ in range(4):
                b = self.ser.read(1)
                if not b:
                    break
                look.extend(b)
        finally:
            self.ser.timeout = old_timeout
        if look.startswith(b"M3 >"):
            return True
        self._pushback_bytes(look)
        return False

    def _read_text_window(self, timeout_sec):
        t_end = time.time() + timeout_sec
        out = bytearray()
        while time.time() < t_end and self.is_running:
            code = self._read_byte()
            if code is None:
                time.sleep(0.001)
                continue
            if code in (9, 10, 13) or 32 <= code <= 126:
                out.append(code)
        return out.decode("ascii", errors="ignore")

    def _wait_byte(self, code, timeout_sec):
        t_end = time.time() + timeout_sec
        while time.time() < t_end and self.is_running:
            got = self._read_byte()
            if got is not None and got == code:
                return True
            time.sleep(0.001)
        return False

    def _wait_ack_or_nak(self, timeout_sec):
        t_end = time.time() + timeout_sec
        while time.time() < t_end and self.is_running:
            code = self._read_byte()
            if code is not None:
                if code == self.XMODEM_ACK:
                    return "ACK"
                if code == self.XMODEM_NAK:
                    return "NAK"
                if code == self.XMODEM_CAN:
                    return "CAN"
                if code == ord("C"):
                    if self._consume_if_cm3_prompt_after_c():
                        continue
                    return "CRC_REQ"
            time.sleep(0.001)
        return None

    def _wait_char(self, ch, timeout_sec):
        target = ord(ch)
        t_end = time.time() + timeout_sec
        while time.time() < t_end and self.is_running:
            got = self._read_byte()
            if got is not None and got == target:
                return True
            time.sleep(0.001)
        return False

    def _wait_xmodem_start(self, timeout_sec):
        t_end = time.time() + timeout_sec
        while time.time() < t_end and self.is_running:
            code = self._read_byte()
            if code is not None:
                if code == ord("C"):
                    if self._consume_if_cm3_prompt_after_c():
                        continue
                    return "crc"
                if code == self.XMODEM_NAK:
                    return "checksum"
            time.sleep(0.001)
        return None

    def _build_xmodem_packet(self, block_no, payload, packet_size, use_crc):
        header = self.XMODEM_STX if packet_size == self.XMODEM_PACKET_SIZE else self.XMODEM_SOH
        pkt = bytearray()
        pkt.append(header)
        pkt.append(block_no & 0xFF)
        pkt.append((~block_no) & 0xFF)
        pkt.extend(payload)
        if use_crc:
            crc = self._crc16_xmodem(payload)
            pkt.append((crc >> 8) & 0xFF)
            pkt.append(crc & 0xFF)
        else:
            pkt.append(sum(payload) & 0xFF)
        return pkt

    def send_file(self, file_path, xmodem_cmd=""):
        if not (self.ser and self.ser.is_open):
            raise RuntimeError("Serial not connected")
        with open(file_path, "rb") as f:
            fw = f.read()
        total = len(fw)
        if total == 0:
            raise RuntimeError("Firmware file is empty")

        with self.tx_lock:
            prev_timeout = self.ser.timeout
            self.xmodem_active = True
            try:
                self.log_signal.emit(f"SYSTEM: FW upload start ({total} bytes), mode=XMODEM")
                self.ser.timeout = 0.05
                # Let the reader thread leave any ongoing readline() call first.
                time.sleep(0.15)
                try:
                    self.ser.cancel_read()
                except Exception:
                    pass
                self.ser.reset_input_buffer()
                self.rx_stash.clear()

                cmd = (xmodem_cmd or "").strip()
                did_probe_enter = False
                if not cmd:
                    # Probe loader prompt first. In CM3 loader, prompt contains 'C' and can be
                    # mistaken as XMODEM start unless we issue an explicit xmodem command.
                    self.ser.write(b"\r")
                    self.ser.flush()
                    self.log_signal.emit("▶ <ENTER>")
                    did_probe_enter = True
                    probe_txt = self._read_text_window(0.8).upper()
                    if "CM3 >" in probe_txt:
                        cmd = "flash xmodem"
                        self.log_signal.emit("SYSTEM: CM3 prompt detected, auto command=flash xmodem")

                if cmd:
                    # AlphaDM behavior: send command, wait 200ms, flush, then wait start request.
                    self.ser.write(cmd.encode() + b"\r")
                    self.ser.flush()
                    self.log_signal.emit(f"▶ {cmd}")
                    time.sleep(0.2)
                    self.ser.reset_input_buffer()
                    self.rx_stash.clear()
                    mode = self._wait_xmodem_start(8.0)
                    if mode is None:
                        # Retry command once for loaders that miss first command.
                        self.log_signal.emit("SYSTEM: no start after command, retry command once")
                        self.ser.write(cmd.encode() + b"\r")
                        self.ser.flush()
                        self.log_signal.emit(f"▶ {cmd}")
                        time.sleep(0.2)
                        self.ser.reset_input_buffer()
                        self.rx_stash.clear()
                        mode = self._wait_xmodem_start(8.0)
                else:
                    # Bootloader direct-wait mode: target may emit 'C' without command.
                    mode = self._wait_xmodem_start(20.0)
                    if mode:
                        self.log_signal.emit("SYSTEM: detected passive XMODEM start from target")
                    else:
                        # CM3 bootrom fallback: poke ENTER once and wait again.
                        if not did_probe_enter:
                            self.ser.write(b"\r")
                            self.ser.flush()
                            self.log_signal.emit("▶ <ENTER>")
                        mode = self._wait_xmodem_start(6.0)
                if mode is None:
                    raise RuntimeError("Target did not request XMODEM start (no 'C' or NAK)")
                # Match AlphaDM: flush after start signal before first block.
                self.ser.reset_input_buffer()
                self.rx_stash.clear()

                rem = total
                sent = 0
                blk_no = 1
                offset = 0
                if mode == "crc":
                    profiles = [
                        ("CRC-1K", self.XMODEM_PACKET_SIZE, True),
                        ("CRC-128", self.XMODEM_PACKET_SIZE_128, True),
                        ("CHK-128", self.XMODEM_PACKET_SIZE_128, False),
                    ]
                else:
                    profiles = [
                        ("CHK-128", self.XMODEM_PACKET_SIZE_128, False),
                        ("CRC-128", self.XMODEM_PACKET_SIZE_128, True),
                        ("CRC-1K", self.XMODEM_PACKET_SIZE, True),
                    ]
                profile_idx = 0
                profile_name, packet_size, use_crc = profiles[profile_idx]
                self.log_signal.emit(
                    f"SYSTEM: XMODEM start mode={mode}, profile={profile_name}, cmd={'<none>' if not cmd else cmd}"
                )

                while rem > 0 and self.is_running:
                    payload = fw[offset:offset + packet_size]
                    if len(payload) < packet_size:
                        payload += b"\x00" * (packet_size - len(payload))
                    pkt = self._build_xmodem_packet(blk_no, payload, packet_size, use_crc)

                    acked = False
                    rx_can = False
                    rx_crc_req = False
                    for retry in range(8):
                        self.ser.write(pkt)
                        self.ser.flush()
                        resp = self._wait_ack_or_nak(5.0)
                        if resp == "ACK":
                            acked = True
                            break
                        if resp == "CAN":
                            rx_can = True
                            break
                        if resp == "CRC_REQ":
                            rx_crc_req = True
                            if not use_crc:
                                break
                        self.log_signal.emit(f"SYSTEM: block {blk_no} retry {retry + 1}")
                        time.sleep(0.01)

                    if not acked and blk_no == 1 and sent == 0 and profile_idx + 1 < len(profiles):
                        prev_name = profile_name
                        if rx_crc_req and not use_crc:
                            next_crc = None
                            for i in range(profile_idx + 1, len(profiles)):
                                if profiles[i][2]:
                                    next_crc = i
                                    break
                            profile_idx = next_crc if next_crc is not None else (profile_idx + 1)
                        else:
                            profile_idx += 1
                        profile_name, packet_size, use_crc = profiles[profile_idx]
                        self.log_signal.emit(f"SYSTEM: fallback profile {prev_name} -> {profile_name}")
                        try:
                            self.ser.reset_input_buffer()
                            self.rx_stash.clear()
                        except Exception:
                            pass
                        continue
                    if not acked:
                        if rx_can:
                            raise RuntimeError(f"Transfer canceled by target at block {blk_no}")
                        raise RuntimeError(f"No ACK for block {blk_no}")

                    step = min(packet_size, rem)
                    rem -= step
                    offset += step
                    sent += step
                    blk_no = (blk_no + 1) & 0xFF
                    if sent == total or (sent % (16 * 1024) == 0):
                        self.log_signal.emit(f"SYSTEM: FW upload {sent}/{total} ({(sent * 100) // total}%)")

                self.ser.write(bytes([self.XMODEM_EOT]))
                self.ser.flush()
                if not self._wait_byte(self.XMODEM_ACK, 3.0):
                    raise RuntimeError("No ACK after EOT")

                self.log_signal.emit("SYSTEM: FW upload done")
            except Exception:
                try:
                    self.ser.write(bytes([self.XMODEM_CAN]) * 3 + b"                \r")
                    self.ser.flush()
                except Exception:
                    pass
                raise
            finally:
                self.xmodem_active = False
                self.ser.timeout = prev_timeout

    def stop(self):
        self.is_running = False
        self.wait()

class AmiProfessionalTool(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle(f"{APP_NAME} v{APP_VERSION}")
        self.resize(1600, 950)
        self.map_data = {}
        self.worker = None
        self.settings = QSettings("AMI", "EEPROMReaderLite")
        self.hex_pattern = re.compile(r"\[(0x[0-9A-Fa-f]{5})\]\s+((?:[0-9A-Fa-f]{2}\s*){1,16})")
        self.nvrom_id_pattern = re.compile(r"ID\s+(\d+)\s+\(\s*([^)]+?)\s*\):\s*(.*)")
        self.nvrom_hex_token_pattern = re.compile(r"^[0-9A-Fa-f]{1,2}$")
        self.nvrom_rows_by_id = {}
        self.nvrom_collecting = False
        self.nvrom_current_id = None
        self.fw_path = ""
        self.fw_upload_active = False
        self.fw_expected_file_size = 0
        self.fw_expected_packet_size = 1024
        self.fw_waiting_received_report = False
        self.fw_received_pattern = re.compile(r"Received\s+(\d+)\s+Bytes", re.IGNORECASE)
        self.fw_progress_pattern = re.compile(r"FW upload\s+(\d+)/(\d+)\s+\((\d+)%\)")
        self.fw_profile_pattern = re.compile(r"profile=([A-Z0-9\-]+)")
        self.fw_fallback_pattern = re.compile(r"fallback profile\s+[A-Z0-9\-]+\s+->\s+([A-Z0-9\-]+)")
        self.command_history = []
        self.command_history_index = 0
        self.command_inputs = []
        self.log_entries = []
        self.max_log_entries = 50000
        self.log_paused = False
        self.log_search_query = ""
        self.log_filter_flags = {
            "SYSTEM": True,
            "TX": True,
            "RX": True,
            "WARNING": True,
            "ERROR": True,
            "OTHER": True,
            "T": True,
            "N": True,
            "I": True,
            "W": True,
            "E": True,
            "C": True,
            "R": True,
        }
        self.init_ui()
        self.refresh_ports()
        self.load_saved_excel()
        self.load_saved_fw_options()
        self.add_log(f"SYSTEM: App started - {APP_NAME} v{APP_VERSION}")

    def init_ui(self):
        central = QWidget()
        self.setCentralWidget(central)
        main_layout = QVBoxLayout(central)
        
        top = QHBoxLayout()
        self.port_combo = QComboBox()
        self.refresh_btn = QPushButton("Port Refresh")
        self.refresh_btn.clicked.connect(self.refresh_ports)
        self.conn_btn = QPushButton("Connect")
        self.conn_btn.clicked.connect(self.toggle_conn)
        self.load_btn = QPushButton("Load Excel")
        self.load_btn.setStyleSheet("background-color: #0078D4; color: white; font-weight: bold;")
        self.load_btn.clicked.connect(self.load_excel)
        
        self.write_nbyte_btn = QPushButton("Write N-Byte")
        self.write_nbyte_btn.clicked.connect(self.write_nbyte_dialog)
        self.write_nbyte_btn.setStyleSheet("background-color: #F3F2F1; border: 1px solid #8A8886;")

        self.fw_file_btn = QPushButton("FW File")
        self.fw_file_btn.clicked.connect(self.select_fw_file)
        self.fw_upload_btn = QPushButton("FW Upload")
        self.fw_upload_btn.setStyleSheet("background-color: #E5F1FB; border: 1px solid #5B9BD5;")
        self.fw_upload_btn.clicked.connect(self.upload_firmware)
        self.fw_cmd_input = QLineEdit("")
        self.fw_cmd_input.editingFinished.connect(self.save_fw_options)
        self.fw_cmd_input.setFixedWidth(220)
        self.fw_cmd_input.setPlaceholderText("optional: flash xmodem")
        self.fw_progress = QProgressBar()
        self.fw_progress.setFixedWidth(160)
        self.fw_progress.setRange(0, 100)
        self.fw_progress.setValue(0)
        self.fw_progress.setFormat("%p%")
        self.fw_status_label = QLabel("FW: Idle")
        self.fw_status_label.setStyleSheet("color: #555;")
        self.fw_file_label = QLabel("No FW file selected")
        self.fw_file_label.setStyleSheet("color: #555;")

        top.addWidget(QLabel("Port:")); top.addWidget(self.port_combo); top.addWidget(self.refresh_btn)
        top.addWidget(self.conn_btn); top.addSpacing(20); top.addWidget(self.load_btn)
        top.addSpacing(10); top.addWidget(self.write_nbyte_btn)
        top.addSpacing(10); top.addWidget(self.fw_file_btn); top.addWidget(self.fw_cmd_input); top.addWidget(self.fw_upload_btn)
        top.addWidget(self.fw_progress); top.addWidget(self.fw_status_label); top.addWidget(self.fw_file_label)
        top.addStretch()
        main_layout.addLayout(top)

        self.v_splitter = QSplitter(Qt.Orientation.Vertical)
        
        upper_widget = QWidget()
        upper_layout = QHBoxLayout(upper_widget)
        h_splitter = QSplitter(Qt.Orientation.Horizontal)
        self.region_list = QListWidget()
        self.region_list.itemClicked.connect(self.on_sheet_selected)
        
        self.table = QTableWidget(0, 8)
        self.table.setHorizontalHeaderLabels(["Section", "Variable Name", "Address", "B1", "B2", "B3", "B4", "Result"])
        self.table.setColumnWidth(1, 400)
        self.table.setColumnWidth(7, 200)
        self.table.horizontalHeader().setStretchLastSection(True)
        self.table.cellDoubleClicked.connect(self.on_cell_double_clicked)

        self.nvrom_table = QTableWidget(0, 5)
        self.nvrom_table.setHorizontalHeaderLabels(["ID", "Name", "Len", "Hex Data", "Decoded"])
        self.nvrom_table.setColumnWidth(0, 70)
        self.nvrom_table.setColumnWidth(1, 300)
        self.nvrom_table.setColumnWidth(2, 60)
        self.nvrom_table.setColumnWidth(3, 700)
        self.nvrom_table.setColumnWidth(4, 520)
        self.nvrom_table.horizontalHeader().setStretchLastSection(True)
        self.nvrom_table.cellDoubleClicked.connect(self.on_nvrom_cell_double_clicked)

        self.data_tabs = QTabWidget()
        self.data_tabs.addTab(self.table, "EEPROM")

        nvrom_tab = QWidget()
        nvrom_layout = QVBoxLayout(nvrom_tab)
        nvrom_bar = QHBoxLayout()
        self.nvrom_list_btn = QPushButton("NVROM List")
        self.nvrom_list_btn.clicked.connect(self.request_nvrom_list)
        self.nvrom_flush_btn = QPushButton("NVROM Flush")
        self.nvrom_flush_btn.setStyleSheet("background-color: #FCE8B2; border: 1px solid #B7A44B;")
        self.nvrom_flush_btn.clicked.connect(self.nvrom_flush)
        nvrom_bar.addWidget(self.nvrom_list_btn)
        nvrom_bar.addWidget(self.nvrom_flush_btn)
        nvrom_bar.addStretch()
        nvrom_layout.addLayout(nvrom_bar)
        nvrom_layout.addWidget(self.nvrom_table)

        self.data_tabs.addTab(nvrom_tab, "NVROM")

        log_big_tab = QWidget()
        log_big_layout = QVBoxLayout(log_big_tab)
        log_big_cmd = QHBoxLayout()
        self.big_log_cmd_input = QLineEdit()
        self.big_log_cmd_input.setPlaceholderText("Command in big log view (ex: nvrom list)")
        self.big_log_cmd_input.returnPressed.connect(lambda: self.send_manual_cmd(self.big_log_cmd_input))
        self.big_log_send_btn = QPushButton("Send")
        self.big_log_send_btn.clicked.connect(lambda: self.send_manual_cmd(self.big_log_cmd_input))
        self.big_log_enter_btn = QPushButton("Enter")
        self.big_log_enter_btn.clicked.connect(lambda: self.send_enter(self.big_log_cmd_input))
        self.big_log_nvlist_btn = QPushButton("NV List")
        self.big_log_nvlist_btn.clicked.connect(lambda: self.send_preset_cmd("nvrom list", self.big_log_cmd_input))
        self.big_log_help_btn = QPushButton("Help")
        self.big_log_help_btn.clicked.connect(lambda: self.send_preset_cmd("help", self.big_log_cmd_input))
        self.big_log_clear_btn = QPushButton("Clear")
        self.big_log_clear_btn.clicked.connect(self.clear_logs)
        log_big_cmd.addWidget(QLabel("CMD >"))
        log_big_cmd.addWidget(self.big_log_cmd_input)
        log_big_cmd.addWidget(self.big_log_send_btn)
        log_big_cmd.addWidget(self.big_log_enter_btn)
        log_big_cmd.addWidget(self.big_log_nvlist_btn)
        log_big_cmd.addWidget(self.big_log_help_btn)
        log_big_cmd.addWidget(self.big_log_clear_btn)

        log_filter_bar = QHBoxLayout()
        self.log_search_input = QLineEdit()
        self.log_search_input.setPlaceholderText("Search logs...")
        self.log_search_input.textChanged.connect(self.on_log_search_changed)
        self.log_pause_btn = QPushButton("Pause")
        self.log_pause_btn.setCheckable(True)
        self.log_pause_btn.toggled.connect(self.on_log_pause_toggled)
        self.log_autoscroll_chk = QCheckBox("Auto Scroll")
        self.log_autoscroll_chk.setChecked(True)
        self.log_save_btn = QPushButton("Save Log")
        self.log_save_btn.clicked.connect(self.save_logs_to_file)
        self.log_filter_system = QCheckBox("SYS"); self.log_filter_system.setChecked(True)
        self.log_filter_tx = QCheckBox("TX"); self.log_filter_tx.setChecked(True)
        self.log_filter_rx = QCheckBox("RX"); self.log_filter_rx.setChecked(True)
        self.log_filter_warning = QCheckBox("WARN"); self.log_filter_warning.setChecked(True)
        self.log_filter_error = QCheckBox("ERR"); self.log_filter_error.setChecked(True)
        self.log_filter_t = QCheckBox("T"); self.log_filter_t.setChecked(True)
        self.log_filter_n = QCheckBox("N"); self.log_filter_n.setChecked(True)
        self.log_filter_i = QCheckBox("I"); self.log_filter_i.setChecked(True)
        self.log_filter_w = QCheckBox("W"); self.log_filter_w.setChecked(True)
        self.log_filter_e = QCheckBox("E"); self.log_filter_e.setChecked(True)
        self.log_filter_c = QCheckBox("C"); self.log_filter_c.setChecked(True)
        for cb in (
            self.log_filter_system, self.log_filter_tx, self.log_filter_rx, self.log_filter_warning,
            self.log_filter_error, self.log_filter_t, self.log_filter_n, self.log_filter_i,
            self.log_filter_w, self.log_filter_e, self.log_filter_c
        ):
            cb.stateChanged.connect(self.on_log_filter_changed)
        log_filter_bar.addWidget(QLabel("Filter"))
        log_filter_bar.addWidget(self.log_search_input, 1)
        log_filter_bar.addWidget(self.log_pause_btn)
        log_filter_bar.addWidget(self.log_autoscroll_chk)
        log_filter_bar.addWidget(self.log_save_btn)
        log_filter_bar.addSpacing(12)
        log_filter_bar.addWidget(self.log_filter_system)
        log_filter_bar.addWidget(self.log_filter_tx)
        log_filter_bar.addWidget(self.log_filter_rx)
        log_filter_bar.addWidget(self.log_filter_warning)
        log_filter_bar.addWidget(self.log_filter_error)
        log_filter_bar.addWidget(self.log_filter_t)
        log_filter_bar.addWidget(self.log_filter_n)
        log_filter_bar.addWidget(self.log_filter_i)
        log_filter_bar.addWidget(self.log_filter_w)
        log_filter_bar.addWidget(self.log_filter_e)
        log_filter_bar.addWidget(self.log_filter_c)
        log_filter_bar.addStretch()

        self.big_log_view = QTextEdit()
        self.big_log_view.setReadOnly(True)
        self.big_log_view.setStyleSheet("background-color: #0B0F14; color: #DDE6EE; font-family: Consolas;")
        log_big_layout.addLayout(log_big_cmd)
        log_big_layout.addLayout(log_filter_bar)
        log_big_layout.addWidget(self.big_log_view)
        self.data_tabs.addTab(log_big_tab, "LOG")
        
        h_splitter.addWidget(self.region_list)
        h_splitter.addWidget(self.data_tabs)
        h_splitter.setSizes([200, 1400])
        upper_layout.addWidget(h_splitter)
        self.v_splitter.addWidget(upper_widget)

        lower_widget = QWidget()
        lower_layout = QVBoxLayout(lower_widget)
        self.log_tabs = QTabWidget()

        console_tab = QWidget()
        console_layout = QVBoxLayout(console_tab)
        cmd_bar = QHBoxLayout()
        self.cmd_input = QLineEdit()
        self.cmd_input.setPlaceholderText("Enter command (ex: eeprom r 0x00000 16 / nvrom list)")
        self.cmd_input.returnPressed.connect(lambda: self.send_manual_cmd(self.cmd_input))
        self.send_btn = QPushButton("Send")
        self.send_btn.clicked.connect(lambda: self.send_manual_cmd(self.cmd_input))
        self.send_enter_btn = QPushButton("Enter")
        self.send_enter_btn.clicked.connect(lambda: self.send_enter(self.cmd_input))
        cmd_bar.addWidget(QLabel("CMD >")); cmd_bar.addWidget(self.cmd_input); cmd_bar.addWidget(self.send_btn)
        cmd_bar.addWidget(self.send_enter_btn)

        self.console_view = QTextEdit()
        self.console_view.setReadOnly(True)
        self.console_view.setStyleSheet("background-color: #111418; color: #C9D1D9; font-family: Consolas;")
        console_layout.addLayout(cmd_bar)
        console_layout.addWidget(self.console_view)

        log_tab = QWidget()
        log_layout = QVBoxLayout(log_tab)
        log_cmd_bar = QHBoxLayout()
        self.log_cmd_input = QLineEdit()
        self.log_cmd_input.setPlaceholderText("Command in log monitor (ex: nvrom list)")
        self.log_cmd_input.returnPressed.connect(lambda: self.send_manual_cmd(self.log_cmd_input))
        self.log_send_btn = QPushButton("Send")
        self.log_send_btn.clicked.connect(lambda: self.send_manual_cmd(self.log_cmd_input))
        self.log_enter_btn = QPushButton("Enter")
        self.log_enter_btn.clicked.connect(lambda: self.send_enter(self.log_cmd_input))
        self.log_clear_btn = QPushButton("Clear")
        self.log_clear_btn.clicked.connect(self.clear_logs)
        log_cmd_bar.addWidget(QLabel("CMD >")); log_cmd_bar.addWidget(self.log_cmd_input)
        log_cmd_bar.addWidget(self.log_send_btn); log_cmd_bar.addWidget(self.log_enter_btn); log_cmd_bar.addWidget(self.log_clear_btn)

        self.log_view = QTextEdit()
        self.log_view.setReadOnly(True)
        self.log_view.setStyleSheet("background-color: #0E1116; color: #DDE6EE; font-family: Consolas;")
        log_layout.addLayout(log_cmd_bar)
        log_layout.addWidget(self.log_view)

        self.log_tabs.addTab(console_tab, "Console")
        self.log_tabs.addTab(log_tab, "Log Monitor")

        lower_layout.addWidget(self.log_tabs)
        self.v_splitter.addWidget(lower_widget)
        self.v_splitter.setSizes([700, 250])
        main_layout.addWidget(self.v_splitter)

        self.register_command_input(self.cmd_input)
        self.register_command_input(self.log_cmd_input)
        self.register_command_input(self.big_log_cmd_input)
        self.on_log_filter_changed()

    def load_excel(self, path=None):
        if isinstance(path, bool):
            path = None
        if path is None:
            path, _ = QFileDialog.getOpenFileName(self, "Excel Load", "", "Excel Files (*.xlsx)")
        if not path:
            return
        try:
            wb = openpyxl.load_workbook(path, data_only=True)
            self.region_list.clear()
            self.map_data = {}
            for sheet_name in wb.sheetnames:
                ws = wb[sheet_name]
                rows = list(ws.values)
                base_addr, max_end_offset = 0x00000, 0
                for r_idx, row in enumerate(rows):
                    row_str = " ".join([str(c) for c in row if c is not None]).lower()
                    if "header_id" in row_str and base_addr == 0:
                        m = re.search(r'0x[0-9a-f]{5}', row_str)
                        if m: base_addr = int(m.group(), 16)
                    try:
                        off_val = row[1]
                        if off_val is not None and str(off_val).strip().replace('.0','').isdigit():
                            max_end_offset = max(max_end_offset, int(float(str(off_val))) + 4)
                    except: continue
                self.map_data[sheet_name] = {"rows": rows, "base": base_addr, "size": max_end_offset}
                self.region_list.addItem(sheet_name)
            self.settings.setValue("last_excel_path", path)
            self.add_log(f"SYSTEM: Excel loaded - {path}")
        except Exception as e: QMessageBox.critical(self, "Error", f"Failed to load excel: {e}")

    def load_saved_excel(self):
        path = self.settings.value("last_excel_path", "", str)
        if path:
            self.load_excel(path)

    def load_saved_fw_options(self):
        saved_fw = self.settings.value("last_fw_path", "", str)
        saved_cmd = self.settings.value("last_fw_cmd", "", str)
        if saved_cmd is not None:
            self.fw_cmd_input.setText(saved_cmd)
        if saved_fw and os.path.isfile(saved_fw):
            self.fw_path = saved_fw
            self.fw_file_label.setText(os.path.basename(saved_fw))
            self.fw_file_label.setToolTip(saved_fw)

    def save_fw_options(self):
        self.settings.setValue("last_fw_path", self.fw_path or "")
        self.settings.setValue("last_fw_cmd", self.fw_cmd_input.text().strip())

    def set_fw_upload_controls(self, uploading):
        self.fw_file_btn.setEnabled(not uploading)
        self.fw_upload_btn.setEnabled(not uploading)
        self.fw_cmd_input.setEnabled(not uploading)

    def _expected_fw_loader_size(self):
        if self.fw_expected_file_size <= 0:
            return 0
        pkt = max(128, int(self.fw_expected_packet_size))
        return ((self.fw_expected_file_size + pkt - 1) // pkt) * pkt

    def begin_fw_upload_state(self):
        self.fw_upload_active = True
        self.fw_waiting_received_report = True
        self.fw_expected_packet_size = 1024
        self.fw_expected_file_size = os.path.getsize(self.fw_path)
        self.fw_progress.setValue(0)
        self.fw_status_label.setText("FW: Uploading")
        self.fw_status_label.setStyleSheet("color: #0B6A0B;")
        self.set_fw_upload_controls(True)

    def finish_fw_upload_state(self, success):
        self.fw_upload_active = False
        self.set_fw_upload_controls(False)
        if success:
            self.fw_progress.setValue(100)
            self.fw_status_label.setText("FW: Done")
            self.fw_status_label.setStyleSheet("color: #0B6A0B;")
        else:
            self.fw_status_label.setText("FW: Failed")
            self.fw_status_label.setStyleSheet("color: #B00020;")

    def register_command_input(self, widget):
        if widget not in self.command_inputs:
            self.command_inputs.append(widget)
            widget.installEventFilter(self)

    def eventFilter(self, obj, event):
        if obj in self.command_inputs and event.type() == QEvent.Type.KeyPress:
            if event.key() == Qt.Key.Key_Up:
                self.recall_command_history(-1, obj)
                return True
            if event.key() == Qt.Key.Key_Down:
                self.recall_command_history(1, obj)
                return True
        return super().eventFilter(obj, event)

    def record_command_history(self, cmd):
        if not cmd:
            return
        if not self.command_history or self.command_history[-1] != cmd:
            self.command_history.append(cmd)
        self.command_history_index = len(self.command_history)

    def recall_command_history(self, direction, target):
        if not self.command_history:
            return
        if self.command_history_index < 0 or self.command_history_index > len(self.command_history):
            self.command_history_index = len(self.command_history)
        if direction < 0:
            self.command_history_index = max(0, self.command_history_index - 1)
            target.setText(self.command_history[self.command_history_index])
        else:
            self.command_history_index = min(len(self.command_history), self.command_history_index + 1)
            if self.command_history_index == len(self.command_history):
                target.clear()
            else:
                target.setText(self.command_history[self.command_history_index])
        target.setCursorPosition(len(target.text()))

    def send_enter(self, source_input=None):
        target = source_input if source_input else self.cmd_input
        target.setText("")
        self.send_manual_cmd(target)

    def send_preset_cmd(self, cmd, source_input=None):
        target = source_input if source_input else self.cmd_input
        target.setText(cmd)
        self.send_manual_cmd(target)

    def classify_log_entry(self, msg):
        kind = "OTHER"
        rx_level = ""
        if msg.startswith("ERROR"):
            kind = "ERROR"
        elif msg.startswith("WARNING"):
            kind = "WARNING"
        elif msg.startswith("SYSTEM:"):
            kind = "SYSTEM"
        elif msg.startswith("▶"):
            kind = "TX"
        elif "←" in msg:
            kind = "RX"
            m = re.search(r"\b([TWIENC]):", msg)
            rx_level = m.group(1) if m else "R"
        return kind, rx_level

    def on_log_search_changed(self, text):
        self.log_search_query = (text or "").strip().lower()
        self.refresh_filtered_logs()

    def on_log_pause_toggled(self, paused):
        self.log_paused = bool(paused)
        self.log_pause_btn.setText("Resume" if paused else "Pause")
        if not paused:
            self.refresh_filtered_logs()

    def on_log_filter_changed(self):
        self.log_filter_flags["SYSTEM"] = self.log_filter_system.isChecked()
        self.log_filter_flags["TX"] = self.log_filter_tx.isChecked()
        self.log_filter_flags["RX"] = self.log_filter_rx.isChecked()
        self.log_filter_flags["WARNING"] = self.log_filter_warning.isChecked()
        self.log_filter_flags["ERROR"] = self.log_filter_error.isChecked()
        self.log_filter_flags["T"] = self.log_filter_t.isChecked()
        self.log_filter_flags["N"] = self.log_filter_n.isChecked()
        self.log_filter_flags["I"] = self.log_filter_i.isChecked()
        self.log_filter_flags["W"] = self.log_filter_w.isChecked()
        self.log_filter_flags["E"] = self.log_filter_e.isChecked()
        self.log_filter_flags["C"] = self.log_filter_c.isChecked()
        self.log_filter_flags["R"] = any([
            self.log_filter_flags["T"],
            self.log_filter_flags["N"],
            self.log_filter_flags["I"],
            self.log_filter_flags["W"],
            self.log_filter_flags["E"],
            self.log_filter_flags["C"],
        ])
        self.refresh_filtered_logs()

    def passes_log_filters(self, entry):
        kind = entry["kind"]
        if not self.log_filter_flags.get(kind, True):
            return False
        if kind == "RX":
            lv = entry["rx_level"] or "R"
            if lv in ("T", "N", "I", "W", "E", "C"):
                if not self.log_filter_flags.get(lv, True):
                    return False
            elif not self.log_filter_flags.get("R", True):
                return False
        if self.log_search_query:
            hay = f"{entry['timestamped']} {entry['raw']}".lower()
            if self.log_search_query not in hay:
                return False
        return True

    def append_log_entry_to_view(self, view, entry, rich):
        scrollbar = view.verticalScrollBar()
        is_at_bottom = scrollbar.value() >= (scrollbar.maximum() - 10)
        if rich:
            view.append(self.format_log_html(entry["timestamped"], entry["raw"]))
        else:
            view.append(entry["timestamped"])
        if self.log_autoscroll_chk.isChecked() and is_at_bottom:
            scrollbar.setValue(scrollbar.maximum())

    def refresh_filtered_logs(self):
        self.log_view.clear()
        self.big_log_view.clear()
        for entry in self.log_entries:
            if self.passes_log_filters(entry):
                self.append_log_entry_to_view(self.log_view, entry, True)
                self.append_log_entry_to_view(self.big_log_view, entry, True)

    def save_logs_to_file(self):
        default_name = f"ami_log_{time.strftime('%Y%m%d_%H%M%S')}.txt"
        path, _ = QFileDialog.getSaveFileName(self, "Save Log", default_name, "Text Files (*.txt);;All Files (*)")
        if not path:
            return
        try:
            with open(path, "w", encoding="utf-8") as f:
                for entry in self.log_entries:
                    f.write(entry["timestamped"] + "\n")
            self.add_log(f"SYSTEM: Log saved - {path}")
        except Exception as e:
            QMessageBox.critical(self, "Error", f"Failed to save log: {e}")

    def on_sheet_selected(self, item):
        self.table.blockSignals(True)
        info = self.map_data[item.text()]
        rows, base_addr, region_size = info["rows"], info["base"], info["size"]
        self.table.setRowCount(0)

        last_written_section = ""
        current_section = ""
        zebra_colors = [QColor("#FFFFFF"), QColor("#F7F7F7")]
        color_idx = 0

        for row in rows:
            try:
                if len(row) < 2: continue
                offset_raw = row[1]
                if offset_raw is None or not str(offset_raw).strip().replace('.0','').isdigit():
                    if row[0] is not None: current_section = str(row[0]).strip()
                    continue
                
                offset = int(float(str(offset_raw)))
                row_idx = self.table.rowCount()
                self.table.insertRow(row_idx)

                section_val = str(row[0]).strip() if row[0] is not None else ""
                if section_val: current_section = section_val
                if section_val and section_val != last_written_section: color_idx = (color_idx + 1) % 2
                
                is_header = "header" in current_section.lower()
                bg_color = QColor("#E3F2FD") if is_header else zebra_colors[color_idx]
                display_section = current_section if current_section != last_written_section else ""
                last_written_section = current_section

                var_infos = []
                for i in range(2, 6):
                    if i < len(row):
                        v = str(row[i]).strip() if row[i] is not None else ""
                        if v and v.lower() != 'nan':
                            var_infos.append({"name": v, "start_byte": i-2})

                display_name = " | ".join([v["name"] for v in var_infos])
                items = [
                    QTableWidgetItem(display_section), 
                    QTableWidgetItem(display_name),
                    QTableWidgetItem(f"0x{(base_addr + offset):05X}"),
                    QTableWidgetItem("??"), QTableWidgetItem("??"), QTableWidgetItem("??"), QTableWidgetItem("??"),
                    QTableWidgetItem("-")
                ]

                for i, it in enumerate(items):
                    it.setBackground(bg_color)
                    if is_header: it.setFont(QFont("", -1, QFont.Weight.Bold))
                    if i >= 3: it.setTextAlignment(Qt.AlignmentFlag.AlignCenter)
                    if i == 7: it.setForeground(QColor("#D32F2F"))
                    it.setFlags(it.flags() & ~Qt.ItemFlag.ItemIsEditable)
                    self.table.setItem(row_idx, i, it)

                self.table.item(row_idx, 7).setData(Qt.ItemDataRole.UserRole, var_infos)
            except: continue
        
        self.table.blockSignals(False)
        if self.worker: self.worker.send_cmd(f"eeprom r 0x{base_addr:05X} {region_size}")

    def on_cell_double_clicked(self, row, col):
        if col < 3 or col > 6: return
        if not self.worker: return

        input_modes = ["Hex (16진수)", "Decimal (정수/실수)", "ASCII (문자열)"]
        mode, ok = QInputDialog.getItem(self, "Input Mode", "Select Format:", input_modes, 0, False)
        if not ok: return

        var_infos = self.table.item(row, 7).data(Qt.ItemDataRole.UserRole)
        byte_index = col - 3
        target_var = None
        for i in range(len(var_infos)):
            start = var_infos[i]["start_byte"]
            end = var_infos[i+1]["start_byte"] if i+1 < len(var_infos) else 4
            if start <= byte_index < end:
                target_var = {"name": var_infos[i]["name"], "start": start, "size": end - start}
                break
        
        if not target_var: return
        start_addr = int(self.table.item(row, 2).text(), 16) + target_var['start']
        size = target_var['size']

        if mode == "Hex (16진수)":
            val_str, ok = QInputDialog.getText(self, "Hex Input", f"Addr: {self.table.item(row, 2).text()}\nByte Value (00-FF):")
            if ok and re.fullmatch(r'[0-9A-Fa-f]{1,2}', val_str):
                addr = int(self.table.item(row, 2).text(), 16) + byte_index
                val_hex = f"0x{int(val_str, 16):02X}"
                self.worker.send_cmd(f"eeprom w_1byte 0x{addr:05X} {val_hex}")
                self.table.item(row, col).setText(val_str.upper())
                self.table.item(row, col).setForeground(QColor("#E65100"))
        
        elif mode == "Decimal (정수/실수)":
            dec_val, ok = QInputDialog.getDouble(self, "Decimal Input", f"Var: {target_var['name']}\nEnter Value:", 0, -2147483648, 2147483647, 4)
            if ok:
                try:
                    val_int = int(dec_val)
                    hex_data = val_int.to_bytes(size, 'little', signed=(val_int < 0))
                    self.perform_write_nbyte(row, target_var['start'], start_addr, hex_data)
                except Exception as e:
                    QMessageBox.critical(self, "Error", f"Conversion failed: {e}")

        elif mode == "ASCII (문자열)":
            ascii_str, ok = QInputDialog.getText(self, "ASCII Input", f"Var: {target_var['name']} (Max {size} chars):")
            if ok:
                hex_data = ascii_str.encode('ascii', 'ignore')[:size]
                if len(hex_data) < size:
                    hex_data += b'\x00' * (size - len(hex_data))
                self.perform_write_nbyte(row, target_var['start'], start_addr, hex_data)

        self.update_result_column(row)

    def perform_write_nbyte(self, row, start_byte_offset, start_addr, hex_data):
        size = len(hex_data)
        hex_str_list = [f"0x{b:02X}" for b in hex_data]
        data_payload = " ".join(hex_str_list)
        
        if size == 1:
            self.worker.send_cmd(f"eeprom w_1byte 0x{start_addr:05X} {data_payload}")
        else:
            self.worker.send_cmd(f"eeprom w_nbyte 0x{start_addr:05X} {data_payload} {size}")
        
        for i in range(size):
            c_idx = start_byte_offset + i + 3
            self.table.item(row, c_idx).setText(f"{hex_data[i]:02X}")
            self.table.item(row, c_idx).setForeground(QColor("#E65100"))

    def write_nbyte_dialog(self):
        if not self.worker: return
        selected = self.table.selectedItems()
        if not selected:
            QMessageBox.warning(self, "Notice", "Select cell range.")
            return
            
        first_item = selected[0]
        row, col = first_item.row(), first_item.column()
        if col < 3 or col > 6: return

        start_addr = int(self.table.item(row, 2).text(), 16) + (col - 3)
        size = len(selected)
        
        text, ok = QInputDialog.getText(self, "N-Byte Write", f"Addr: 0x{start_addr:05X}\nEnter hex (space separated):")
        if ok and text:
            try:
                bytes_list = text.strip().split()
                if len(bytes_list) != size: 
                    QMessageBox.warning(self, "Error", f"Expected {size} bytes.")
                    return
                data_str = " ".join([f"0x{int(b, 16):02X}" for b in bytes_list])
                self.worker.send_cmd(f"eeprom w_nbyte 0x{start_addr:05X} {data_str} {size}")
                for i, val in enumerate(bytes_list):
                    selected[i].setText(f"{int(val, 16):02X}")
                    selected[i].setForeground(QColor("#E65100"))
            except: pass

    def toggle_conn(self):
        if not self.worker or not self.worker.isRunning():
            port = self.port_combo.currentText()
            if not port: return
            self.worker = SerialWorker(port)
            self.worker.line_received.connect(self.process_line)
            self.worker.log_signal.connect(self.add_log)
            self.worker.connection_status.connect(self.update_conn_ui)
            self.worker.start()
        else: self.worker.stop(); self.update_conn_ui(False)

    def update_conn_ui(self, connected):
        if connected: 
            self.conn_btn.setText("Disconnect"); self.conn_btn.setStyleSheet("background-color: #D13438; color: white;")
        else: 
            if self.fw_upload_active:
                self.finish_fw_upload_state(False)
            self.conn_btn.setText("Connect"); self.conn_btn.setStyleSheet(""); self.worker = None

    def send_manual_cmd(self, source_input=None):
        target = source_input if source_input else self.cmd_input
        cmd = target.text().strip()
        if self.worker:
            self.record_command_history(cmd)
            if cmd.lower().startswith("nvrom list"):
                self.nvrom_table.setRowCount(0)
                self.nvrom_rows_by_id = {}
                self.nvrom_collecting = True
                self.nvrom_current_id = None
            self.worker.send_cmd(cmd)
            target.clear()

    def format_log_html(self, line, raw_msg=""):
        src = raw_msg if raw_msg else line
        color = "#C9D1D9"
        if src.startswith("ERROR"):
            color = "#F85149"
        elif src.startswith("WARNING"):
            color = "#D29922"
        elif src.startswith("SYSTEM:"):
            color = "#79C0FF"
        elif src.startswith("▶"):
            color = "#58A6FF"
        elif "←" in src:
            m = re.search(r"\b([TWIENC]):", src)
            if m:
                level = m.group(1)
                color_map = {
                    "T": "#8B949E",
                    "N": "#7EE787",
                    "I": "#79C0FF",
                    "W": "#D29922",
                    "E": "#F85149",
                    "C": "#BC8CFF",
                }
                color = color_map.get(level, color)
            else:
                color = "#A5D6FF"
        escaped = html.escape(line).replace(" ", "&nbsp;")
        if self.log_search_query:
            pattern = re.compile(re.escape(html.escape(self.log_search_query)).replace(" ", "&nbsp;"), re.IGNORECASE)
            escaped = pattern.sub(lambda m: f"<span style=\"background-color:#F6D365;color:#111;\">{m.group(0)}</span>", escaped)
        return f"<span style=\"color:{color};\">{escaped}</span>"

    def add_log(self, msg):
        if msg.startswith("SYSTEM: FW upload start"):
            if not self.fw_upload_active and self.fw_path and os.path.isfile(self.fw_path):
                self.begin_fw_upload_state()
        if "SYSTEM: XMODEM start mode=" in msg:
            m_prof = self.fw_profile_pattern.search(msg.upper())
            if m_prof:
                prof = m_prof.group(1)
                self.fw_expected_packet_size = 1024 if prof.endswith("1K") else 128
        if "SYSTEM: fallback profile" in msg:
            m_fb = self.fw_fallback_pattern.search(msg.upper())
            if m_fb:
                prof = m_fb.group(1)
                self.fw_expected_packet_size = 1024 if prof.endswith("1K") else 128
        m_prog = self.fw_progress_pattern.search(msg)
        if m_prog:
            pct = max(0, min(100, int(m_prog.group(3))))
            self.fw_progress.setValue(pct)
            self.fw_status_label.setText(f"FW: {pct}%")
        if msg.startswith("SYSTEM: FW upload done"):
            self.finish_fw_upload_state(True)
        elif msg.startswith("ERROR: FW upload failed"):
            self.finish_fw_upload_state(False)

        timestamped = f"[{time.strftime('%H:%M:%S')}] {msg}"
        kind, rx_level = self.classify_log_entry(msg)
        entry = {"raw": msg, "timestamped": timestamped, "kind": kind, "rx_level": rx_level}
        self.log_entries.append(entry)
        if len(self.log_entries) > self.max_log_entries:
            self.log_entries = self.log_entries[-self.max_log_entries:]

        self.append_log_entry_to_view(self.console_view, entry, False)
        if self.log_paused:
            return
        if self.passes_log_filters(entry):
            self.append_log_entry_to_view(self.log_view, entry, True)
            self.append_log_entry_to_view(self.big_log_view, entry, True)

    def clear_logs(self):
        self.log_entries.clear()
        self.console_view.clear()
        self.log_view.clear()
        self.big_log_view.clear()

    def select_fw_file(self):
        path, _ = QFileDialog.getOpenFileName(self, "Select Firmware", "", "Firmware Files (*.bin *.hex *.fw *.img);;All Files (*)")
        if not path:
            return
        self.fw_path = path
        self.fw_file_label.setText(os.path.basename(path))
        self.fw_file_label.setToolTip(path)
        self.save_fw_options()
        self.add_log(f"SYSTEM: FW file selected - {path}")

    def upload_firmware(self):
        if self.fw_upload_active:
            QMessageBox.information(self, "FW Upload", "FW upload is already running.")
            return
        if not self.worker:
            QMessageBox.warning(self, "Notice", "Connect serial port first.")
            return
        if not self.fw_path or not os.path.isfile(self.fw_path):
            QMessageBox.warning(self, "Notice", "Select firmware file first.")
            return
        ok = QMessageBox.question(
            self,
            "FW Upload",
            "Device should already be in FW update mode (manual reboot + ENTER hold).\nStart XMODEM upload now?",
            QMessageBox.StandardButton.Yes | QMessageBox.StandardButton.No
        )
        if ok != QMessageBox.StandardButton.Yes:
            return

        xcmd = self.fw_cmd_input.text().strip()
        self.save_fw_options()
        self.begin_fw_upload_state()

        def _job():
            try:
                self.worker.send_file(self.fw_path, xcmd)
            except Exception as e:
                self.worker.log_signal.emit(f"ERROR: FW upload failed - {e}")

        threading.Thread(target=_job, daemon=True).start()

    def process_line(self, line):
        self.process_nvrom_line(line)
        m_recv = self.fw_received_pattern.search(line)
        if m_recv and self.fw_waiting_received_report:
            recv_size = int(m_recv.group(1))
            exp_size = self._expected_fw_loader_size()
            if exp_size > 0:
                if recv_size == exp_size:
                    self.add_log(f"SYSTEM: FW target report OK ({recv_size} bytes)")
                else:
                    self.add_log(
                        f"WARNING: FW target report mismatch (target={recv_size}, expected={exp_size}, packet={self.fw_expected_packet_size})"
                    )
            self.fw_waiting_received_report = False
        match = self.hex_pattern.search(line)
        if match:
            self.table.blockSignals(True)
            recv_addr, hex_bytes = int(match.group(1), 16), match.group(2).strip().split()
            for i, val in enumerate(hex_bytes):
                target_addr = recv_addr + i
                for row in range(self.table.rowCount()):
                    try:
                        row_addr_item = self.table.item(row, 2)
                        if not row_addr_item: continue
                        row_addr = int(row_addr_item.text(), 16)
                        if row_addr <= target_addr < row_addr + 4:
                            col = (target_addr - row_addr) + 3
                            item = self.table.item(row, col)
                            if item:
                                item.setText(val.upper())
                                item.setForeground(QColor("#007ACC"))
                                f = item.font(); f.setBold(True); item.setFont(f)
                                self.update_result_column(row)
                    except: continue
            self.table.blockSignals(False)

    def request_nvrom_list(self):
        if not self.worker:
            return
        self.nvrom_table.setRowCount(0)
        self.nvrom_rows_by_id = {}
        self.nvrom_collecting = True
        self.nvrom_current_id = None
        self.worker.send_cmd("nvrom list")

    def nvrom_flush(self):
        if self.worker:
            self.worker.send_cmd("nvrom flush")

    def extract_hex_tokens(self, text):
        tokens = []
        for tok in text.strip().split():
            if self.nvrom_hex_token_pattern.fullmatch(tok):
                tokens.append(tok.upper().zfill(2))
        return tokens

    def decode_nvrom_value(self, name, data_tokens):
        if not data_tokens:
            return "-"

        vals = bytes(int(t, 16) for t in data_tokens)
        name_u = name.upper()
        parts = []

        # ASCII/printable candidate
        ascii_trim = vals.rstrip(b"\x00")
        ascii_text = "".join(chr(b) if 32 <= b <= 126 else "." for b in ascii_trim)
        is_printable_ascii = len(ascii_trim) > 0 and all((32 <= b <= 126) for b in ascii_trim)

        # Packed BCD candidate
        is_bcd = all(((b >> 4) <= 9 and (b & 0x0F) <= 9) for b in vals)
        if is_bcd:
            bcd_str = "".join(f"{(b >> 4)}{(b & 0x0F)}" for b in vals).lstrip("0") or "0"
        else:
            bcd_str = ""

        # Name-driven decoding first
        if "IPV4" in name_u and len(vals) >= 4:
            return f"ipv4={vals[0]}.{vals[1]}.{vals[2]}.{vals[3]}"

        if "IPV6" in name_u and len(vals) >= 16:
            groups = [f"{(vals[i] << 8) | vals[i+1]:04x}" for i in range(0, 16, 2)]
            return f"ipv6={':'.join(groups)}"

        if "PORT" in name_u:
            u_le = int.from_bytes(vals, "little", signed=False)
            return f"port(le)={u_le}"

        if "DATE" in name_u and len(vals) == 2 and is_bcd:
            mm = f"{vals[0] >> 4}{vals[0] & 0x0F}"
            yy = f"{vals[1] >> 4}{vals[1] & 0x0F}"
            return f"bcd_date={mm}/{yy}"

        if any(k in name_u for k in ["PASSWORD", "ENDPOINT", "MODEL", "SER_NO", "CTN", "ICCID"]):
            if is_printable_ascii:
                return f"ascii='{ascii_text}'"
            if is_bcd:
                return f"bcd={bcd_str}"

        # Generic multi-view decoding
        if is_printable_ascii:
            parts.append(f"ascii='{ascii_text}'")
        if is_bcd and len(vals) <= 8:
            parts.append(f"bcd={bcd_str}")

        if len(vals) in (1, 2, 3, 4, 8):
            u_le = int.from_bytes(vals, "little", signed=False)
            s_le = int.from_bytes(vals, "little", signed=True)
            parts.append(f"u(le)={u_le}")
            if s_le < 0:
                parts.append(f"s(le)={s_le}")

        if len(vals) == 4:
            try:
                f_le = struct.unpack("<f", vals)[0]
                if f_le == f_le and abs(f_le) < 1.0e8:
                    parts.append(f"f32(le)={f_le:.6g}")
            except Exception:
                pass

        return " | ".join(parts) if parts else "-"

    def process_nvrom_line(self, line):
        if not self.nvrom_collecting:
            return

        if line.strip().upper().endswith("OK"):
            self.nvrom_current_id = None
            self.nvrom_collecting = False
            return

        m = self.nvrom_id_pattern.search(line)
        if m:
            nv_id = int(m.group(1))
            name = m.group(2).strip()
            data_tokens = self.extract_hex_tokens(m.group(3))
            self.nvrom_current_id = nv_id
            self.upsert_nvrom_row(nv_id, name, data_tokens)
            return

        # Handles wrapped lines for long nvrom data chunks.
        if self.nvrom_current_id is not None:
            extra_tokens = self.extract_hex_tokens(line)
            if extra_tokens:
                row_info = self.nvrom_rows_by_id.get(self.nvrom_current_id)
                if row_info:
                    merged = row_info["data"] + extra_tokens
                    self.upsert_nvrom_row(self.nvrom_current_id, row_info["name"], merged)

    def upsert_nvrom_row(self, nv_id, name, data_tokens):
        if nv_id in self.nvrom_rows_by_id:
            row_idx = self.nvrom_rows_by_id[nv_id]["row"]
        else:
            row_idx = self.nvrom_table.rowCount()
            self.nvrom_table.insertRow(row_idx)
            for col in range(5):
                item = QTableWidgetItem("")
                if col != 3:
                    item.setFlags(item.flags() & ~Qt.ItemFlag.ItemIsEditable)
                self.nvrom_table.setItem(row_idx, col, item)

        hex_text = " ".join(data_tokens)
        decoded_text = self.decode_nvrom_value(name, data_tokens)
        self.nvrom_table.item(row_idx, 0).setText(str(nv_id))
        self.nvrom_table.item(row_idx, 1).setText(name)
        self.nvrom_table.item(row_idx, 2).setText(str(len(data_tokens)))
        self.nvrom_table.item(row_idx, 3).setText(hex_text)
        self.nvrom_table.item(row_idx, 4).setText(decoded_text)

        self.nvrom_rows_by_id[nv_id] = {"row": row_idx, "name": name, "data": data_tokens}

    def on_nvrom_cell_double_clicked(self, row, col):
        if col != 3 or not self.worker:
            return

        id_item = self.nvrom_table.item(row, 0)
        hex_item = self.nvrom_table.item(row, 3)
        if not id_item or not hex_item:
            return

        nv_id = int(id_item.text())
        current_hex = hex_item.text().strip()
        edited, ok = QInputDialog.getText(
            self,
            "NVROM Write",
            f"ID {nv_id} hex bytes (space separated):",
            text=current_hex
        )
        if not ok:
            return

        new_tokens = self.extract_hex_tokens(edited)
        if not new_tokens:
            QMessageBox.warning(self, "Error", "Enter valid hex bytes. Example: 00 01 7F FF")
            return

        size = len(new_tokens)
        cmd = f"nvrom write {nv_id} {size} {' '.join(new_tokens)}"
        self.worker.send_cmd(cmd)
        name = self.nvrom_table.item(row, 1).text()
        self.upsert_nvrom_row(nv_id, name, new_tokens)
        self.nvrom_table.item(row, 3).setForeground(QColor("#E65100"))


    def update_result_column(self, row_idx):
        var_infos = self.table.item(row_idx, 7).data(Qt.ItemDataRole.UserRole)
        if not var_infos: return
        all_bytes = []
        for col in range(3, 7):
            txt = self.table.item(row_idx, col).text()
            if txt == "??": return
            all_bytes.append(int(txt, 16))
        results = []
        for i in range(len(var_infos)):
            start = var_infos[i]["start_byte"]
            end = var_infos[i+1]["start_byte"] if i+1 < len(var_infos) else 4
            target_bytes = all_bytes[start:end]
            name = var_infos[i]["name"]
            if "[ASCII]" in name:
                res = "".join([chr(b) if 32 <= b <= 126 else "." for b in target_bytes])
            else:
                val = int.from_bytes(bytes(target_bytes), 'little')
                res = f"{val}"
            results.append(res)
        self.table.item(row_idx, 7).setText(" | ".join(results))

    def refresh_ports(self):
        self.port_combo.clear()
        self.port_combo.addItems([p.device for p in serial.tools.list_ports.comports()])

if __name__ == "__main__":
    app = QApplication(sys.argv)
    app.setStyle("Fusion")
    if getattr(sys, "frozen", False):
        base_dir = os.path.dirname(sys.executable)
    else:
        base_dir = os.path.dirname(os.path.abspath(__file__))
    icon_path = os.path.normpath(os.path.join(base_dir, "..", "05_build", "icon.ico"))
    if os.path.isfile(icon_path):
        app.setWindowIcon(QIcon(icon_path))
    win = AmiProfessionalTool()
    if os.path.isfile(icon_path):
        win.setWindowIcon(QIcon(icon_path))
    win.show()
    sys.exit(app.exec())
