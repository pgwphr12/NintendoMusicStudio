# Nintendo Music Studio 1.6.5

## 기존 여백이 있어도 화면 끝 맞춤

녹화뷰 꾸미기에 파형 좌우 끝 맞춤 옵션을 추가했습니다(기본 켜짐). 이전 설정에 가로 여백이 남아 있어도 바깥 열의 파형은1920 논리 캔버스 양끝까지 그립니다. 이름 위치와 열 사이 간격은 보존합니다. 여백대로 표시하려면 옵션을 끄세요. 이전의 여백 X=0 수동 설정 안내는 이 옵션을 끈 경우에만 해당합니다.1920×1080 및2560×1440, 저장 여백32 조건에서 양끝 픽셀 검사를 통과했습니다. 버전1.6.5 유지.


## 흰색 기본 파형과 좌우 끝 정렬

녹화뷰 기본 파형은 흰색입니다. 직접 지정한 채널 색상과 음소거 회색 표시는 유지합니다. 이름 색상을 따로 지정하지 않았다면 파형 색상을 따릅니다. 파형의 좌우 안쪽 여백을 제거했고 새 설정의 가로 외부 여백도0입니다. 기존에 저장한 여백은 보존하므로 화면 끝까지 붙이려면 여백 X를0으로 설정 후 적용하세요. 기존 채널 색상을 흰색 기본값으로 되돌리려면 해당 파형 색상을 비우고 적용하세요. 일반 화면·오디오는 변경하지 않습니다. 버전1.6.5 유지.


## 녹화뷰 배경 구분

- 기본 녹화뷰는 검은 전체 배경에 파형과 채널 이름만 표시합니다. 파형 칸 배경은 기본으로 숨깁니다. 녹화뷰에는 격자선도 표시하지 않습니다.
- 전체 배경색과 파형 칸 배경 설정을 분리했습니다. 리모컨 → 녹화뷰 꾸미기에서 칸 스타일을 기존 교차 색상 / 단색 / 파형 칸 숨기기 중 선택할 수 있습니다. 단색의 칸 색상도 따로 지정합니다.
- 이전에 지정한 전체 배경색은 보존합니다. 검정으로 되돌리려면 전체 배경색을 비우거나 #000000으로 설정하고 적용하세요. 전체 초기화도 검은 배경·칸 숨김으로 되돌립니다.
- 일반 화면과 오디오는 변경하지 않습니다. 버전은1.6.5 유지입니다.


## 색상 선택 창 보완

- 녹화뷰의 파형·이름·배경 색상 선택 창을 꾸미기 창 앞과 모니터 작업 영역 안에 배치합니다.
- Windows 색상 창 생성에 실패하면 오류를 표시하며, 색상 코드 직접 입력도 유지합니다.
- 꾸미기 창의 Tab 키 이동을 지원합니다. 색상 선택 뒤 적용을 누르면 저장됩니다.
- 실제 Windows 색상 대화상자의 확인·취소·RGB 반영·저장을 일반 창/전체화면에서 검사했습니다(dummy 오디오). 사용자가 보고한 미표시 증상은 테스트 환경에서는 재현되지 않아, 정확한 발생 원인을 확정하지 않았습니다.


- **녹화뷰 꾸미기**: 채널별 파형 색상·이름·이름 색상, 글꼴·크기·굵기, 선 굵기, 배경색을 지정할 수 있습니다.
- 녹화뷰의 열 수·여백·채널 간격과 이름 위치·좌우/상하 오프셋·이름 표시 여부를 조정할 수 있습니다.
- 리모컨(F12) → **녹화뷰 꾸미기…** → **적용**으로 저장하고, 녹화뷰(F9)에서 확인하세요. 일반 화면과 실제 오디오에는 적용하지 않습니다.
- 이름을 비우면 원래 이름, 색상을 비우면 기본 색상, 글자 크기0은 자동 맞춤입니다. 채널 초기화·전체 초기화를 지원합니다. 설정은 기존 설정 파일 옆 `.recording` 파일에 별도 저장합니다.
- **기타 파형**을 별도로 제공합니다. 구 파형의 각진 모양과 중앙 근처 상승 교차점을 유지하며, 실제 샘플의 소수점 위치와 일관된 교차점 선택으로 떨림을 줄입니다. 표준 파형처럼 이전·다음 선의 모양을 섞지 않습니다. 기존 구 파형은 유지합니다.
- Joyful Start.vgm에서 반복 파형의 서로 다른 교차점을 번갈아 잡던 현상을 줄였습니다. 자연스러운 음색·잡음 변화까지 고정하지 않습니다.
- 코르스코프의 첫 음 임시 확대와 조용한 구간의 재확대를 제거해 반복음의 표시 크기 변화를 줄였습니다. 새로 더 큰 신호가 나오면 넘침 방지를 위해 축소할 수 있습니다.

검증: 녹화뷰 설정 저장·재실행·초기화·한국어/영어 전환, 일반 화면 적용 전후 픽셀 동일, 재생 상태 불변, 색상/배경 렌더링, Unicode 이름, 잘못된 설정값, 각진 파형/중앙 정렬/60·144Hz 시간 동작, 코르스코프 높이 안정화 검사. UI 검사는 숨김 창과 dummy 오디오를 사용했습니다. 실제 모니터에서의 체감 부드러움과 모든 음원에 대한 검사는 미실시입니다.

# Nintendo Music Studio 1.6.5

- Recording-view customization: per-channel waveform color, display name and label color; font, size, weight, line width and background color.
- Adjustable recording-view columns, margins, gaps, label placement and offsets; optional labels and reset controls.
- Open Remote (F12) → Recording customization → Apply, then Recording view (F9). Normal view and audio remain unchanged.
- Empty names/colors restore original names/default colors. Font size0 means automatic fitting. Preferences persist in a separate `.recording` file beside the existing settings file.
- Other waveform keeps angular legacy-style drawing and a central rising-edge trigger, with fractional positioning and consistent crossing selection to reduce jitter. It does not morph consecutive shapes. Legacy, Corrscope and Standard remain available.
- Reduced harmonic crossing switches in Joyful Start.vgm; natural transients and noise still vary.
- Corrscope holds its calibrated gain through quieter passages instead of repeatedly enlarging the same note; larger signals can reduce gain to prevent clipping.

Validation includes recording-only pixel isolation, Unicode/settings roundtrip, restart/reset, live KO/EN switching, layout, rendered colors/background, playback-state preservation, angular edges, central alignment, refresh timing and Corrscope gain tests. UI checks use hidden windows and dummy audio. Physical-monitor smoothness and all-song behavior have not been verified.
