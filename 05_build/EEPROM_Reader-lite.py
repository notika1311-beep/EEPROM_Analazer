import sys
import time
import serial
import serial.tools.list_ports
import re
import openpyxl  # Replaced pandas with openpyxl for lightweight execution
import struct
from PyQt6.QtWidgets import (QApplication, QMainWindow, QWidget, QVBoxLayout, 
                             QHBoxLayout, QListWidget, QTableWidget, QTableWidgetItem,
                             QPushButton, QLabel, QLineEdit, QSplitter, 
                             QComboBox, QTextEdit, QFileDialog, QMessageBox, QInputDialog)
from PyQt6.QtCore import QThread, pyqtSignal, Qt
from PyQt6.QtGui import QColor, QFont

class SerialWorker(QThread):
    line_received = pyqtSignal(str)
    log_signal = pyqtSignal(str)
    connection_status = pyqtSignal(bool)

    def __init__(self, port, baud=921600):
        super().__init__()
        self.port, self.baud = port, baud
        self.ser, self.is_running = None, False

    def run(self):
        try:
            self.ser = serial.Serial(port=self.port, baudrate=self.baud, timeout=0.1)
            if self.ser.is_open:
                self.is_running = True
                self.connection_status.emit(True)
                self.log_signal.emit(f"SYSTEM: {self.port} connected")
                while self.is_running:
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
            self.ser.write(f"{cmd}\r\n".encode())
            self.log_signal.emit(f"▶ {cmd}")

    def stop(self):
        self.is_running = False
        self.wait()

class AmiProfessionalTool(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("AMI EEPROM Analyzer & Writer (Lightweight)")
        self.resize(1600, 950)
        self.map_data = {}
        self.worker = None
        self.hex_pattern = re.compile(r"\[(0x[0-9A-Fa-f]{5})\]\s+((?:[0-9A-Fa-f]{2}\s*){1,16})")
        self.init_ui()
        self.refresh_ports()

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

        top.addWidget(QLabel("Port:")); top.addWidget(self.port_combo); top.addWidget(self.refresh_btn)
        top.addWidget(self.conn_btn); top.addSpacing(20); top.addWidget(self.load_btn)
        top.addSpacing(10); top.addWidget(self.write_nbyte_btn)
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
        
        h_splitter.addWidget(self.region_list)
        h_splitter.addWidget(self.table)
        h_splitter.setSizes([200, 1400])
        upper_layout.addWidget(h_splitter)
        self.v_splitter.addWidget(upper_widget)

        lower_widget = QWidget()
        lower_layout = QVBoxLayout(lower_widget)
        cmd_bar = QHBoxLayout()
        self.cmd_input = QLineEdit()
        self.cmd_input.setPlaceholderText("Enter command (ex: eeprom r 0x00000 16)")
        self.cmd_input.returnPressed.connect(self.send_manual_cmd)
        self.send_btn = QPushButton("Send")
        self.send_btn.clicked.connect(self.send_manual_cmd)
        cmd_bar.addWidget(QLabel("CMD >")); cmd_bar.addWidget(self.cmd_input); cmd_bar.addWidget(self.send_btn)
        
        self.log_view = QTextEdit()
        self.log_view.setReadOnly(True)
        self.log_view.setStyleSheet("background-color: #1E1E1E; color: #00FF41; font-family: Consolas;")
        
        lower_layout.addLayout(cmd_bar)
        lower_layout.addWidget(self.log_view)
        self.v_splitter.addWidget(lower_widget)
        self.v_splitter.setSizes([700, 250])
        main_layout.addWidget(self.v_splitter)

    def load_excel(self):
        path, _ = QFileDialog.getOpenFileName(self, "Excel Load", "", "Excel Files (*.xlsx)")
        if not path: return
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
        except Exception as e: QMessageBox.critical(self, "Error", f"Failed to load excel: {e}")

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
            self.conn_btn.setText("Connect"); self.conn_btn.setStyleSheet(""); self.worker = None

    def send_manual_cmd(self):
        cmd = self.cmd_input.text().strip()
        if cmd and self.worker: self.worker.send_cmd(cmd); self.cmd_input.clear()

    def add_log(self, msg):
        scrollbar = self.log_view.verticalScrollBar()
        is_at_bottom = scrollbar.value() >= (scrollbar.maximum() - 10)
        self.log_view.append(f"[{time.strftime('%H:%M:%S')}] {msg}")
        if is_at_bottom:
            scrollbar.setValue(scrollbar.maximum())

    def process_line(self, line):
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
    win = AmiProfessionalTool()
    win.show()
    sys.exit(app.exec())