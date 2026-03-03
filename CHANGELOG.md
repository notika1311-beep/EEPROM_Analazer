# Changelog

## 2026-03-03
- Fix: serial command miss issue in `EEPROM_Reader-lite.py`.
- Improve: added command wake-up ENTER before first/idle transmission to avoid dropped shell command on target.
- Improve: added TX flush and lock for reliable command write ordering.
- Improve: reset serial input/output buffers right after connection open.
- Feature: added NVROM viewer/editor tab.
- Feature: supports `nvrom list` parsing (including wrapped multi-line hex data).
- Feature: supports `nvrom write <ID> <SIZE> <HEX...>` by double-click editing.
- Feature: supports `nvrom flush` command via GUI button.

## 2026-01-28
- Initial lightweight release of AMI EEPROM Analyzer.
- Added Excel map loading and EEPROM read/write GUI workflow.
- Added onefile build command for PyInstaller with `newicon.ico`.
