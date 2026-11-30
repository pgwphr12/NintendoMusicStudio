# Nintendo Music Studio 1.6.4b

- 재생·디코더 코드를 NMSPlayback.dll로 분리하고 오디오 출력은 SDL2.dll로 분리했습니다. EXE와 모든 DLL은 같은 설치 폴더에 있습니다.
- Windows x64 Setup 설치본을 제공합니다. 사용자별 설치·시작 메뉴·앱 제거를 지원합니다.
- 실행 시 업데이트를 확인합니다. 새 버전이 있으면 설치 여부를 묻고, 승인 후 공개 GitHub Setup을 내려받아 SHA-256을 확인합니다.
- 플레이어 정보(F1)에 업데이트 확인 버튼을 추가했습니다.
- 기존 사용자 설정과 음악 파일을 보존합니다. 기존 1.6.4 재생 코어와 음색·효과 알고리즘은 유지합니다.

## English

- Moved the playback/decoder code into NMSPlayback.dll and audio output into SDL2.dll beside the player EXE. Microsoft VC143 runtime DLLs are shipped alongside it.
- Added a per-user Windows x64 Setup installer, Start menu shortcut and uninstaller.
- Added startup update checks and a manual check in About (F1). A newer published Setup is downloaded only after confirmation and verified against GitHub's SHA-256 asset digest.
- Preserved existing preferences, music files and the 1.6.4 playback algorithms.

Update source: https://github.com/pgwphr12/NintendoMusicStudio/releases/latest
Setup asset naming: NintendoMusicStudio-<version>-Windows-x64-Setup.exe. Publish as a non-prerelease with a GitHub SHA-256 digest.
This build is unsigned. It does not upload releases or alter drivers/system Windows features.


1.6.4b Setup uses the standard NSIS installation wizard: Welcome → License → Installation folder → Install → Finish, with the standard uninstall wizard. It installs the same player/DLLs and keeps the existing update check.


## Same-version Setup improvement
- Short localized launch caption; independent default-checked desktop shortcut option.
- A dedicated page after the installation directory lets you skip registration or choose individual extensions; preserve Windows defaults and UserChoice.
- Remove only registrations still owned by this installation and matching desktop shortcuts.
- Version remains 1.6.4b; playback binaries unchanged.
