# 1.6.6b

- 녹화뷰에 옅은 파형 칸 테두리 켜기/끄기 추가 (기본 꺼짐).
- 녹화뷰 꾸미기는 자동 저장/복원하지 않습니다. 적용은 현재 실행에만 유지됩니다.
- ‘파일로 저장…’으로 .nmsrecording 파일을 만들고 ‘파일 불러오기…’로 재사용합니다. 저장하면 현재 편집한 내용도 적용됩니다.
- ‘기존 녹화뷰로 복원’은 색상·이름·글꼴·배치·테두리를 기본 녹화뷰로 즉시 되돌립니다. 저장 파일은 삭제하지 않습니다.
- 이전 자동 저장 .recording 파일은 보존하며 파일 불러오기에서 직접 선택할 수 있습니다.
- 1.6.6의 Corrscope 색상, 도구 창 디자인, 트랙 선택 개선을 포함합니다.

## English

- Optional subtle recording-view lane outlines (off by default).
- Recording appearance is session-only: no automatic save or restore.
- Save to file / Load file use .nmsrecording presets, including colors, channel labels, fonts, layout and outlines. Saving also applies the current edits.
- Restore default recording view applies immediately without deleting saved presets.
- Legacy .recording files are left untouched and may be loaded explicitly.
- Includes all 1.6.6 pitch-color, tool-window and track-picker improvements.

# Nintendo Music Studio 1.6.6

### Tool windows and track picker

Remote, EQ, recording customization, spectrum choices, hidden channels, export
and About share a dark/mint style. MIDI and sample-rate menus are also themed.
Windows file/color/font pickers remain system dialogs; high-contrast mode keeps
system controls. Tracks opens a searchable list with a right-side scrollbar,
mouse wheel support, and double-click/Enter/Play selection using original track
indices. Long names can scroll horizontally; empty results disable Play.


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


Fit waveforms to screen edges is now enabled by default in recording customization. Outer-column waves reach both canvas edges even with previously saved horizontal margins; label positions and interior column gaps remain unchanged. Disable it to honor the lane margins. Verified both endpoint pixels with saved margin32 at1920x1080 and2560x1440. Version1.6.5 remains unchanged.


Recording waveforms default to white, preserving explicit channel colors and muted gray. Wave drawing reaches both lane edges. New horizontal outer margins default to0; previously saved margins remain user-controlled. Set margin X to0 for screen edges. Clear a channel's custom wave color to restore white. Normal view and audio remain unchanged. Version1.6.5.


Recording view now defaults to a plain black background with only waveforms and channel labels. Overall background and lane background are separate. Choose alternating, solid (custom color), or hidden lanes in Recording customization. Existing custom overall colors are preserved; clear the overall color or enter #000000 to restore black. Normal view and audio are unchanged. Version remains1.6.5.


Color-picker correction: recording-view color dialogs are explicitly placed above the editor and inside the monitor work area. Native dialog failures display an error. Tab navigation is enabled. Real native color acceptance/cancellation was tested for all three fields in windowed/fullscreen dummy-audio tests; the originally reported invisible-dialog symptom was not reproduced locally. Version remains1.6.5.


- Recording-view customization: per-channel waveform color, display name and label color; font, size, weight, line width and background color.
- Adjustable recording-view columns, margins, gaps, label placement and offsets; optional labels and reset controls.
- Open Remote (F12) → Recording customization → Apply, then Recording view (F9). Normal view and audio remain unchanged.
- Empty names/colors restore original names/default colors. Font size0 means automatic fitting. Preferences persist in a separate `.recording` file beside the existing settings file.
- Other waveform keeps angular legacy-style drawing and a central rising-edge trigger, with fractional positioning and consistent crossing selection to reduce jitter. It does not morph consecutive shapes. Legacy, Corrscope and Standard remain available.
- Reduced harmonic crossing switches in Joyful Start.vgm; natural transients and noise still vary.
- Corrscope holds its calibrated gain through quieter passages instead of repeatedly enlarging the same note; larger signals can reduce gain to prevent clipping.

Validation includes recording-only pixel isolation, Unicode/settings roundtrip, restart/reset, live KO/EN switching, layout, rendered colors/background, playback-state preservation, angular edges, central alignment, refresh timing and Corrscope gain tests. UI checks use hidden windows and dummy audio. Physical-monitor smoothness and all-song behavior have not been verified.

---



# 1.6.5h waveform update

Remote adds a separate Other waveform mode; Legacy, Corrscope and Standard remain available. Other retains a legacy-centered view with fractional sample matching and eased display gain. Audio is unchanged. Corrscope calibrates at the first real signal and holds its scale through quiet passages/silence, avoiding first-note oversizing and repeated automatic gain pumping. A newly larger signal may lower the scale for clipping protection. Existing mode preferences remain unchanged. See RELEASE-NOTES-1.6.5h.md.


## Nintendo Music Studio 1.6.5h

The final Setup page provides independent, default-checked launch and desktop shortcut options. After the installation directory page, choose whether to register file types and select individual extensions. Only the selected types are registered as Windows Default apps candidates, without changing existing defaults. Select Nintendo Music Studio in Windows Settings when desired. Existing 1.6.5h users must run this improved same-version Setup manually.

GBS CPU timing now uses the implemented instructions’ actual machine-cycle durations instead of a fixed4cycles per opcode, correcting CPU-timed PCM voice playback. Game Boy high-frequency wave playback also uses the actual active wave-table average, fixing attenuation of NR32 PCM speech such as Pikachu voices. The legacy option is shortened to “Legacy waveform”; behavior is unchanged. See RELEASE-NOTES-1.6.4.md.

- English is the default when no language preference exists. Saved Korean/English choices remain unchanged.
- All formats use master0–100% and common/individual channels0–200%; the MIDI500% extension has been removed. Older excessive gain settings are capped.
- Manual **SF2/DLS selection** works without VirtualMIDISynth and persists across restarts. Only VMS import/follow actions require VMS.
- Corrscope is the default. The remote offers **Standard waveform** and **Legacy waveform** as alternatives. Frames are displayed directly, without morphing between traces; FFT reuse and a bounded channel worker pool improve result cadence at the monitor refresh rate.
- The F8 menu has a persistent **Search same-folder sound banks** option, on by default (DLS then SF2). Turn it off to use your selected bank. Selecting a bank manually turns it off; it can be enabled again. Toggling reloads the current MIDI from the beginning.

Corrscope display scaling reduces differences between songs, retaining the NSF 4x reference and applying a single gain to the trace. Held envelopes preserve note releases and silence; shape, timing, DC offset, audio and trigger inputs stay intact. The remote opens and reopens within the monitor work area, clear of the taskbar.

The remote now offers **Corrscope waveform** below the legacy option, using a native translation of the actual corrscope 0.11.1 default correlation/period/pitch-tracking code on a separate worker. The middle **Language** selector switches Korean/English immediately and saves the choice. Existing standard and legacy waveform paths stay separate.

Standard waveform motion is restored to stable 1.6.3. Legacy keeps its original integer rising-edge trigger and pixel buckets, with the reference search moved to the center and a small free range rather than a fixed zero-height center. Tool window overlaps, DPI sizing and duplicated text rendering were also fixed.

Export uses the modern Windows folder picker, starting beside the source music. Results go into a song-named subfolder, with a numeric suffix if it already exists. Used-channel WAV exports now include the decoder's original `master.wav`, with the same duration and loops. Export remains dry 48kHz stereo PCM16. See RELEASE-NOTES-1.6.3.1h.md.

## Current test build 1.6.3-beta 10

After a non-repeating track reaches EOF, the audio becomes silent while the waveform history continues scrolling with silence; the transport remains in its playing state. Repeat still loops at the track boundary. Selecting another track, opening a supported file, or dropping one into the player starts playback. See RELEASE-NOTES-1.6.3-beta-10.md.

### Earlier test notes

## Nintendo Music Studio 1.6.3

The remote can select the 1.6.2 waveform motion. Export creates individual audible channel WAVs or a dry mix; output is 48 kHz stereo PCM16. Recorded loop repeats are supported for VGM/VGZ and supported game audio streams. VGM loop segments containing data blocks and recorded loops in other formats are not yet supported. User audio and sound banks are not included. See RELEASE-NOTES-1.6.3.md for details.

## Current test build 1.6.3-beta 7

Exact sibling DLS -> SF2 -> VMS configured font; existing Windows fallback without VMS. DLS2 PCM regions/articulation supported. Local fonts are protected from VMS live replacement. All85NSMB MIDIs tested:80audible and5valid empty originals. No supplied music/banks included. See RELEASE-NOTES-1.6.3-beta-7.md.

### Earlier beta6 notes

## Beta 6 smooth-render revision

Reduced waveform matching/history overhead, cached outlined label coverage, and refresh-time-based display transitions. Audio remains unchanged. Native1080p rendering benchmark improved; physical refresh/VRR remains unverified. Beta6 label retained.

## Corrected beta 6 (2026-11-10)

Real-shape waveform alignment reduces drift without fixing an edge to zero. Conservative whole-sequence MP2K analysis hides unused GBA PSG channels; PCM remains visible. Unsupported driver/commands stay visible. Show all channels remains available in the remote.

# Latest test1.6.3-beta 6

Whole-song YM2612 FM/DAC usage replaces forced base-YM visibility. Only NES5/GB4/SNES8 base exceptions remain. A saved remote Show all channels checkbox temporarily overrides automatic/manual hiding without changing audio controls. Unproven usage/unknown execution ends remain visible rather than guessing from an intro or live signal.

# Previous test1.6.3-beta 6

YM3812/YM3526 primary and auxiliary channels now use a precomputed whole-song key/rhythm usage mask. Late notes are visible before playback; silence/mute/gain do not alter visibility. Decoder channels and real audio remain intact.

The latest captured waveform now runs freely: neither the left edge nor midpoint is locked to a zero crossing. Fractional display interpolation, real peaks, pause behavior and recording channel names remain. No artificial motion is generated. See RELEASE-NOTES-1.6.3-beta-6.md.

# Previous test1.6.3-beta 5

Recording view now contains only the selected visualization: channel names retained; no track/time text, grid, controls or status overlay. Normal view and the independent F12 remote remain.

Display-only waveform stabilization: DC-relative Schmitt trigger, fractional alignment/integrated pixel buckets, consistent vertical midpoint and trigger headroom at4096 samples. Real peaks and noise/transient updates are retained; decoded/audio output samples are unchanged. See RELEASE-NOTES-1.6.3-beta-5.md.

# Previous test1.6.3-beta 4

Without VirtualMIDISynth, Windows default MIDI bank lookup now tries both registry views and validated standard system paths, skipping stale or corrupt registrations. Real internal synthesis/channel waveforms remain enabled. No Windows/user sound bank is bundled. See RELEASE-NOTES-1.6.3-beta-4.md; exact error on the reporting PC has not yet been captured.

# Previous test1.6.3-beta 3

Added bounded VGM1.72 YM3526 playback (slogic.vgm) and mixed SN76489 + ES5506 support (1794124986077.vgm). Both supplied files passed full-timeline rendering, stems/mute/replay/seek and offscreen player checks. Original music is not redistributed.

Recognized Furnace ES5506 reset exports now reproduce the tracker's configured native rate, correcting the supplied lobby VGM's octave loss. Exact creator metadata plus a strict initialization signature are required. Generic ES5506 pitch, VGM event timing, other chips and the source file remain unchanged. See RELEASE-NOTES-1.6.3-beta-3.md. Keep pitch/speed1.00x when comparing. Existing F12 remote and hidden-channel controls remain.


# Previous test1.6.3-beta 2

F12 or the normal-view **Remote (F12)** button immediately left of Reverb toggles the remote independently. F9 only changes recording view; no automatic remote open/close, including startup. The remote button and footer shortcuts are hidden in recording view. F12 works from the main and known auxiliary windows. Closing the remote leaves recording unchanged. F10 retains Default apps. Future test labels use X.Y.Z-beta N. Earlier F9 auto-open records below are historical.


# Previous test1.6.3-1 beta

Right-click a channel waveform cell to hide it without muting or changing gain. F9 recording remote → Hidden channels lists manually hidden channels and restores selected/all entries. Preferences persist by system/channel label and duplicate occurrence. Existing automatic unused-channel filtering remains independent; stereo spectra are unaffected. Previous stable1.6.2 is preserved. Earlier stable documentation follows.


# Nintendo Music Studio 1.6.2

Windows x64 game-music, ordinary audio and MIDI player. This stable build consolidates test iterations1–12 and fixes mixed per-channel gains being overwritten on same-song stop/replay/seek.

Extract and run **NintendoMusicStudio.exe**; no sidecar DLL is needed. User media/settings and earlier builds are preserved.

- F6: waveform/spectrum. F7: modeless direct choice of bars, lines or scrolling; scrolling is the default type, saved choices persist.
- F9: recording view and separate remote. F11: fullscreen. F1: About.
- Saved common channel gain takes priority for a different song. Current mixed per-channel edits survive stop/play/seek; mute/master stay independent.
- MesenCE-style20band EQ, integer/direct gain entry, pitch/speed/reverb controls.

Supports NSF/NSFE, SPC, GBS, GSF,2SF,USF,VGM/VGZ and other supported game-music backends, ordinary audio and MIDI; not every chip/driver/file is supported. External MIDI direct output is separate from internal PCM visualizations/effects. User/system banks are referenced locally.

Direct ROM playback is limited to13verified GBA profiles and49SMB1-family NES NROM32 program fingerprints, not all ROMs. GBA PCM lanes are dynamic voice slots, not fixed instrument tracks. GB compatibility uses GB CPU execution with AGB APU, not native GBA ARM/FIFO execution.

See LICENSE, THIRD_PARTY_NOTICES.md, SOURCE.md, VALIDATION.md and RELEASE-NOTES-1.6.2.md. **NintendoMusicStudio-1.6.2-Source.zip** contains complete corresponding source, marked modifications, notices and relinking/build instructions. No game music/ROM/BIOS/user banks/settings are shipped. Unsigned executable. Earlier documentation is retained under docs/PRE-RELEASE-162-README.en.md. Future test labels use **1.6.3-1 beta**.


# Nintendo Music Studio 1.6.5h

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


In 1.6.5h, the bundled decoder implementations are grouped into NMSPlayback.dll, rather than a separate DLL per vendor. SDL2.dll handles audio output. All DLLs are placed directly beside the player executable. Setup and update checks require Windows .NET Framework 4.x.


1.6.5h Setup uses the standard NSIS installation wizard: Welcome → License → Installation folder → Install → Finish, with the standard uninstall wizard. It installs the same player/DLLs and keeps the existing update check.