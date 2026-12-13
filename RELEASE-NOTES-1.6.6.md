# Nintendo Music Studio 1.6.6

### 보조 창과 트랙 목록 개선

리모컨, EQ, 녹화뷰 꾸미기, 스펙트럼 선택, 숨긴 채널, 내보내기, 정보 창을
어두운 배경·민트색 강조로 통일했습니다. MIDI 음색과 샘플레이트 메뉴도 같은 디자인입니다.
파일·색상·글꼴을 실제로 선택하는 Windows 공통 대화상자는 시스템 방식을 유지합니다.
고대비 접근성 설정에서는 시스템 기본 표시를 우선합니다.
Tracks는 검색 가능한 별도 목록 창으로 변경했습니다. 오른쪽 세로 스크롤바와
마우스 휠을 지원하며 더블클릭/Enter/재생 버튼으로 원래 번호의 곡을 재생합니다.
검색 결과가 없으면 재생 버튼을 비활성화합니다. 긴 이름은 가로로 스크롤할 수 있습니다.

### Tool windows and track picker

Remote, EQ, recording customization, spectrum choices, hidden channels, export
and About share a dark/mint style. MIDI and sample-rate menus are also themed.
Windows file/color/font pickers remain system dialogs; high-contrast mode keeps
system controls. Tracks opens a searchable list with a right-side scrollbar,
mouse wheel support, and double-click/Enter/Play selection using original track
indices. Long names can scroll horizontally; empty results disable Play.


## 1.6.6 — Corrscope 음높이 색상

녹화뷰에서 리모컨(F12) → 녹화뷰 꾸미기 → 채널 선택 → 파형 색상 방식에서
‘음높이 색상 (Corrscope)’를 선택하고 적용합니다. ‘선택한 방식을 전체 채널에 적용’은
색상 방식만 전체에 복사하며 채널 이름과 기존 고정 색은 보존합니다.
전체 채널 음높이 색상 체크로 한 번에 켜고 끌 수도 있습니다.
무음은 지정한 고정 색(미지정 시 흰색), 음소거는 기존 회색으로 표시합니다.
채널 이름은 기존 지정 색을 유지하며 기본 왼쪽 위치는 파형 왼쪽에서 4px로 이동했습니다.
일반 화면, 파형 모양, 오디오 및 WAV 추출에는 영향을 주지 않습니다.
기본값은 기존 흰색/고정 색 유지이며 이 기능을 켜면 음높이에 따라 바뀝니다.
Corrscope 0.11.1의 12음 색상표·256단계 원형 색상표·음높이 계산식을 사용합니다(BSD-2-Clause).
실시간 주파수 추정에 따라 색이 정해지므로 복합음·드럼은 음표 악보와 일치한다는 보장은 없습니다.


## 1.6.6 — Corrscope pitch colors

In Recording view, open Remote (F12) → Customize recording, select a channel,
choose Pitch colors (Corrscope), then Apply. Apply this mode to all channels
copies only the color mode and keeps saved names and fixed colors. The global
checkbox also enables/disables all channels. Silence falls back to the saved
fixed color (white by default); muted channels stay gray. Label colors stay fixed.
Default left labels now start 4px from the waveform left edge. Normal view,
waveform geometry, audio and WAV exports remain unchanged. Fixed colors remain
the default. Based on Corrscope 0.11.1's BSD-2-Clause 12-note palette and 256-entry
circular colormap. Complex/noisy audio may not have one unambiguous note.

