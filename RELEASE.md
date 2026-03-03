# Release Workflow

이 문서는 `AMI_EEPROM_Analazer`의 버전/릴리스 절차를 정리합니다.

## 1) 버전 업데이트

1. `00_src/version.py`의 `APP_VERSION` 값을 올립니다.
2. `CHANGELOG.md`에 변경 내용을 추가합니다.

예시:

```python
APP_VERSION = "1.0.1"
```

## 2) 릴리스 빌드

`05_build` 폴더에서 아래 명령을 실행합니다.

```powershell
powershell -ExecutionPolicy Bypass -File build_release.ps1
```

빌드 산출물:

- `06_deploy/EEPROM_Reader-lite_v<APP_VERSION>.exe`

## 3) Git 커밋/태그

릴리스 커밋 생성:

```bash
git add 00_src/version.py CHANGELOG.md RELEASE.md .gitignore
git commit -m "chore(release): v1.0.1"
```

태그 생성 및 푸시:

```bash
git tag -a v1.0.1 -m "Release v1.0.1"
git push origin main
git push origin v1.0.1
```

## 4) 권장 운영 규칙

- 기능 단위 커밋: `feat: ...`
- 버그 수정 커밋: `fix: ...`
- 릴리스 커밋: `chore(release): vX.Y.Z`
- 태그명은 코드 버전과 동일하게 `vX.Y.Z` 사용

## 5) 버전 체계

`MAJOR.MINOR.PATCH` 권장:

- `MAJOR`: 호환성 깨지는 변경
- `MINOR`: 기능 추가 (하위호환 유지)
- `PATCH`: 버그 수정/안정화

