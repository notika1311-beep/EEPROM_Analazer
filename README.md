# AMI EEPROM Analyzer (Lite)

PyQt6 based EEPROM reader/writer GUI for AMI workflow.

## Features
- Serial port connect/disconnect (default baud: `921600`)
- Excel map (`.xlsx`) load and region based EEPROM view
- Manual command send (example: `eeprom r 0x00000 16`)
- Byte edit from table cells (Hex / Decimal / ASCII)
- N-byte write for selected cells
- NVROM tab:
  - `NVROM List` to fetch entries from `nvrom list`
  - double-click `Hex Data` cell to send `nvrom write <ID> <SIZE> <HEX...>`
  - `NVROM Flush` to persist with `nvrom flush`
- Live log panel for TX/RX messages

## Recent Fix
- 2026-03-03: fixed intermittent command drop issue by adding wake-up ENTER + TX flush/lock in serial sender.
- 2026-03-03: added NVROM list parser/viewer and in-GUI write/flush workflow.

## Requirements
- Python 3.x
- Packages:
  - `pyserial`
  - `openpyxl`
  - `PyQt6`
  - `pyinstaller` (for build)

## Run (source)
```bash
python 00_src/EEPROM_Reader-lite.py
```

## Build (exe)
Reference command in `05_build/build_cmd.txt`.

Recommended from project root:
```bash
python -m PyInstaller --noconsole --onefile --exclude-module pandas --exclude-module numpy --exclude-module matplotlib --icon=05_build/newicon.ico --distpath 06_deploy --workpath 05_build/build --specpath 05_build 00_src/EEPROM_Reader-lite.py
```

Output:
- `06_deploy/EEPROM_Reader-lite.exe`
