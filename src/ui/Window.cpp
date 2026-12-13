#include <tuple>
#include "Window.hpp"
#include "app/Updates.hpp"
#include "ToolLayout.hpp"
#include "ToolTheme.hpp"
#include "UiLanguage.hpp"
#include "ChannelLayout.hpp"
#include "formats/Midi.hpp"
#include "formats/MidiDevice.hpp"
#include "app/WindowsIntegration.hpp"
#include "visualizer/Envelope.hpp"
#include "visualizer/CorrscopeColor.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <commdlg.h>
#include <cstdio>
#include <fstream>
#include <future>
#include <map>
#include <shellapi.h>
#include <windowsx.h>
namespace ngmv {
void Window::setWaveformZoomStep(int step) {
    waveformZoomStep_ = std::clamp(step, 0, 32);
    windowSamples_ = waveformZoomStep_ == 0
                         ? 4096
                         : std::clamp(int(std::lround(2048.0 / waveformZoomStep_)), 64, 4096);
}
int Window::waveformZoomStepForChannel(size_t channel) const {
    return channel < channelWaveformZoomSteps_.size() && channelWaveformZoomSteps_[channel] >= 0
               ? channelWaveformZoomSteps_[channel]
               : waveformZoomStep_;
}
int Window::waveformSamplesForChannel(size_t channel) const {
    const int step = waveformZoomStepForChannel(channel);
    return step == 0 ? 4096 : std::clamp(int(std::lround(2048.0 / step)), 64, 4096);
}
std::string Window::waveformZoomSettingKey(size_t channel) const {
    const auto &tracks = player_.tracks();
    const std::string system = player_.track() >= 0 && size_t(player_.track()) < tracks.size()
                                   ? tracks[size_t(player_.track())].system
                                   : std::string{};
    const std::string path = file_.lexically_normal().generic_u8string();
    uint64_t hash = 1469598103934665603ull;
    for (unsigned char byte : path) {
        hash ^= byte;
        hash *= 1099511628211ull;
    }
    const std::string identity = "wavezoom." + std::to_string(hash) + "." +
                                 std::to_string(player_.track()) + "." + std::to_string(channel);
    return desktop::Settings::channelKey(system, identity);
}
void Window::loadChannelWaveformZooms() {
    selectedWaveZoomChannel_ = -1;
    channelWaveformZoomSteps_.assign(player_.channels().size(), -1);
    const auto &channels = player_.channels();
    for (size_t i = 0; i < channels.size(); ++i) {
        if (preferencesEnabled_)
            channelWaveformZoomSteps_[i] = preferences_.get(waveformZoomSettingKey(i), -1, -1, 32);
    }
}
void Window::setSelectedWaveformZoomStep(int step) {
    step = std::clamp(step, 0, 32);
    if (selectedWaveZoomChannel_ < 0 ||
        size_t(selectedWaveZoomChannel_) >= channelWaveformZoomSteps_.size()) {
        setWaveformZoomStep(step);
        return;
    }
    const size_t channel = size_t(selectedWaveZoomChannel_);
    channelWaveformZoomSteps_[channel] = step;
    if (preferencesEnabled_)
        preferences_.values[waveformZoomSettingKey(channel)] = step;
}
std::wstring wide(const std::string &s) {
    if (s.empty())
        return {};
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), int(s.size()), nullptr, 0);
    UINT cp = CP_UTF8;
    if (!n) {
        cp = CP_ACP;
        n = MultiByteToWideChar(cp, 0, s.data(), int(s.size()), nullptr, 0);
    }
    std::wstring out(n, 0);
    MultiByteToWideChar(cp, 0, s.data(), int(s.size()), out.data(), n);
    return out;
}
// GDI objects are reused on the UI thread and released when the thread exits.
static const std::wstring DefaultDrawingFace=L"Segoe UI";
struct DrawingResources {
    std::map<COLORREF, HBRUSH> brushes;
    std::map<std::pair<COLORREF, int>, HPEN> pens;
    std::map<std::wstring,std::map<std::pair<int,bool>,HFONT>> fonts;
    ~DrawingResources() {
        for (auto &entry : brushes)
            DeleteObject(entry.second);
        for (auto &entry : pens)
            DeleteObject(entry.second);
        for (auto &family : fonts)for(auto& entry:family.second)
            DeleteObject(entry.second);
    }
    HBRUSH brush(COLORREF color) {
        auto &value = brushes[color];
        if (!value)
            value = CreateSolidBrush(color);
        return value;
    }
    HPEN pen(COLORREF color, int width) {
        auto &value = pens[{color, width}];
        if (!value)
            value = CreatePen(PS_SOLID, width, color);
        return value;
    }
    HFONT font(int size, bool bold, const std::wstring& face=DefaultDrawingFace) {
        auto &value = fonts[face][{size,bold}];
        if (!value)
            value = CreateFontW(-size, 0, 0, 0, bold ? FW_SEMIBOLD : FW_NORMAL, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face.c_str());
        return value;
    }
};
static thread_local DrawingResources drawing;
static void fill(HDC dc, RECT r, COLORREF color) {
    FillRect(dc, &r, drawing.brush(color));
}
static void text(HDC dc, const std::wstring &s, int x, int y, int w, int h, int size,
                 COLORREF color, bool bold = false,bool localize=true,const std::wstring& face=DefaultDrawingFace) {
    auto old = SelectObject(dc, drawing.font(size, bold,face));
    SetTextColor(dc, color);
    SetBkMode(dc, TRANSPARENT);
    RECT r{x, y, x + w, y + h};
    auto caption=localize?translateUi(s):s;
    if(uiEnglish()&&localize&&!caption.empty()){
        SIZE extent{};GetTextExtentPoint32W(dc,caption.c_str(),int(caption.size()),&extent);
        if(extent.cx>w&&w>0)SelectObject(dc,drawing.font(std::max(8,int(double(size)*w/extent.cx)),bold,face));
    }
    DrawTextW(dc, caption.c_str(), -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(dc, old);
}
static void line(HDC dc, int x1, int y1, int x2, int y2, COLORREF color, int width = 1) {
    auto old = SelectObject(dc, drawing.pen(color, width));
    MoveToEx(dc, x1, y1, nullptr);
    LineTo(dc, x2, y2);
    SelectObject(dc, old);
}
static std::wstring channelLabel(const std::string &name, bool) {
    return wide(name);
}
static std::wstring time(double s) {
    int n = std::max(0, int(s));
    wchar_t b[40];
    swprintf_s(b, L"%02d:%02d", n / 60, n % 60);
    return b;
}
static constexpr int EqualizerButtonX=1680, EqualizerButtonWidth=180;
static constexpr int RemoteButtonX=1030,RemoteButtonWidth=190;
static void button(HDC dc, const wchar_t *s, int x, int y, int w, bool active = false,bool enabled=true) {
    fill(dc, {x, y, x + w, y + 50}, active ? RGB(31, 76, 76) : RGB(28, 34, 46));
    text(dc, s, x + 16, y, w - 28, 50, 20, !enabled?RGB(118,136,158):active ? RGB(101, 237, 204) : RGB(214, 220, 235));
}
static void volumeButton(HDC dc, const wchar_t *label, int x, int y, int size = 32) {
    fill(dc, {x, y, x + size, y + size - 2}, RGB(28, 34, 46));
    text(dc, label, x + size / 4, y, size * 3 / 4, size - 2, size * 5 / 8, RGB(214, 220, 235));
}
void Window::report(const std::exception &e) {
    message_ = wide(e.what());
    MessageBoxW(hwnd_, message_.c_str(), L"Nintendo Music Studio", MB_OK | MB_ICONERROR);
}
void Window::showAbout() {
    if (aboutWindow_ && IsWindow(aboutWindow_)) {
        ShowWindow(aboutWindow_, screenshot_.empty() ? SW_SHOWNORMAL : SW_SHOWNOACTIVATE);
        if (screenshot_.empty())
            SetForegroundWindow(aboutWindow_);
        return;
    }
    auto instance = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hwnd_, GWLP_HINSTANCE));
    WNDCLASSW wc{};
    wc.hInstance = instance;
    wc.lpszClassName = L"NintendoMusicStudioInfo";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpfnWndProc = [](HWND h, UINT message, WPARAM a, LPARAM b) -> LRESULT {
        auto self = reinterpret_cast<Window *>(GetWindowLongPtrW(h, GWLP_USERDATA));
        if (message == WM_NCCREATE) {
            self = static_cast<Window *>(reinterpret_cast<CREATESTRUCTW *>(b)->lpCreateParams);
            SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        if (message == WM_CREATE) {
            auto font = GetStockObject(DEFAULT_GUI_FONT);
            HWND body = CreateWindowExW(
                WS_EX_CLIENTEDGE, L"EDIT",
                L"Nintendo Music Studio 1.6.6b\r\n\r\n재생 · 파형/스펙트럼 · 채널 음량/음소거 · 폴더 "
                L"재생\r\n\r\n"
                L"NSF/NSFE · SPC · GBS · GSF · 2SF · USF · BCSTM/BCWAV · BRSTM/BNS · ADX · VGM/VGZ\r\n"
                L"Wii/GameCube: 검증된 BRSTM/BNS/ADX 스트림 파일만. 디스크 이미지/ROM 음악 추출은 미지원\r\n"
                L"일반 오디오: MP3 · WAV · OGG(Vorbis) · FLAC\r\n"
                L"F6 파형/스펙트럼 · F7 스펙트럼 종류 선택 · F9 녹화뷰 · F12 리모컨\r\n"
                L"NES ROM: 검증된 Super Mario Bros. NROM32 프로그램의 음악 선택(.nes)\r\n"
                L"GBA ROM: 검증된 Super Mario Advance 1–4 판본의 곡 선택 재생(.gba). 그 외 ROM은 미지원\r\n"
                L"MIDI: MID · MIDI (format0/1), Windows 기본 MIDI 장치 또는 내부 합성(SF2/DLS) · F8 선택\r\n"
                L"추가 VGM: YM2612 · YM3812 · MSM6295 · K051649 · ES5506 · AY8930\r\n"
                L"ES5506: 32개 음성 및 BUS RESIDUAL · AY8930: 3채널. 모든 칩/조합의 지원 완료를 뜻하지 "
                L"않습니다.\r\n\r\n"
                L"프로그램 라이선스와 구성별 조건: LICENSE-REVIEW.md / licenses 폴더.\r\n"
                L"음악 파일의 권리는 프로그램 코드와 별개입니다.\r\n\r\n"
                L"이 창을 열어 둔 상태에서도 본창의 재생·음량·채널 조작을 계속할 수 있습니다.",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 12,
                12, 610, 260, h, reinterpret_cast<HMENU>(1), nullptr, nullptr);
            if(auto resource=FindResourceW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(901),RT_RCDATA)){
                auto data=LoadResource(GetModuleHandleW(nullptr),resource);auto bytes=SizeofResource(GetModuleHandleW(nullptr),resource);auto value=LockResource(data);
                if(value&&bytes){SendMessageW(body,EM_SETLIMITTEXT,0x7ffffffe,0);int n=GetWindowTextLengthW(body);std::wstring contents(n+1,0);GetWindowTextW(body,contents.data(),n+1);contents.resize(n);contents+=L"\r\n\r\nEmbedded component notices / licenses:\r\n";contents+=wide(std::string(static_cast<const char*>(value),bytes));setUiText(body,contents.c_str());}
            }
            SendMessageW(body, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
            HWND update=CreateWindowW(L"BUTTON",L"업데이트 확인 / Check updates",WS_CHILD|WS_VISIBLE|WS_TABSTOP,12,285,260,32,h,reinterpret_cast<HMENU>(3001),nullptr,nullptr);
            SendMessageW(update,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);
            HWND close =
                CreateWindowW(L"BUTTON", L"닫기", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 522, 285, 100,
                              32, h, reinterpret_cast<HMENU>(IDCANCEL), nullptr, nullptr);
            setUiText(close,L"닫기");
            SendMessageW(close, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
            return 0;
        }
        if (message == WM_SIZE) {
            int width = LOWORD(b), height = HIWORD(b);
            auto px=[&](int n){return MulDiv(n,toolDpi(h),96);};
            MoveWindow(GetDlgItem(h, 1), px(12), px(12), std::max(px(40), width - px(24)),
                       std::max(px(40), height - px(68)), TRUE);
            MoveWindow(GetDlgItem(h,3001),px(12),std::max(px(52),height-px(44)),std::min(px(260),std::max(px(80),width-px(145))),px(32),TRUE);
            MoveWindow(GetDlgItem(h, IDCANCEL), std::max(px(12), width - px(112)),
                       std::max(px(52), height - px(44)), px(100), px(32), TRUE);
            return 0;
        }
        if(message==WM_COMMAND&&LOWORD(a)==3001){updates::manual(self->hwnd_);return 0;}
        if (message == WM_CLOSE || (message == WM_COMMAND && LOWORD(a) == IDCANCEL)) {
            DestroyWindow(h);
            return 0;
        }
        if (message == WM_DESTROY && self) {
            self->aboutWindow_ = nullptr;
            return 0;
        }
        return DefWindowProcW(h, message, a, b);
    };
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        throw std::runtime_error("Cannot register player information window.");
    RECT owner{};
    GetWindowRect(hwnd_, &owner);
    aboutWindow_ =
        CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_CONTROLPARENT, wc.lpszClassName,
                        L"플레이어 정보 · 지원 범위", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                        owner.left + 24, owner.top + 48, 660, 370, hwnd_, nullptr, instance, this);
    if (!aboutWindow_)
        throw std::runtime_error("Cannot open player information.");
    fitToolWindow(aboutWindow_,634,330);rememberUiTree(aboutWindow_);
    ShowWindow(aboutWindow_, screenshot_.empty() ? SW_SHOWNORMAL : SW_SHOWNOACTIVATE);
    if (screenshot_.empty())
        SetFocus(GetDlgItem(aboutWindow_, IDCANCEL));
}
struct ChangingScope {
    bool &value;
    explicit ChangingScope(bool &flag) : value(flag) {
        value = true;
    }
    ~ChangingScope() {
        value = false;
    }
};
// Only a separate, unpublished decoder is touched by this worker. The active
// player and all HWND operations remain on the UI thread.
static std::unique_ptr<IMusicBackend> prepareMusic(HWND window, const std::filesystem::path &path, const std::filesystem::path &bank={},int seekMs=-1) {
    auto task =
        std::async(std::launch::async, [path,bank,seekMs] { auto core=bank.empty()?makeBackend(readMusicFile(path),path):makeMidiBackend(readMusicFile(path),path,bank);if(seekMs>=0)core->seek(seekMs);return core; });
    bool quit = false;
    int exitCode = 0;
    while (task.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) {
        MSG msg{};
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                quit = true;
                exitCode = int(msg.wParam);
                continue;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 15, QS_ALLINPUT);
    }
    try {
        auto result = task.get();
        if (quit)
            PostQuitMessage(exitCode);
        return IsWindow(window) ? std::move(result) : nullptr;
    } catch (...) {
        if (quit)
            PostQuitMessage(exitCode);
        if (!IsWindow(window))
            return nullptr;
        throw;
    }
}
bool Window::open(const std::filesystem::path &p) {
    if (changing_)
        return false;
    try {
        ChangingScope guard(changing_);
        const auto format = identify(readMusicFile(p),p);
        auto playlist = FolderPlaylist::scan(p, format);
        rememberChannels();
        message_ = L"음악을 불러오는 중…";
        drag_ = -1;
        InvalidateRect(hwnd_, nullptr, FALSE);
        auto prepared = prepareMusic(hwnd_, p);
        if (!prepared)
            return false;
        player_.openPrepared(std::move(prepared), format);
        resetSpectrum();
        otherWaveforms_.clear();waveformTrackers_.clear();corrscopeScales_.clear();if(corrscopeWorker_)corrscopeWorker_->reset();waveformTransitions_.clear();waveformPaintTime_={};waveformTail_.clear();
        restoreChannels();
        file_ = p;
        virtualMidiLoaded_.clear();virtualMidiPending_.clear();virtualMidiFailed_.clear();virtualMidiError_.clear();
        loadChannelWaveformZooms();
        setUiText(hwnd_,
                       (L"Nintendo Music Studio · 1.6.6b — " + file_.filename().wstring()).c_str());
        playlist_ = std::move(playlist);
        // Opening any supported music file, including a dropped stream, starts playback.
        player_.play();

        drag_ = -1;
        message_.clear();

        InvalidateRect(hwnd_, nullptr, FALSE);
        return true;
    } catch (const std::exception &e) {
        report(e);
        return false;
    }
}
void Window::selectFolder(size_t index, bool play) {
    if (changing_ || index >= playlist_.files.size())
        return;
    ChangingScope guard(changing_);
    const auto path = playlist_.files[index];
    rememberChannels();
    message_ = L"다음 음악을 불러오는 중…";
    drag_ = -1;
    InvalidateRect(hwnd_, nullptr, FALSE);
    auto prepared = prepareMusic(hwnd_, path);
    if (!prepared)
        return;
    player_.openPrepared(std::move(prepared), identify(readMusicFile(path),path));
    resetSpectrum();
    otherWaveforms_.clear();waveformTrackers_.clear();corrscopeScales_.clear();if(corrscopeWorker_)corrscopeWorker_->reset();waveformTransitions_.clear();waveformPaintTime_={};waveformTail_.clear();
    restoreChannels();
    playlist_.current = index;
    file_ = path;
    loadChannelWaveformZooms();
    setUiText(hwnd_, (L"Nintendo Music Studio · 1.6.6b — " + file_.filename().wstring()).c_str());

    drag_ = -1;
    message_.clear();
    if (play)
        player_.play();
    InvalidateRect(hwnd_, nullptr, FALSE);
}
void Window::nextTrack(int direction, bool automatic) {
    if (changing_ || !player_.loaded())
        return;
    if (playlist_.active()) {
        if (automatic && playlist_.current + 1 >= playlist_.files.size())
            return;
        auto size = playlist_.files.size();
        size_t next =
            direction > 0 ? (playlist_.current + 1) % size : (playlist_.current + size - 1) % size;
        selectFolder(next, true);
    } else if (!automatic && !player_.tracks().empty()) {
        int size = int(player_.tracks().size());
        player_.select((player_.track() + size + direction) % size);
        resetSpectrum();
        otherWaveforms_.clear();waveformTrackers_.clear();corrscopeScales_.clear();if(corrscopeWorker_)corrscopeWorker_->reset();waveformTransitions_.clear();waveformPaintTime_={};waveformTail_.clear();
        refreshHiddenChannels();
        loadChannelWaveformZooms();
    }
}
void Window::openDialog() {
    wchar_t path[32768] = {};
    OPENFILENAMEW d{};
    d.lStructSize = sizeof d;
    d.hwndOwner = hwnd_;
    d.lpstrFilter =
        L"음악 파일 "
        L"(*.nsf;*.nsfe;*.spc;*.gbs;*.gsf;*.minigsf;*.2sf;*.mini2sf;*.usf;*.miniusf;*."
        L"bcstm;*.bcwav;*.brstm;*.bns;*.adx;*.vgm;*.vgz;*.mp3;*.wav;*.ogg;*.flac;*.mid;*.midi;*.gba;*.nes)\0*.nsf;*.nsfe;*.spc;*.gbs;*.gsf;*.minigsf;*.2sf;*.mini2sf;*."
        L"usf;*.miniusf;*.bcstm;*.bcwav;*.brstm;*.bns;*.adx;*.vgm;*.vgz;*.mp3;*.wav;*.ogg;*.flac;*.mid;*.midi;*.gba;*.nes\0모든 파일\0*.*\0";
    std::wstring localizedFilter;
    if(uiEnglish()){const wchar_t* part=d.lpstrFilter;while(*part){std::wstring label(part);if(label.find(L"음악 파일 ")==0)label=L"Music files "+label.substr(6);if(label==L"모든 파일")label=L"All files";localizedFilter+=label;localizedFilter.push_back(0);part+=wcslen(part)+1;}localizedFilter.push_back(0);d.lpstrFilter=localizedFilter.c_str();}
    d.lpstrFile = path;
    d.nMaxFile = 32768;
    d.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&d))
        open(path);
}
void Window::soundFontMenu() {
    if(changing_)return;
    auto menu=CreatePopupMenu();auto old=midiSoundFont();bool oldDevice=midiDeviceOutput(),oldLocalSearch=midiLocalBankSearch(),committed=false,imported=false;
    AppendMenuW(menu,MF_STRING|(!virtualMidiAvailable_?MF_GRAYED:0)|(followVirtualMidi_&&!oldDevice&&!old.empty()?MF_CHECKED:0),5,translateUi(L"VirtualMIDISynth 사용 중인 SF2 가져오기…").c_str());
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,MF_STRING|(!oldDevice&&old.empty()?MF_CHECKED:0),3,translateUi(L"Windows 기본 음색 · 채널별 파형 / 효과").c_str());
    AppendMenuW(menu,MF_STRING|(!old.empty()&&!followVirtualMidi_?MF_CHECKED:0),2,translateUi(L"SF2 / DLS 파일 선택 · 채널별 파형 / 효과…").c_str());
    AppendMenuW(menu,MF_STRING|(!virtualMidiAvailable_?MF_GRAYED:0)|(followVirtualMidi_?MF_CHECKED:0),6,translateUi(L"VirtualMIDISynth 음색 변경 자동 반영").c_str());
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,MF_STRING|(oldDevice&&old.empty()?MF_CHECKED:0),4,translateUi(L"외부 MIDI 직접 출력 · 파형 없음").c_str());
    AppendMenuW(menu,MF_STRING|(midiLocalBankSearch()?MF_CHECKED:0),7,translateUi(L"같은 폴더 음색 자동 탐색").c_str());
    POINT point;GetCursorPos(&point);auto choice=tooltheme::popup(menu,TPM_RETURNCMD,point.x,point.y,0,hwnd_,nullptr);DestroyMenu(menu);if(!choice)return;
    if(choice==7){midiLocalBankSearch(!oldLocalSearch);if(player_.loaded()&&!player_.tracks().empty()&&player_.tracks()[0].system=="MIDI"&&!open(file_))midiLocalBankSearch(oldLocalSearch);savePreferences();return;}
    if(choice==6){followVirtualMidi_=!followVirtualMidi_;virtualMidiLoaded_.clear();virtualMidiPending_.clear();virtualMidiFailed_.clear();if(preferencesEnabled_)preferences_.values["followVirtualMidi"]=followVirtualMidi_?1:0;return;}
    std::filesystem::path selected;
    if(choice==5){
        try{
            auto fonts=virtualMidiFontsToImport();size_t index=0;
            if(fonts.size()>1){
                auto list=CreatePopupMenu();for(size_t i=0;i<fonts.size();i++)AppendMenuW(list,MF_STRING,100+i,fonts[i].filename().c_str());
                POINT at;GetCursorPos(&at);auto item=tooltheme::popup(list,TPM_RETURNCMD,at.x,at.y,0,hwnd_,nullptr);DestroyMenu(list);if(item<100||item>=100+fonts.size())return;index=item-100;
            }
            selected=fonts[index];choice=2;imported=true;
        }catch(const std::exception&e){report(e);return;}
    }
    if(choice==2&&!imported){wchar_t file[32768]{};OPENFILENAMEW d{};d.lStructSize=sizeof(d);d.hwndOwner=hwnd_;d.lpstrFilter=uiEnglish()?L"Sound banks (*.sf2;*.dls)\0*.sf2;*.dls\0\0":L"사운드폰트 / 음색 파일 (*.sf2;*.dls)\0*.sf2;*.dls\0\0";d.lpstrFile=file;d.nMaxFile=32768;d.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;if(!GetOpenFileNameW(&d))return;selected=file;}
    try{
        if(choice!=4)validateMidiBank(selected);if(choice==2&&!imported)midiLocalBankSearch(false);midiSoundFont(selected);midiSelectOutput(choice);
        if(player_.loaded()&&!player_.tracks().empty()&&player_.tracks()[0].system=="MIDI"&&!open(file_)){midiSoundFont(old);midiDeviceOutput(oldDevice);midiLocalBankSearch(oldLocalSearch);return;}
        committed=true;
        followVirtualMidi_=virtualMidiAvailable_&&(imported||choice==3);
        virtualMidiSeen_=imported;virtualMidiLoaded_.clear();virtualMidiPending_.clear();virtualMidiFailed_.clear();virtualMidiError_.clear();
        if(preferencesEnabled_){
            preferences_.values["followVirtualMidi"]=followVirtualMidi_?1:0;
            preferences_.values["midiDeviceOutput"]=choice==4?1:0;
            preferences_.values["midiOutputRevision"]=15122;
            saveMidiFontSelection(selected);savePreferences();
        }
        message_=imported?L"VirtualMIDISynth SF2 가져옴: "+selected.filename().wstring():choice==4?L"Windows MIDI 장치 출력 · 내부 효과/파형 미적용":selected.empty()?L"Windows 기본 음색 · 채널별 파형":L"MIDI 음색: "+selected.filename().wstring();InvalidateRect(hwnd_,nullptr,FALSE);
    }catch(const std::exception&e){if(!committed){midiSoundFont(old);midiDeviceOutput(oldDevice);midiLocalBankSearch(oldLocalSearch);}report(e);}
}
void Window::saveMidiFontSelection(const std::filesystem::path&selected){
    if(!preferencesEnabled_)return;
    auto path=desktop::Settings::path().parent_path()/L"midi-soundfont.txt";std::error_code ec;std::filesystem::create_directories(path.parent_path(),ec);
    auto temp=path;temp+=L".tmp";std::ofstream out(temp,std::ios::binary|std::ios::trunc);out<<selected.u8string();out.flush();bool ok=bool(out);out.close();
    if(!ok||!MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw std::runtime_error("Cannot save MIDI soundfont selection.");
}
void Window::checkVirtualMidi(){
    if(changing_||player_.usesLocalMidiBank()||!virtualMidiAvailable_||!followVirtualMidi_||midiDeviceOutput()||!player_.loaded()||player_.tracks().empty()||player_.tracks()[0].system!="MIDI")return;
    if(desktop::automatedSession()&&!GetEnvironmentVariableW(L"NGMV_TEST_VMS_CONFIG",nullptr,0))return;
    auto now=GetTickCount64();if(now<virtualMidiNextCheck_)return;virtualMidiNextCheck_=now+500;
    try{
        auto fonts=virtualMidiFontsToImport();auto selected=midiSoundFont();std::filesystem::path next;
        if(fonts.size()==1)next=fonts[0];else {for(auto&p:fonts){std::error_code ec;if(!selected.empty()&&std::filesystem::equivalent(p,selected,ec)&&!ec){next=p;break;}}if(next.empty())throw std::runtime_error("Multiple active VirtualMIDISynth fonts: choose one with F8.");}
        auto key=next.wstring()+L"|"+std::to_wstring(std::filesystem::file_size(next))+L"|"+std::to_wstring(std::filesystem::last_write_time(next).time_since_epoch().count());
        if(virtualMidiLoaded_.empty()){
            std::error_code ec;bool same=!selected.empty()&&std::filesystem::equivalent(selected,next,ec)&&!ec;
            if(same||(selected.empty()&&player_.tracks()[0].game==next.filename().u8string())){virtualMidiLoaded_=key;virtualMidiSeen_=true;virtualMidiError_.clear();return;}
        }
        virtualMidiSeen_=true;
        if(key==virtualMidiLoaded_){virtualMidiPending_.clear();virtualMidiFailed_.clear();virtualMidiError_.clear();return;}
        if(key==virtualMidiFailed_)return;
        if(key!=virtualMidiPending_){virtualMidiPending_=key;return;}
        // Confirm a stable selection on two polls before touching the player.
        int at=int(player_.seconds()*1000);auto length=player_.tracks()[0].lengthMs;if(length>0&&at>=length)return;
        bool wasPlaying=player_.playing();player_.pause();
        try{
            ChangingScope guard(changing_);rememberChannels();message_=L"VirtualMIDISynth 음색을 반영하는 중…";InvalidateRect(hwnd_,nullptr,FALSE);
            auto prepared=prepareMusic(hwnd_,file_,next,at);if(!prepared){if(IsWindow(hwnd_)&&wasPlaying)player_.play();return;}
            player_.openPrepared(std::move(prepared),Format::Midi,uint64_t(at)*InternalRate/1000,player_.states());restoreChannels();midiSoundFont(next);
            virtualMidiLoaded_=key;virtualMidiPending_.clear();virtualMidiFailed_.clear();virtualMidiError_.clear();++virtualMidiReloads_;
            if(wasPlaying)player_.play();
            message_=L"VirtualMIDISynth 음색 적용: "+next.filename().wstring();
            try{saveMidiFontSelection(next);}catch(const std::exception&e){message_+=L" · 저장 실패: "+wide(e.what());}
            InvalidateRect(hwnd_,nullptr,FALSE);
        }catch(const std::exception&e){virtualMidiFailed_=key;if(wasPlaying)player_.play();throw;}
    }catch(const std::exception&e){
        virtualMidiPending_.clear();
        if(!virtualMidiSeen_)return;
        auto text=wide(e.what());if(virtualMidiError_!=text){virtualMidiError_=text;message_=L"기존 음색 유지 · "+text;InvalidateRect(hwnd_,nullptr,FALSE);}
    }
}
void Window::rateMenu() {
    auto menu = CreatePopupMenu();
    const int rates[] = {16000, 22050, 32000, 44100, 48000, 96000};
    for (int i = 0; i < 6; i++)
        AppendMenuW(menu, MF_STRING | (rates[i] == player_.rate() ? MF_CHECKED : 0), i + 1,
                    (std::to_wstring(rates[i]) + L" Hz").c_str());
    POINT p;
    GetCursorPos(&p);
    auto n = tooltheme::popup(menu, TPM_RETURNCMD, p.x, p.y, 0, hwnd_, nullptr);
    DestroyMenu(menu);
    if (n >= 1 && n <= 6)
        player_.rate(rates[n - 1]);
}
void Window::updatePlayback(){
    // Both display messages and the idle WM_TIMER fallback service transport.
    // UI-thread work only; never a paint/audio callback or concurrent restart.
    if(changing_)return;
    checkVirtualMidi();
    player_.serviceDevice();
    if(!player_.playing()){eofVisualTime_={};eofVisualFraction_=0;return;}
    // Repeated playback is a continuous producer-side loop. Do not pause and
    // recreate the output stream on the UI timer at each song boundary.
    if(player_.repeat()){eofVisualTime_={};eofVisualFraction_=0;return;}
    const bool scheduledEnd=player_.playbackBoundaryReached();
    const bool advance=autoplay_ && playlist_.active() && playlist_.current+1<playlist_.files.size();
    if(!player_.ended() && !(scheduledEnd && advance)){eofVisualTime_={};eofVisualFraction_=0;return;}
    if(advance){eofVisualTime_={};eofVisualFraction_=0;nextTrack(1,true);return;}
    // EOF ends the audio, not the active transport state. Keep the playback
    // toggle in its playing state until the user pauses/stops or changes track.
    if(player_.ended()){
        const auto now=std::chrono::steady_clock::now();
        if(eofVisualTime_.time_since_epoch().count()){
            const double elapsed=std::clamp(std::chrono::duration<double>(now-eofVisualTime_).count(),0.,.1);
            const double exact=elapsed*InternalRate+eofVisualFraction_;
            const auto frames=uint64_t(std::floor(exact));
            eofVisualFraction_=exact-double(frames);
            player_.advanceSilentVisual(frames);
        }
        eofVisualTime_=now;
        message_=L"Track ended";
    }else{eofVisualTime_={};eofVisualFraction_=0;}
}
void Window::toggleFullscreen() {
    fullscreen_ = !fullscreen_;
    if (fullscreen_) {
        GetWindowRect(hwnd_, &oldRect_);
        SetWindowLongPtrW(hwnd_, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        MONITORINFO m{sizeof m};
        GetMonitorInfoW(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST), &m);
        const bool isolated=!screenshot_.empty() && desktop::automatedSession();
        SetWindowPos(hwnd_, isolated ? nullptr : HWND_TOP, isolated ? -20000 : m.rcMonitor.left,
                     isolated ? -20000 : m.rcMonitor.top,
                     m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top,
                     SWP_FRAMECHANGED | (isolated ? SWP_NOACTIVATE|SWP_NOZORDER : 0));
    } else {
        SetWindowLongPtrW(hwnd_, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        SetWindowPos(hwnd_, nullptr, oldRect_.left, oldRect_.top, oldRect_.right - oldRect_.left,
                     oldRect_.bottom - oldRect_.top, SWP_FRAMECHANGED | SWP_NOZORDER |
                     ((!screenshot_.empty() && desktop::automatedSession()) ? SWP_NOACTIVATE : 0));
    }
}
std::vector<size_t> Window::visibleChannels() const {
    std::vector<size_t> indices;
    const auto &channels = player_.channels();
    for (size_t i = 0; i < channels.size(); ++i)
        if (player_.showAllChannels() || (player_.channelVisible(i) && (i>=hiddenChannels_.size() || !hiddenChannels_[i])))
            indices.push_back(i);
    return indices;
}
void Window::paint(HDC dc, int width, int height) {
    segments_.clear();
    overlayText_.clear();recordingLabelOverflow_=0;
    segments_.reserve(8 * 1576 * 2);
    fill(dc, {0, 0, width, height}, recording_?COLORREF(recordingStyle_.background>=0?recordingStyle_.background:RGB(0,0,0)):RGB(6, 9, 14));
    scale_ = std::min(width / 1920., height / 1080.);
    offsetX_ = int((width - 1920 * scale_) / 2);
    offsetY_ = int((height - 1080 * scale_) / 2);
    int saved = SaveDC(dc);
    SetGraphicsMode(dc, GM_ADVANCED);
    XFORM xf{FLOAT(scale_), 0, 0, FLOAT(scale_), FLOAT(offsetX_), FLOAT(offsetY_)};
    SetWorldTransform(dc, &xf);
    fill(dc, {0, 0, 1920, 1080}, recording_?COLORREF(recordingStyle_.background>=0?recordingStyle_.background:RGB(0,0,0)):RGB(12, 16, 24));
    if (changing_) {
        if(!recording_)text(dc, L"불러오는 중…", 42, 22, 1810, 62, 46,
             RGB(235, 240, 249));
        RestoreDC(dc, saved);
        return;
    }
    const auto &tracks = player_.tracks();
    TrackInfo info;
    if (player_.loaded() && size_t(player_.track()) < tracks.size())
        info = tracks[player_.track()];
    std::wstring title =
        player_.loaded() ? (info.title.empty() ? L"Track " + std::to_wstring(player_.track() + 1)
                                               : wide(info.title))
                         : (recording_ ? L"Open a music file" : L"음악 파일을 열어 주세요");
    if(!recording_)text(dc, title, 42, 22, 860, 62, 46, RGB(235, 240, 249), true,!player_.loaded());
    if (!recording_){
        button(dc,spectrumMode_?L"스펙트럼 (F6)":L"파형 (F6)",1080,22,190,spectrumMode_);
        button(dc,spectrumStyle_==0?L"막대형 ▾ (F7)":spectrumStyle_==1?L"선형 ▾ (F7)":L"가로흐름 ▾ (F7)",1285,22,195,spectrumMode_);
        button(dc, L"플레이어 정보 (F1)", 1495, 22, 375);
    }
    std::wstring game =
        info.game.empty()
            ? (file_.empty()
                   ? L"NSF · NSFE · SPC · GBS · GSF · 2SF · USF · BCSTM · BCWAV · BRSTM · BNS · ADX · VGM · VGZ"
                   : file_.stem().wstring())
            : wide(info.game);
    if(!recording_)text(dc,
         game + L"  /  " + wide(info.system) +
             (info.author.empty() ? L"" : L"  /  " + wide(info.author)),
         44, 89, 1600, 32, 22, RGB(150, 166, 189),false,false);
    if(!recording_)text(dc,
         time(player_.seconds()) + L" / " +
             (info.lengthMs > 0 ? time(info.lengthMs / 1000.) : L"--:--"),
         recording_ ? 44 : 1625, recording_ ? 125 : 91, recording_ ? 1800 : 260,
         recording_ ? 72 : 30, recording_ ? 60 : 24, RGB(232, 206, 122), recording_);
    if (!recording_) {
        button(dc, L"파일 열기", 42, 141, 155);
        button(dc, L"Tracks", 212, 141, 155);
        button(dc, L"이전", 382, 141, 115);
        // Repeat controls looping; EOF without Repeat silences audio while
        // keeping the transport active until the user pauses or stops it.
        button(dc, player_.playing() ? L"일시정지" : L"재생", 512, 141, 150,
               player_.playing(), player_.loaded());
        button(dc, L"정지", 677, 141, 115);
        button(dc, L"다음", 807, 141, 115);
        button(dc, L"반복", 937, 141, 115, player_.repeat());
        button(dc, L"녹화뷰", 1067, 141, 115);
        button(dc, autoplay_ ? L"자동재생 켜짐" : L"자동재생 꺼짐", 1197, 141, 160, autoplay_);
        button(dc, (std::to_wstring(player_.rate()) + L" Hz").c_str(), 1372, 141, 147);
    }
    if (!recording_) {
        text(dc, recording_ ? L"Volume" : L"전체 음량", 1550, 131, 140, 28, 18, RGB(154, 168, 190));
        volumeButton(dc, L"−", 1550, 163);
        line(dc, 1594, 178, 1798, 178, RGB(48, 59, 77), 5);
        line(dc, 1594, 178, 1594 + int(204 * player_.master()/player_.masterLimit()), 178, RGB(80, 203, 180), 5);
        volumeButton(dc, L"+", 1810, 163);
        text(dc, std::to_wstring(int(std::round(player_.master() * 100))) + L"%", 1850, 159, 65, 35,
             18, RGB(196, 208, 225));
    }
    if (!recording_) {
        wchar_t speed[64];
        swprintf_s(speed, L"피치 %.2f×", player_.pitch());
        text(dc, speed, 42, 205, 165, 50, 22, RGB(196, 208, 225));
        button(dc, L"−", 212, 205, 70);
        button(dc, L"+", 292, 205, 70);
        button(dc, L"1.00", 372, 205, 80);
        swprintf_s(speed, L"속도 %.2f×", player_.speed());
        text(dc, speed, 472, 205, 165, 50, 22, RGB(196, 208, 225));
        button(dc, L"−", 642, 205, 70);
        button(dc, L"+", 722, 205, 70);
        button(dc, L"1.00", 802, 205, 80);
        button(dc, player_.usesLocalMidiBank()?L"MIDI · Local ▾ (F8)":midiDeviceOutput()&&midiSoundFont().empty()?L"MIDI · Device ▾ (F8)":followVirtualMidi_&&virtualMidiSeen_?L"MIDI · VMS ▾ (F8)":midiSoundFont().empty()?L"MIDI · Windows ▾ (F8)":L"MIDI · SF2/DLS ▾ (F8)", 1435, 1028, 230,false,true);
        button(dc, player_.reverb() ? L"반향 켜짐" : L"반향 꺼짐", 1240, 1028, 180,
               player_.reverb());
        button(dc, speedStep_ == 1 ? L"단위 0.01" : L"단위 0.10", 917, 205, 200);
        text(dc, L"반향 강도", 1140, 205, 130, 50, 20, RGB(154, 168, 190));
        volumeButton(dc, L"−", 1276, 215);
        line(dc, 1320, 230, 1450, 230, RGB(48, 59, 77), 5);
        line(dc, 1320, 230, 1320 + int(130 * player_.reverbAmount()), 230, RGB(80, 203, 180), 5);
        volumeButton(dc, L"+", 1462, 215);
        text(dc, std::to_wstring(int(std::round(player_.reverbAmount() * 100))) + L"%", 1505, 205,
             75, 50, 20, RGB(196, 208, 225));
        text(dc, L"잔향 시간", 1590, 205, 105, 50, 20, RGB(154, 168, 190));
        volumeButton(dc, L"−", 1700, 215);
        wchar_t decay[32];
        swprintf_s(decay, L"%.1f s", player_.reverbDecay());
        text(dc, decay, 1745, 205, 75, 50, 20, RGB(196, 208, 225));
        volumeButton(dc, L"+", 1830, 215);
    }
    const auto spectrumStates=player_.states();
    if(!spectrumMode_){
    const auto &channels = player_.channels();
    auto visible = visibleChannels();uint64_t waveMask=0;for(auto c:visible)if(c<64)waveMask|=uint64_t(1)<<c;
    auto waveNow=std::chrono::steady_clock::now();
    double waveElapsed=waveformPaintTime_.time_since_epoch().count()?std::chrono::duration<double>(waveNow-waveformPaintTime_).count():1./60;
    waveformPaintTime_=waveNow;
    size_t renderWindowSamples = size_t(windowSamples_);
    for (auto channel : visible)
        renderWindowSamples = std::max(renderWindowSamples, size_t(waveformSamplesForChannel(channel)));
    const size_t historyFrames=renderWindowSamples+2048;
    const auto&tailValues=waveformTail_.values();
    const bool tailSizeChanged=tailValues.empty()||tailValues.front().size()!=historyFrames;
    if(player_.loaded()&&(tailSizeChanged||player_.playing()))waveformTail_.replace(player_.waveforms(historyFrames,waveMask));
    else waveformTail_.drain(waveElapsed,InternalRate);
    const auto&waves=waveformTail_.values();
    CorrscopeWorker::Frame corrFrame;
    uint64_t pitchMask=0;
    if(recording_)for(auto c:visible)if(c<64&&recordingStyle_.colorByPitch(recordingChannelKey(c)))pitchMask|=uint64_t(1)<<c;
    if(corrscopeWaveform_||pitchMask){
        if(!corrscopeWorker_)corrscopeWorker_=std::make_unique<CorrscopeWorker>();
        std::vector<size_t> widths(waves.size());for(size_t c=0;c<widths.size();++c)widths[c]=size_t(waveformSamplesForChannel(c));
        corrFrame=corrscopeWorker_->frame();
        corrscopeWorker_->submit(waves,widths,corrscopeWaveform_?waveMask:pitchMask,std::chrono::duration<double>(waveNow.time_since_epoch()).count(),corrscopeWaveform_);
    }
    otherWaveforms_.resize(waves.size());waveformTrackers_.resize(waves.size());corrscopeScales_.resize(waves.size());
    waveformTransitions_.resize(waves.size());
    auto states = player_.states();
    const COLORREF colors[] = {RGB(247, 205, 87),  RGB(126, 222, 190), RGB(137, 180, 249),
                               RGB(222, 146, 232), RGB(250, 155, 106), RGB(181, 211, 119),
                               RGB(126, 213, 228), RGB(247, 163, 181)};
    if(!recording_ && visible.empty() && player_.loaded())
        text(dc,hiddenChannelCount()?(recording_?L"Channels hidden - restore in recording remote":L"채널이 숨겨져 있습니다. F12 리모컨의 숨긴 채널에서 복원하세요."):(recording_?L"No channels used in this song":L"이 곡에서 사용하는 채널이 없습니다."),54,300,1750,45,24,RGB(118,136,158));

    auto labelText=[&](const std::wstring&s,int x,int y,int w,int h,int size,COLORREF color,bool bold=false){
        if(!recording_)text(dc,s,x,y,w,h,size,color,bold,false);
    };
    size_t count = visible.size();
    for (size_t i = 0; i < count; i++) {
        size_t c = visible[i];
        if (c >= waves.size() || c >= states.size() || c >= channels.size())
            continue;
        auto cell = recording_ ? recordingStyle_.cell(i,count) : channelCell(i, count, false);
        int y = cell.y, lane = cell.height;
        const int gap=recording_?std::min(recordingStyle_.gapY,std::max(0,lane-4)):8;
        if(!recording_||recordingStyle_.laneStyle!=2)
            fill(dc, {cell.x, y, cell.x + cell.width, y + lane - gap},
                 recording_&&recordingStyle_.laneStyle==1?COLORREF(recordingStyle_.laneBackground>=0?recordingStyle_.laneBackground:RGB(18,24,35)):(i % 2 ? RGB(16,22,32):RGB(18,24,35)));
        if(recording_&&recordingStyle_.laneBorders){
            // Outline only: no fill, grid, padding or waveform geometry changes.
            int left=cell.x,right=cell.x+cell.width;
            if(recordingStyle_.edgeToEdge){
                if(cell.x==recordingStyle_.cell(0,count).x)left=0;
                if(cell.x==recordingStyle_.cell(count-1,count).x)right=1920;
            }
            const COLORREF bg=recordingStyle_.laneStyle==2?COLORREF(recordingStyle_.background<0?0:recordingStyle_.background):
                recordingStyle_.laneStyle==1?COLORREF(recordingStyle_.laneBackground<0?RGB(18,24,35):recordingStyle_.laneBackground):(i%2?RGB(16,22,32):RGB(18,24,35));
            const bool light=(GetRValue(bg)*299+GetGValue(bg)*587+GetBValue(bg)*114)>128000;
            auto tint=[&](int v){return light?std::max(0,v-24):std::min(255,v+24);};
            const int saved=SaveDC(dc);
            SelectObject(dc,GetStockObject(DC_PEN));SelectObject(dc,GetStockObject(NULL_BRUSH));
            SetDCPenColor(dc,RGB(tint(GetRValue(bg)),tint(GetGValue(bg)),tint(GetBValue(bg))));
            Rectangle(dc,left,y,right,y+lane-gap);
            RestoreDC(dc,saved);
        }
        static const RecordingStyle::Channel emptyRecordingChannel;
        const auto& styleChannel=recording_?recordingStyle_.channel(recordingChannelKey(c)):emptyRecordingChannel;
        COLORREF color = states[c].mute ? RGB(96, 103, 119) : recording_?COLORREF(styleChannel.wave>=0?styleChannel.wave:RGB(255,255,255)):colors[c % 8];
        if(recording_&&recordingStyle_.showNames){
            const auto label=styleChannel.name.empty()?channelLabel(channels[c].name,true):styleChannel.name;
            const int labelLeft=recordingStyle_.edgeToEdge&&cell.x==recordingStyle_.cell(0,count).x?0:cell.x;
            const int w=std::max(1,cell.width+cell.x-labelLeft-8),h=std::max(1,std::min(std::max(30,recordingStyle_.fontSize+8),lane-4));
            int size=recordingStyle_.fontSize?recordingStyle_.fontSize:cell.compact?13:std::min(cell.split?20:24,lane/4);const bool bold=recordingStyle_.bold;
            SIZE extent{};
            for(;size>1;--size){auto font=SelectObject(dc,drawing.font(size,bold,recordingStyle_.face));GetTextExtentPoint32W(dc,label.c_str(),int(label.size()),&extent);SelectObject(dc,font);if(extent.cx<=w&&extent.cy<=h)break;}
            if(extent.cx>w||extent.cy>h)++recordingLabelOverflow_;
            int position=recordingStyle_.labelPosition;
            int lx=cell.labelX();if(position%3==1)lx=cell.x+(cell.width-int(extent.cx))/2;else if(position%3==2)lx=cell.x+cell.width-int(extent.cx)-22;
            int ly=position<3?y+2:y+lane-gap-h;
            lx=std::clamp(lx+recordingStyle_.labelX,cell.x,std::max(cell.x,cell.x+cell.width-w));
            // For centered/right text use a tight box; never ellipsize it because
            // the fitted font already measured the complete user label.
            int box=std::max(1,std::min(cell.width,int(extent.cx)+4));
            lx=std::clamp((position%3==0?labelLeft+4:position%3==1?cell.x+(cell.width-box)/2:cell.x+cell.width-box-22)+recordingStyle_.labelX,labelLeft,std::max(labelLeft,cell.x+cell.width-box));
            ly=std::clamp(ly+recordingStyle_.labelY,y,std::max(y,y+lane-gap-h));
            overlayText_.push_back({label,lx,ly,box,h,size,styleChannel.label>=0?COLORREF(styleChannel.label):color,bold});
        }
        if(!recording_){
        button(dc,L"내보내기",910,22,155,false,player_.loaded());
        std::wstring label = channelLabel(channels[c].name, recording_);
        if (cell.compact && channels[c].name == "EFFECTS / OTHER")
            label = L"FX / OTHER";
        if (cell.compact && !recording_)
            label += L" " + std::to_wstring(int(std::round(states[c].volume * 100))) + L"%";
        if (cell.compact && states[c].mute)
            label += L" MUTED";
        labelText(label, cell.labelX(),
             y + (recording_ ? 2 : cell.compact ? 2
                  : lane < 100 ? 5
                               : 15),
             recording_ ? cell.width-44 : cell.split ? 140 : 205,
             cell.compact ? 18
             : recording_ ? (lane < 100 ? 26 : 30)
             : lane < 100 ? 30
                          : 36,
             cell.compact ? 13 : std::min(cell.split ? 20 : 24, lane / 4), color, true);
        if (!cell.compact) {
            std::wstring status;
            if (recording_) {
                if (states[c].mute)
                    status = L"MUTED";
            } else
                status = (states[c].mute ? L"음소거 · " : L"") +
                         std::to_wstring(int(std::round(states[c].volume * 100))) + L"%";
            if (!status.empty())
                labelText(status, cell.labelX(), y + (recording_ ? (lane < 100 ? 30 : 36) : lane < 100 ? 35 : 48), cell.split ? 140 : 178,
                     lane < 100 ? 14 : 22, lane < 100 ? 12 : 15, RGB(118, 136, 158));
        }
        if (!recording_) {
            volumeButton(dc, L"−", cell.labelX(), cell.volumeY(), cell.buttonSize());
            int sliderY = cell.volumeY() + cell.buttonSize() / 2;
            line(dc, cell.sliderLeft(), sliderY, cell.sliderRight(), sliderY, RGB(47, 59, 78), 3);
            line(dc, cell.sliderLeft(), sliderY,
                 cell.sliderLeft() +
                     int((cell.sliderRight() - cell.sliderLeft()) * states[c].volume / player_.channelLimit()),
                 sliderY, color, 3);
            volumeButton(dc, L"+", cell.plusX(), cell.volumeY(), cell.buttonSize());
        }
        } // Normal-view labels and controls. Recording is visualization only.
        int x0 = recording_?cell.x:cell.waveLeft(false), x1 = recording_?cell.x+cell.width:cell.waveRight(false), center = y + (lane - 8) / 2;
        if(recording_&&recordingStyle_.edgeToEdge){
            // Only the outside columns extend to the canvas; interior column gaps remain.
            if(cell.x==recordingStyle_.cell(0,count).x)x0=0;
            if(cell.x==recordingStyle_.cell(count-1,count).x)x1=1920;
        }
        float amp = (recording_?std::max(2,lane-22):lane-22) * .44f;
        if(!recording_){
        line(dc, x0, center, x1, center, RGB(44, 56, 73));
        for (int x = x0; x < x1; x += int((x1 - x0) / 8))
            line(dc, x, y + 12, x, y + lane - 18, RGB(29, 39, 54));
        }
        EnvelopeScale scale;
        const size_t channelWindowSamples = size_t(waveformSamplesForChannel(c));
        auto offset = otherWaveform_||legacyWaveformMotion_||corrscopeWaveform_ ? -1. : waveformTrackers_[c].locate(waves[c], channelWindowSamples);
        auto env = otherWaveform_ ? otherWaveforms_[c].render(waves[c],size_t(x1-x0),channelWindowSamples,waveElapsed) : legacyWaveformMotion_ ? legacyEnvelope(waves[c], size_t(x1-x0), channelWindowSamples) : envelope(waves[c], size_t(x1 - x0), channelWindowSamples, &scale, offset);
        if(corrscopeWaveform_){
            std::vector<float> samples;if(c<corrFrame.waves.size()){samples.reserve(corrFrame.waves[c].size());for(auto point:corrFrame.waves[c])samples.push_back(point.center);}
            env=envelope(samples,size_t(x1-x0),samples.size());
        }
        // A sliding-window mean makes a steady bass note bob. Use the same
        // DC-relative midpoint for triggering and vertical centering.
        float mean = scale.center;
        float amplitude=scale.amplitude;
        if(legacyWaveformMotion_){mean=0;amplitude=0;for(float v:waves[c]){mean+=v;amplitude=std::max(amplitude,std::abs(v));}mean/=float(std::max(size_t(1),waves[c].size()));}
        // Only a slow uniform multiplier changes; original DC and sample shape stay intact.
        float corrPeak=amplitude+std::abs(scale.center);
        if(corrscopeWaveform_){mean=0;for(const auto &point:env)corrPeak=std::max(corrPeak,std::max(std::abs(point.minimum),std::abs(point.maximum)));}
        float gain = corrscopeWaveform_?corrscopeScales_[c].update(amplitude,corrPeak,waveElapsed):amplitude > .0001f ? std::min(64.f, .65f / amplitude) : 1;
        if(otherWaveform_){mean=0;gain=1;}
        for(auto&p:env){p.minimum=(p.minimum-mean)*gain;p.maximum=(p.maximum-mean)*gain;p.center=(p.center-mean)*gain;}
        // Corrscope displays the original result directly; no standard-mode
        // temporal morphing. Both are painted by the monitor refresh pacer.
        if(!otherWaveform_&&!legacyWaveformMotion_&&!corrscopeWaveform_)waveformTransitions_[c].apply(env,waveElapsed,player_.playing()||waveformTail_.active());
        if(recording_&&!states[c].mute&&recordingStyle_.colorByPitch(recordingChannelKey(c))&&c<corrFrame.frequencies.size())
            color=COLORREF(corrscopePitchColor(corrFrame.frequencies[c],uint32_t(color)));
        int previous = center;
        for (size_t x = 0; x < env.size(); x++) {
            auto point = env[x];
            auto py = [&](float v) {
                return center - int(std::clamp(v, -1.f, 1.f) * amp);
            };
            int low = py(point.minimum), high = py(point.maximum), mid = py(point.center);
            if (low != high)
                segments_.push_back({{x0 + LONG(x), low}, {x0 + LONG(x), high}, color});
            if (x)
                segments_.push_back({{x0 + LONG(x) - 1, previous}, {x0 + LONG(x), mid}, color});
            previous = mid;
        }
    }
    }else{paintSpectrum(dc);}
    const auto& states=spectrumStates;
    if (info.lengthMs > 0 && !recording_) {
        int x = 42 + int(std::clamp(player_.seconds() * 1000 / info.lengthMs, 0., 1.) * 1840);
        line(dc, 42, 1016, 1882, 1016, RGB(42, 52, 69), 5);
        line(dc, 42, 1016, x, 1016, RGB(74, 196, 173), 5);
    }
    if (!recording_) {
        const float common=player_.commonChannelVolume();
        float group = common>=0?common:(states.empty() ? 1.f : states.front().volume);
        bool mixed = std::any_of(states.begin(), states.end(),
                                 [&](const auto &v) { return std::abs(v.volume - states.front().volume) > .001f; });
        if(!mixed&&!states.empty())group=states.front().volume;
        text(dc, L"모든 채널 음량", 42, 1034, 175, 40, 20, RGB(154, 168, 190));
        volumeButton(dc, L"−", 222, 1038);
        line(dc, 264, 1054, 468, 1054, RGB(48, 59, 77), 5);
        line(dc, 264, 1054, 264 + int(204 * group/player_.channelLimit()), 1054, RGB(80, 203, 180), 5);
        volumeButton(dc, L"+", 480, 1038);
        text(dc, mixed ? L"혼합" : std::to_wstring(int(std::lround(group * 100))) + L"%", 530, 1034,
             95, 40, 20, RGB(196, 208, 225));
        button(dc,L"리모컨 (F12)",RemoteButtonX,1028,RemoteButtonWidth,remoteWindow_&&IsWindowVisible(remoteWindow_));
        button(dc,L"EQ 설정",EqualizerButtonX,1028,EqualizerButtonWidth,player_.equalizerEnabled());
        text(dc, L"F1 정보 · F9 녹화뷰 · F11 전체화면", 660, 1034, 358, 40, 17,
             RGB(112, 130, 153));
    }
    if (!recording_ && !player_.error().empty())
        text(dc, (recording_ ? L"Error: " : L"오류: ") + wide(player_.error()), 42, 1048, 1800, 28,
             18, RGB(245, 131, 131));
    RestoreDC(dc, saved);
}
void Window::mouseMove(int x, int y) {
    if (drag_ < 0)
        return;
    int lx = int((x - offsetX_) / scale_);
    if (recording_)
        return;
    if (drag_ == 102)
        setAllChannelVolume(std::clamp(player_.channelLimit() * (lx - 264) / 204.f, 0.f, player_.channelLimit()));
    else if (drag_ == 100)
        player_.master(std::clamp(player_.masterLimit() * (lx - 1594) / 204.f, 0.f, player_.masterLimit()));
    else if (drag_ == 101)
        player_.reverbAmount(std::clamp((lx - 1320) / 130.f, 0.f, 1.f));
    else {
        auto states = player_.states();
        if (size_t(drag_) < states.size()) {
            auto visible = visibleChannels();
            auto found = std::find(visible.begin(), visible.end(), size_t(drag_));
            if (found == visible.end())
                return;
            auto cell = channelCell(size_t(found - visible.begin()), visible.size(), recording_);
            states[drag_].volume = std::clamp(player_.channelLimit() * (lx - cell.sliderLeft()) /
                                                  (cell.sliderRight() - cell.sliderLeft()),
                                              0.f, player_.channelLimit());
            player_.channel(drag_, states[drag_]);
        }
    }
    InvalidateRect(hwnd_, nullptr, FALSE);
}
void Window::click(int x, int y) {
    if (changing_)
        return;
    int lx = int((x - offsetX_) / scale_), ly = int((y - offsetY_) / scale_);
    try {
        if(!recording_ && ly>=22 && ly<72 && lx>=910 && lx<1065){showExport();return;}
        if(!recording_ && ly>=22 && ly<72 && lx>=1080 && lx<1270){toggleSpectrum();return;}
        if(!recording_ && ly>=22 && ly<72 && lx>=1285 && lx<1480){showSpectrumChoices();return;}
        if (!recording_ && ly >= 22 && ly < 72 && lx >= 1495 && lx < 1870) {
            showAbout();
            return;
        }
        if (!recording_ && ly >= 163 && ly < 193 && lx >= 1550 && lx < 1842) {
            if (lx < 1582)
                player_.master((std::lround(player_.master() * 100) - 5) / 100.f);
            else if (lx >= 1810)
                player_.master(std::min(player_.masterLimit(),(std::lround(player_.master() * 100) + 5) / 100.f));
            else if (lx >= 1594 && lx < 1798) {
                drag_ = 100;
                SetCapture(hwnd_);
                mouseMove(x, y);
            }
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }
        if (!recording_ && ly >= 1028 && ly < 1078) {
            auto states = player_.states();
            float value = player_.commonChannelVolume();
            if(value<0)value=states.empty()?1.f:states.front().volume;
            if (lx >= 222 && lx < 254)
                setAllChannelVolume((std::lround(value * 100) - 5) / 100.f);
            else if (lx >= 480 && lx < 512)
                setAllChannelVolume((std::lround(value * 100) + 5) / 100.f);
            else if (lx >= 264 && lx <= 468) {
                drag_ = 102;
                SetCapture(hwnd_);
                mouseMove(x, y);
            } else if(lx>=RemoteButtonX&&lx<RemoteButtonX+RemoteButtonWidth)
                toggleRemote();
            else if (lx>=EqualizerButtonX && lx<EqualizerButtonX+EqualizerButtonWidth)
                showEqualizer();
            else if (lx >= 1435 && lx < 1665)
                soundFontMenu();
            else if (lx >= 1240 && lx < 1420)
                player_.reverb(!player_.reverb());
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }
        if (!recording_ && ly >= 205 && ly < 255) {
            if (lx >= 212 && lx < 282)
                player_.pitch((std::lround(player_.pitch() * 100) - speedStep_) / 100.f);
            else if (lx >= 292 && lx < 362)
                player_.pitch((std::lround(player_.pitch() * 100) + speedStep_) / 100.f);
            else if (lx >= 372 && lx < 452)
                player_.pitch(1);
            else if (lx >= 642 && lx < 712)
                player_.speed((std::lround(player_.speed() * 100) - speedStep_) / 100.f);
            else if (lx >= 722 && lx < 792)
                player_.speed((std::lround(player_.speed() * 100) + speedStep_) / 100.f);
            else if (lx >= 802 && lx < 882)
                player_.speed(1);
            else if (lx >= 917 && lx < 1117)
                speedStep_ = speedStep_ == 1 ? 10 : 1;
            else if (ly >= 215 && ly < 245) {
                if (lx >= 1276 && lx < 1308)
                    player_.reverbAmount((std::lround(player_.reverbAmount() * 100) - 5) / 100.f);
                else if (lx >= 1462 && lx < 1494)
                    player_.reverbAmount((std::lround(player_.reverbAmount() * 100) + 5) / 100.f);
                else if (lx >= 1700 && lx < 1732)
                    player_.reverbDecay((std::lround(player_.reverbDecay() * 10) - 1) / 10.f);
                else if (lx >= 1830 && lx < 1862)
                    player_.reverbDecay((std::lround(player_.reverbDecay() * 10) + 1) / 10.f);
                else if (lx >= 1320 && lx <= 1450) {
                    drag_ = 101;
                    SetCapture(hwnd_);
                    mouseMove(x, y);
                }
            }
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }
        if (!recording_ && ly >= 141 && ly < 191) {
            if (lx >= 42 && lx < 197)
                openDialog();
            else if (lx >= 212 && lx < 367)
                tracksMenu();
            else if (lx >= 382 && lx < 497 && player_.loaded())
                nextTrack(-1);
            else if (lx >= 512 && lx < 662) {
                if (player_.playing())
                    player_.pause();
                else
                    player_.play();
            } else if (lx >= 677 && lx < 792) {
                player_.stop();
                resetSpectrum();
            }
            else if (lx >= 807 && lx < 922 && player_.loaded())
                nextTrack(1);
            else if (lx >= 937 && lx < 1052)
                player_.repeat(!player_.repeat());
            else if (lx >= 1067 && lx < 1182)
                setRecording(true);
            else if (lx >= 1197 && lx < 1357)
                autoplay_ = !autoplay_;
            else if (lx >= 1372 && lx < 1519)
                rateMenu();
            return;
        }
        if (!recording_ && player_.loaded() && ly >= 1004 && ly <= 1029) {
            auto &t = player_.tracks()[player_.track()];
            if (t.lengthMs > 0)
                player_.seek(int(std::clamp((lx - 42) / 1840., 0., 1.) * t.lengthMs));
            return;
        }
        if(spectrumMode_)return;
        auto states = player_.states();
        auto visible = visibleChannels();
        for (size_t slot = 0; slot < visible.size(); ++slot) {
            auto cell = channelCell(slot, visible.size(), recording_);
            if (ly < cell.y || ly >= cell.y + cell.height - 8 || lx < cell.x ||
                lx >= cell.waveLeft() - 12)
                continue;
            size_t i = visible[slot];
            if (i >= states.size())
                return;
            if (!recording_ && ly >= cell.volumeY() && ly < cell.volumeY() + cell.buttonSize()) {
                if (lx >= cell.labelX() && lx < cell.labelX() + cell.buttonSize()) {
                    states[i].volume =
                        std::clamp((std::lround(states[i].volume * 100) - 5) / 100.f, 0.f, player_.channelLimit());
                    player_.channel(i, states[i]);
                } else if (lx >= cell.plusX() && lx < cell.plusX() + cell.buttonSize()) {
                    states[i].volume =
                        std::clamp((std::lround(states[i].volume * 100) + 5) / 100.f, 0.f, player_.channelLimit());
                    player_.channel(i, states[i]);
                } else if (lx >= cell.sliderLeft() && lx < cell.sliderRight()) {
                    drag_ = int(i);
                    SetCapture(hwnd_);
                    mouseMove(x, y);
                }
            } else if (ly - cell.y < (cell.compact ? 20 : cell.height < 100 ? 36 : 51)) {
                states[i].mute = !states[i].mute;
                player_.channel(i, states[i]);
            }
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

    } catch (const std::exception &e) {
        report(e);
    }
}
Window::~Window() {
    exportCancel_=true;
    if(exportThread_.joinable())exportThread_.join();
    framePacer_.stop();
    releaseBuffer();
}
void Window::setAllChannelVolume(float volume) {
    const int percent=int(std::lround(std::clamp(volume,0.f,player_.channelLimit())*100));
    preferences_.values["allChannelVolume"]=percent;
    player_.channelVolumes(percent/100.f);
    allVolumeDirty_=true;
}
void Window::rememberChannels() {
    if (!preferencesEnabled_ || !player_.loaded())
        return;
    const auto states = player_.states();
    const auto &channels = player_.channels();
    const std::string system = player_.tracks().empty() ? "" : player_.tracks()[0].system;
    for (size_t i = 0; i < channels.size() && i < states.size(); ++i) {
        auto key = desktop::Settings::channelKey(system, channels[i].name);
        preferences_.values[key + ".volume"] = int(std::lround(states[i].volume * 100));
        preferences_.values[key + ".mute"] = states[i].mute ? 1 : 0;
    }
}
void Window::restoreChannels() {
    refreshHiddenChannels();
    if (!preferencesEnabled_ || !player_.loaded())
        return;
    const auto &channels = player_.channels();
    const std::string system = player_.tracks().empty() ? "" : player_.tracks()[0].system;
    for (size_t i = 0; i < channels.size(); ++i) {
        auto key = desktop::Settings::channelKey(system, channels[i].name);
        ChannelState state;
        int volume=100,mute=0;
        if(channels[i].name.rfind("ES5506 ",0)==0){
            auto legacy=desktop::Settings::channelKey(system,"ES5506 MIX");
            volume=preferences_.get(legacy+".volume",100,0,200);
            mute=preferences_.get(legacy+".mute",0,0,1);
        }
        if(system=="MIDI"&&channels[i].name.rfind("Channel ",0)==0){
            unsigned number=0;
            if(std::sscanf(channels[i].name.c_str(),"Channel %u",&number)==1&&number>=1&&number<=16){
                char oldName[40];std::snprintf(oldName,sizeof(oldName),"MIDI %02u%s",number,number==10?" DRUMS":"");
                auto direct=desktop::Settings::channelKey(system,std::string(oldName)+" / MIDI OUT");
                auto legacy=desktop::Settings::channelKey(system,oldName);
                volume=preferences_.get(legacy+".volume",preferences_.get(direct+".volume",100,0,int(player_.channelLimit()*100)),0,int(player_.channelLimit()*100));
                mute=preferences_.get(legacy+".mute",preferences_.get(direct+".mute",0,0,1),0,1);
            }
        }
        const int common=preferences_.get("allChannelVolume",-1,0,500);
        state.volume = std::min(player_.channelLimit(),(common>=0?common:preferences_.get(key + ".volume", volume, 0, 500)) / 100.f);
        state.mute = preferences_.get(key + ".mute", mute, 0, 1) != 0;
        player_.channel(i, state);
    }
}
void Window::savePreferences() {
    if (!preferencesEnabled_ || changing_)
        return;
    rememberChannels();
    auto &v = preferences_.values;
    v["eqEnabled"]=player_.equalizerEnabled();
    for(size_t band=0;band<20;band++)v["eqBand"+std::to_string(band)]=player_.equalizerGain(band);
    v["controlsRevision"] = 1415;
    v["midiLocalBankSearch"]=midiLocalBankSearch()?1:0;
    v["master"] = int(std::lround(player_.masterPreference() * 100));
    v["speed"] = int(std::lround(player_.speed() * 100));
    v["pitch"] = int(std::lround(player_.pitch() * 100));
    v["speedStep"] = speedStep_;
    v["rate"] = player_.rate();
    v["reverb"] = player_.reverb();
    v["reverbAmount"] = int(std::lround(player_.reverbAmount() * 100));
    v["reverbDecay"] = int(std::lround(player_.reverbDecay() * 10));
    v["repeat"] = player_.repeat();
    v["autoplay"] = autoplay_;
    v["recording"] = recording_;
    v.erase("infinitePlayback");
    v["windowSamples"] = windowSamples_;
    v["waveformZoomStep"] = waveformZoomStep_;
    v["otherWaveform"] = otherWaveform_;
    v["legacyWaveformMotion"] = legacyWaveformMotion_;
    v["corrscopeWaveform"] = corrscopeWaveform_;
    v["waveformModeRevision"] = 164;
    v["uiLanguage"] = uiEnglish()?1:0;
    v["waveformZoom"] = int(std::clamp(std::lround(std::log2(4096.0 / std::max(64, windowSamples_))), 0l, 6l));
    v["showAllChannels"] = player_.showAllChannels()?1:0;
    v["spectrumView"]=spectrumMode_;
    v["spectrumStyle"]=spectrumStyle_;
    if (!fullscreen_ && !IsIconic(hwnd_) && !IsZoomed(hwnd_)) {
        RECT rect{};
        GetClientRect(hwnd_, &rect);
        v["width"] = rect.right;
        v["height"] = rect.bottom;
    }
    if (!fullscreen_ && !IsIconic(hwnd_))
        v["maximized"] = IsZoomed(hwnd_) != FALSE;
    auto text = preferences_.text();
    if (text != savedPreferences_ && preferences_.save(desktop::Settings::path()))
        savedPreferences_ = std::move(text);
}
void Window::releaseBuffer() {
    if (bufferDC_) {
        SelectObject(bufferDC_, bufferOld_);
        DeleteObject(bufferBitmap_);
        DeleteDC(bufferDC_);
    }
    bufferDC_ = nullptr;
    bufferBitmap_ = nullptr;
    bufferPixels_ = nullptr;
    bufferOld_ = nullptr;
    bufferWidth_ = bufferHeight_ = 0;
}
void Window::renderFrame(HDC dc, int width, int height) {
    if (!bufferDC_ || bufferWidth_ != width || bufferHeight_ != height) {
        releaseBuffer();
        bufferDC_ = CreateCompatibleDC(dc);
        BITMAPINFO bitmap{};
        bitmap.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bitmap.bmiHeader.biWidth = width;
        bitmap.bmiHeader.biHeight = -height;
        bitmap.bmiHeader.biPlanes = 1;
        bitmap.bmiHeader.biBitCount = 32;
        bitmap.bmiHeader.biCompression = BI_RGB;
        void *pixels = nullptr;
        bufferBitmap_ = CreateDIBSection(dc, &bitmap, DIB_RGB_COLORS, &pixels, nullptr, 0);
        bufferPixels_ = static_cast<unsigned long *>(pixels);
        if (!bufferDC_ || !bufferBitmap_) {
            if (bufferBitmap_)
                DeleteObject(bufferBitmap_);
            if (bufferDC_)
                DeleteDC(bufferDC_);
            bufferDC_ = nullptr;
            bufferBitmap_ = nullptr;
            paint(dc, width, height);
            for (const auto &segment : segments_)
                line(dc, int(segment.from.x * scale_) + offsetX_,
                     int(segment.from.y * scale_) + offsetY_, int(segment.to.x * scale_) + offsetX_,
                     int(segment.to.y * scale_) + offsetY_, segment.color,
                     std::max(1, int((recording_?recordingStyle_.lineWidth:2) * scale_)));
            drawOverlayText(dc);
            return;
        }
        bufferOld_ = SelectObject(bufferDC_, bufferBitmap_);
        bufferWidth_ = width;
        bufferHeight_ = height;
    }
    auto paintStart=std::chrono::steady_clock::now();
    paint(bufferDC_, width, height);
    // Complete background/text GDI work before touching the same DIB memory.
    GdiFlush();
    auto wavesStart=std::chrono::steady_clock::now();
    drawWaves();
    auto labelsStart=std::chrono::steady_clock::now();
    drawOverlayText(bufferDC_);
    GdiFlush();auto labelsEnd=std::chrono::steady_clock::now();
    lastPaintMs_=std::chrono::duration<double,std::milli>(wavesStart-paintStart).count();
    lastWavesMs_=std::chrono::duration<double,std::milli>(labelsStart-wavesStart).count();
    lastLabelsMs_=std::chrono::duration<double,std::milli>(labelsEnd-labelsStart).count();
    BitBlt(dc, 0, 0, width, height, bufferDC_, 0, 0, SRCCOPY);
}
void Window::drawOverlayText(HDC dc){
    if(overlayText_.empty())return;
    auto draw=[&](HDC target){
        int saved=SaveDC(target);SetGraphicsMode(target,GM_ADVANCED);
        XFORM xf{FLOAT(scale_),0,0,FLOAT(scale_),FLOAT(offsetX_),FLOAT(offsetY_)};SetWorldTransform(target,&xf);
        for(const auto&v:overlayText_){
            for(auto offset:{POINT{-1,0},POINT{1,0},POINT{0,-1},POINT{0,1}})
                text(target,v.value,v.x+offset.x,v.y+offset.y,v.w,v.h,v.size,RGB(6,9,14),v.bold,false,recordingStyle_.face);
            text(target,v.value,v.x,v.y,v.w,v.h,v.size,v.color,v.bold,false,recordingStyle_.face);
        }
        RestoreDC(target,saved);
    };
    if(desktop::automatedSession()&&GetEnvironmentVariableW(L"NGMV_LABEL_GDI_BASELINE",nullptr,0)){draw(dc);return;}
    // Cache text coverage, including ClearType's individual color components.
    // Rendering against black/white yields premultiplied ink and transmission;
    // composite over the NEW waveform each frame, never an opaque label box.
    size_t key=size_t(bufferWidth_)*1315423911u+bufferHeight_;
    auto mix=[&](size_t v){key^=v+size_t(0x9e3779b9)+(key<<6)+(key>>2);};
    mix(std::hash<std::wstring>{}(recordingStyle_.face));
    mix(size_t(offsetX_));mix(size_t(offsetY_));mix(std::hash<double>{}(scale_));
    for(const auto&v:overlayText_){mix(std::hash<std::wstring>{}(v.value));for(int n:{v.x,v.y,v.w,v.h,v.size,int(v.color),int(v.bold)})mix(size_t(n));}
    if(key!=labelCacheKey_||labelPixels_.empty()){
        BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=bufferWidth_;info.bmiHeader.biHeight=-bufferHeight_;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
        void*bits=nullptr;HDC mem=CreateCompatibleDC(dc);HBITMAP bmp=mem?CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0):nullptr;
        if(!mem||!bmp){if(bmp)DeleteObject(bmp);if(mem)DeleteDC(mem);draw(dc);return;}
        auto old=SelectObject(mem,bmp);auto pixels=static_cast<unsigned long*>(bits);size_t count=size_t(bufferWidth_)*bufferHeight_;
        std::fill(pixels,pixels+count,0);draw(mem);GdiFlush();std::vector<unsigned long> black(pixels,pixels+count);
        std::fill(pixels,pixels+count,0xffffff);draw(mem);GdiFlush();
        labelPixels_.clear();
        for(size_t i=0;i<count;++i){unsigned long b=black[i]&0xffffff,w=pixels[i]&0xffffff;if(!b&&w==0xffffff)continue;
            unsigned long remain=0;for(int shift:{0,8,16})remain|=unsigned long(std::clamp(int((w>>shift)&255)-int((b>>shift)&255),0,255))<<shift;
            labelPixels_.push_back({i,b,remain});
        }
        SelectObject(mem,old);DeleteObject(bmp);DeleteDC(mem);labelCacheKey_=key;
    }
    for(const auto&p:labelPixels_){unsigned long base=bufferPixels_[p.index],result=0;
        for(int shift:{0,8,16})result|=(((p.ink>>shift)&255)+(((base>>shift)&255)*((p.remain>>shift)&255)+127)/255)<<shift;
        bufferPixels_[p.index]=result;
    }
}
void Window::drawWaves() {
    // Rasterize the actual min/max envelope directly: no per-segment kernel/GDI calls.
    const int thickness = std::max(1, int(std::round((recording_?recordingStyle_.lineWidth:2) * scale_)));
    for (const auto &segment : segments_) {
        int x = int(segment.from.x * scale_) + offsetX_;
        int y = int(segment.from.y * scale_) + offsetY_;
        const int endX = int(segment.to.x * scale_) + offsetX_;
        const int endY = int(segment.to.y * scale_) + offsetY_;
        const int dx = std::abs(endX - x), dy = -std::abs(endY - y);
        const int stepX = x < endX ? 1 : -1, stepY = y < endY ? 1 : -1;
        int error = dx + dy;
        const unsigned long color = (GetRValue(segment.color) << 16) |
                                    (GetGValue(segment.color) << 8) | GetBValue(segment.color);
        // Most envelope spans are vertical. Fill the clipped span once rather
        // than stamping overlapping 2x2 boxes for every pixel along it.
        if(x==endX||y==endY){
            int left=std::clamp(std::min(x,endX)-thickness/2,0,bufferWidth_);
            int right=std::clamp(std::max(x,endX)-thickness/2+thickness,0,bufferWidth_);
            int top=std::clamp(std::min(y,endY)-thickness/2,0,bufferHeight_);
            int bottom=std::clamp(std::max(y,endY)-thickness/2+thickness,0,bufferHeight_);
            for(int row=top;row<bottom;++row)std::fill(bufferPixels_+size_t(row)*bufferWidth_+left,bufferPixels_+size_t(row)*bufferWidth_+right,color);
            continue;
        }
        for (;;) {
            const int left = std::clamp(x - thickness / 2, 0, bufferWidth_);
            const int right = std::clamp(x - thickness / 2 + thickness, 0, bufferWidth_);
            const int top = std::clamp(y - thickness / 2, 0, bufferHeight_);
            const int bottom = std::clamp(y - thickness / 2 + thickness, 0, bufferHeight_);
            for (int row = top; row < bottom; ++row)
                std::fill(bufferPixels_ + size_t(row) * bufferWidth_ + left,
                          bufferPixels_ + size_t(row) * bufferWidth_ + right, color);
            if (x == endX && y == endY)
                break;
            const int twice = 2 * error;
            if (twice >= dy) {
                error += dy;
                x += stepX;
            }
            if (twice <= dx) {
                error += dx;
                y += stepY;
            }
        }
    }
}
void Window::capture() {
    RECT r;
    GetClientRect(hwnd_, &r);
    int w = r.right, h = r.bottom;
    auto dc = GetDC(hwnd_);
    auto mem = CreateCompatibleDC(dc);
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = w;
    info.bmiHeader.biHeight = -h;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void *bits = nullptr;
    auto bmp = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    auto old = SelectObject(mem, bmp);
    wchar_t benchmark[2];
    if (GetEnvironmentVariableW(L"NGMV_RENDER_BENCHMARK", benchmark, 2)) {
        for (int i = 0; i < 10; ++i)
            renderFrame(mem, w, h);
        GdiFlush();
        auto resourcesBefore = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        std::vector<double> durations;
        double paintTotal=0,wavesTotal=0,labelsTotal=0;
        for (int i = 0; i < 120; ++i) {
            auto begin = std::chrono::steady_clock::now();
            renderFrame(mem, w, h);
            paintTotal+=lastPaintMs_;wavesTotal+=lastWavesMs_;labelsTotal+=lastLabelsMs_;
            GdiFlush();
            durations.push_back(
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin)
                    .count());
        }
        auto resourcesAfter = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
        double total = 0;
        for (double ms : durations)
            total += ms;
        std::sort(durations.begin(), durations.end());
        std::ofstream report(std::filesystem::path(screenshot_ + L".render.csv"));
        report << "width,height,frames,mean_ms,p95_ms,gdi_before,gdi_after,paint_ms,waves_ms,labels_ms\n"
               << w << ',' << h << ",120," << total / durations.size() << ',' << durations[113]
               << ',' << resourcesBefore << ',' << resourcesAfter << ',' << paintTotal/120 << ',' << wavesTotal/120 << ',' << labelsTotal/120 << '\n';
    }
    renderFrame(mem, w, h);
    GdiFlush();
    BITMAPFILEHEADER file{};
    file.bfType = 0x4d42;
    file.bfOffBits = sizeof(file) + sizeof(BITMAPINFOHEADER);
    file.bfSize = file.bfOffBits + w * h * 4;
    std::ofstream f(std::filesystem::path(screenshot_), std::ios::binary);
    f.write(reinterpret_cast<char *>(&file), sizeof file);
    f.write(reinterpret_cast<char *>(&info.bmiHeader), sizeof(BITMAPINFOHEADER));
    f.write(static_cast<char *>(bits), w * h * 4);
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(hwnd_, dc);
}
LRESULT CALLBACK Window::procedure(HWND w, UINT m, WPARAM a, LPARAM b) {
    auto *self = reinterpret_cast<Window *>(GetWindowLongPtrW(w, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        self = static_cast<Window *>(reinterpret_cast<CREATESTRUCTW *>(b)->lpCreateParams);
        self->hwnd_ = w;
        SetWindowLongPtrW(w, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    try {
        return self ? self->event(m, a, b) : DefWindowProcW(w, m, a, b);
    } catch (const std::exception &e) {
        if (self)
            self->report(e);
        return 0;
    }
}
LRESULT Window::event(UINT m, WPARAM a, LPARAM b) {
    switch (m) {
    case WM_APP + 74:
        // Read-only scalar observations for our isolated offscreen regression.
        // No pointers, audio data or user settings are exposed by this hook.
        if (!screenshot_.empty() && desktop::automatedSession()) {
            switch (a) {
            case 0:
                return player_.loaded();
            case 1:
                return player_.playing();
            case 2:
                return LRESULT(player_.seconds() * 1000);
            case 3:
                return LRESULT(std::lround(player_.master() * 100));
            case 5:
                return LRESULT(std::lround(player_.speed() * 100));
            case 6:
                return LRESULT(std::lround(player_.pitch() * 100));
            case 7:
                return LRESULT(std::lround(player_.reverbAmount() * 100));
            case 8:
                return LRESULT(std::lround(player_.reverbDecay() * 10));
            case 9:
                return speedStep_;
            case 14: return fullscreen_;
            case 15: return recording_;
            case 16: return player_.repeat();
            case 17: return LRESULT(player_.channels().size());
            case 18: {auto states=player_.states();return b>=0 && size_t(b)<states.size()?states[size_t(b)].mute:0;}
            case 19: {auto states=player_.states();return b>=0 && size_t(b)<states.size()?LRESULT(std::lround(states[size_t(b)].volume*100)):-1;}
            case 27: return virtualMidiAvailable_;
            case 28: return LRESULT(player_.tracks().size());
            case 29: return player_.track();
            case 30:return spectrumMode_;
            case 31:return spectrumStyle_;
            case 32:return LRESULT(spectrumPeak_*1000);
            case 33:return 0; // Retired history diagnostic.
            case 34:return GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
            case 35:return spectrogram_.size();
            case 36:return spectrogramTimeMs_;
            case 37:return spectrumChoiceWindow_&&IsWindowVisible(spectrumChoiceWindow_);
            case 38:return hiddenChannelCount();
            case 39:return b>=0&&size_t(b)<hiddenChannels_.size()&&hiddenChannels_[size_t(b)];
            case 40:return remoteWindow_&&IsWindowVisible(remoteWindow_);
            case 41:return player_.usesLocalMidiBank();
            case 42:{if(!player_.usesLocalMidiBank()||player_.tracks().empty())return 0;auto ext=std::filesystem::u8path(player_.tracks()[0].game).extension().wstring();return !_wcsicmp(ext.c_str(),L".dls")?1:!_wcsicmp(ext.c_str(),L".sf2")?2:0;}
            case 43:return waveformTail_.active();
            case 44:return LRESULT(waveformTail_.peak()*1000000);
            case 45:return windowSamples_;
            case 46:return selectedWaveZoomChannel_;
            case 47:return b>=0&&size_t(b)<channelWaveformZoomSteps_.size()?waveformZoomStepForChannel(size_t(b)):-1;
            case 49:return otherWaveform_?3:corrscopeWaveform_?2:legacyWaveformMotion_?1:0;
            case 50:return uiEnglish()?1:0;
            case 52:return LRESULT(player_.masterLimit()*100);
            case 53:return LRESULT(player_.channelLimit()*100);
            case 54:return midiLocalBankSearch();
            case 51:return corrscopeWorker_?LRESULT(corrscopeWorker_->completed()):0;
            case 48:return exportWindow_&&IsWindow(exportWindow_)?GetDlgItemInt(exportWindow_,2703,nullptr,FALSE):-1;
            case 25: return virtualMidiReloads_;
            case 26: return !virtualMidiError_.empty();
            case 23: return midiDeviceOutput();
            case 22: return recordingLabelOverflow_;
            case 20: return LRESULT(visibleChannels().size());
            case 21: {auto visible=visibleChannels();return b>=0&&size_t(b)<visible.size()?LRESULT(visible[size_t(b)]):-1;}
            case 12:
                return LRESULT(player_.underruns());
            case 13:
                return !player_.error().empty();
            case 10: {
                auto states = player_.states();
                return states.empty() ? 0 : LRESULT(std::lround(states[0].volume * 100));
            }
            case 11: {
                auto states = player_.states();
                return std::all_of(states.begin(), states.end(), [&](const auto &v) {
                    return states.empty() || v.volume == states[0].volume;
                });
            }
            case 4: {
                auto states = player_.states();
                return !states.empty() && states[0].mute;
            }
            }
        }
        return 0;
    case DisplayPacer::Message:
        framePacer_.acknowledge();
#ifndef NGMV_TEST_TIMER_ONLY_BASELINE
        updatePlayback();
#endif
        if(!IsIconic(hwnd_))updateSpectrum();
        if (!IsIconic(hwnd_) && (player_.playing() || changing_ || waveformTail_.active() || (spectrumMode_ && (spectrumStyle_==3||spectrumPeak_>.001f))))
            InvalidateRect(hwnd_, nullptr, FALSE);
        return 0;
    case WM_COPYDATA: {
        std::wstring path;
        if (pendingFiles_.size() >= 32 ||
            !desktop::decodeRequest(reinterpret_cast<COPYDATASTRUCT *>(b), path))
            return FALSE;
        pendingFiles_.push_back(std::move(path));
        PostMessageW(hwnd_, desktop::OpenQueuedFile, 0, 0);
        return TRUE;
    }
    case desktop::OpenQueuedFile:
        if (changing_) {
            SetTimer(hwnd_, 3, 100, nullptr);
            return 0;
        }
        if (!pendingFiles_.empty()) {
            auto path = std::move(pendingFiles_.front());
            pendingFiles_.pop_front();
            if(screenshot_.empty()){
            ShowWindow(hwnd_, IsIconic(hwnd_) ? SW_RESTORE : SW_SHOW);
            if (!SetForegroundWindow(hwnd_)) {
                FLASHWINFO flash{sizeof(FLASHWINFO), hwnd_, FLASHW_TRAY, 3, 0};
                FlashWindowEx(&flash);
            }
            }
            try {
                if (!path.empty() && open(path) && !player_.playing())
                    player_.play();
            } catch (const std::exception &e) {
                report(e);
            }
            if (!pendingFiles_.empty())
                PostMessageW(hwnd_, desktop::OpenQueuedFile, 0, 0);
        }
        return 0;
    case desktop::AskDefaultApps:
        try {
            desktop::defaultAppsPrompt(hwnd_, false, recording_);
        } catch (const std::exception &e) {
            report(e);
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((a & 0xfff0) == desktop::DefaultAppsCommand) {
            try {
                desktop::defaultAppsPrompt(hwnd_, true, recording_);
            } catch (const std::exception &e) {
                report(e);
            }
            return 0;
        }
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd_, &ps);
        RECT r;
        GetClientRect(hwnd_, &r);
        if (r.right && r.bottom) {
            try {
                renderFrame(dc, r.right, r.bottom);
            } catch (...) {
                EndPaint(hwnd_, &ps);
                throw;
            }
        }
        EndPaint(hwnd_, &ps);
        return 0;
    }
    case WM_TIMER:
        if (a == 4) {
            savePreferences();
            return 0;
        }
        if (a == 3) {
            KillTimer(hwnd_, 3);
            PostMessageW(hwnd_, desktop::OpenQueuedFile, 0, 0);
            return 0;
        }
        try {
            updatePlayback();
            if (a == 2) {
                KillTimer(hwnd_, 2);
                capture();
                DestroyWindow(hwnd_);
                return 0;
            }
        } catch (const std::exception &e) {
            report(e);
        }
        if (a != 1)
            InvalidateRect(hwnd_, nullptr, FALSE);
        return 0;
    case WM_SIZE:
        InvalidateRect(hwnd_, nullptr, FALSE);
        return 0;
    case WM_LBUTTONDOWN:
        click(GET_X_LPARAM(b), GET_Y_LPARAM(b));
        return 0;
    case WM_RBUTTONUP:
        hideChannelAt(GET_X_LPARAM(b),GET_Y_LPARAM(b));
        return 0;
    case WM_MOUSEMOVE:
        mouseMove(GET_X_LPARAM(b), GET_Y_LPARAM(b));
        return 0;
    case WM_LBUTTONUP:
        if(allVolumeDirty_){savePreferences();allVolumeDirty_=false;}
        drag_ = -1;
        ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        if(allVolumeDirty_){savePreferences();allVolumeDirty_=false;}
        drag_ = -1;
        return 0;
    case WM_DROPFILES: {
        auto drop = reinterpret_cast<HDROP>(a);
        wchar_t p[32768];
        DragQueryFileW(drop, 0, p, 32768);
        DragFinish(drop);
        open(p);
        return 0;
    }
    case WM_KEYDOWN:
        if (changing_)
            return 0;
        try {
            if (a == VK_F1)
                showAbout();
            else if (a == 'O' && (GetKeyState(VK_CONTROL) & 0x8000))
                openDialog();
            else if (a == VK_SPACE) {
                if (player_.playing())
                    player_.pause();
                else
                    player_.play();
            } else if (a == 'A')
                autoplay_ = !autoplay_;
            else if(a==VK_F6)toggleSpectrum();
            else if(a==VK_F7)showSpectrumChoices();
            else if (a == VK_F8)
                soundFontMenu();
            else if (a == VK_F9) {
                setRecording(!recording_);
                drag_ = -1;
                ReleaseCapture();
                ModifyMenuW(GetSystemMenu(hwnd_, FALSE), desktop::DefaultAppsCommand,
                            MF_BYCOMMAND | MF_STRING, desktop::DefaultAppsCommand,
                            recording_ ? L"Default apps... (F10)" : L"기본 앱 설정... (F10)");
            } else if (a == VK_F10)
                desktop::defaultAppsPrompt(hwnd_, true, recording_);
            else if (a == VK_F12){if(!(b&(LPARAM(1)<<30)))toggleRemote();}
            else if (a == VK_F11)
                toggleFullscreen();
            else if (a == VK_ESCAPE && fullscreen_)
                toggleFullscreen();
            else if (a == VK_OEM_PLUS)
                setSelectedWaveformZoomStep(waveformZoomStepForChannel(selectedWaveZoomChannel_ < 0 ? 0 : size_t(selectedWaveZoomChannel_)) + 1);
            else if (a == VK_OEM_MINUS)
                setSelectedWaveformZoomStep(std::max(0, waveformZoomStepForChannel(selectedWaveZoomChannel_ < 0 ? 0 : size_t(selectedWaveZoomChannel_)) - 1));
            else if (a == VK_LEFT && player_.loaded())
                nextTrack(-1);
            else if (a == VK_RIGHT && player_.loaded())
                nextTrack(1);
        } catch (const std::exception &e) {
            report(e);
        }
        InvalidateRect(hwnd_, nullptr, FALSE);
        return 0;
    case WM_GETMINMAXINFO: {
        auto p = reinterpret_cast<MINMAXINFO *>(b);
        p->ptMinTrackSize = {800, 490};
        p->ptMaxTrackSize = {8192, 8192};
        return 0;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd_);
        return 0;
    case WM_DESTROY:
        if(exportWindow_&&IsWindow(exportWindow_))DestroyWindow(exportWindow_);
        if(hiddenChannelsWindow_&&IsWindow(hiddenChannelsWindow_))DestroyWindow(hiddenChannelsWindow_);
        if(spectrumChoiceWindow_&&IsWindow(spectrumChoiceWindow_))DestroyWindow(spectrumChoiceWindow_);
        if(remoteWindow_&&IsWindow(remoteWindow_))DestroyWindow(remoteWindow_);
        if(equalizerWindow_&&IsWindow(equalizerWindow_))DestroyWindow(equalizerWindow_);
        if (aboutWindow_ && IsWindow(aboutWindow_))
            DestroyWindow(aboutWindow_);
        framePacer_.stop();
        savePreferences();
        RemovePropW(hwnd_, desktop::InstanceProperty);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd_, m, a, b);
}
int Window::run(HINSTANCE instance, const std::filesystem::path &initial,
                const std::filesystem::path &screenshot, int width, int height, bool recording,
                bool playInitial) {
    SetProcessDPIAware();
    recording_ = recording;
    preferencesEnabled_ = (screenshot.empty() ||
                           GetEnvironmentVariableW(L"NGMV_SETTINGS_TEST_FILE", nullptr, 0) > 0) &&
                          (!desktop::automatedSession() ||
                           GetEnvironmentVariableW(L"NGMV_SETTINGS_TEST_FILE", nullptr, 0) > 0);
    if (preferencesEnabled_) {
        preferences_.load(desktop::Settings::path());
        // Recording appearance starts from defaults; presets are loaded explicitly by the user.
        setUiLanguage(preferences_.get("uiLanguage",1,0,1)!=0);
        player_.showAllChannels(preferences_.get("showAllChannels",0,0,1)!=0);
        player_.equalizerEnabled(preferences_.get("eqEnabled",0,0,1)!=0);
        for(size_t band=0;band<20;band++)player_.equalizerGain(band,preferences_.get("eqBand"+std::to_string(band),0,-200,200));
        const int common=preferences_.get("allChannelVolume",-1,0,500);
        if(common>=0)player_.channelVolumes(common/100.f);
        midiDeviceOutput(preferences_.get("midiOutputRevision",0,0,99999)>=15122 && preferences_.get("midiDeviceOutput",0,0,1)!=0);
        { std::ifstream font(desktop::Settings::path().parent_path()/L"midi-soundfont.txt",std::ios::binary);
          std::string path;char data[32768]{};font.getline(data,32768);if(!font.fail())path=data;if(path.size()<32768 && path.find('\0')==std::string::npos)midiSoundFont(std::filesystem::u8path(path)); }
        midiLocalBankSearch(preferences_.get("midiLocalBankSearch",1,0,1)!=0);
        followVirtualMidi_=preferences_.get("followVirtualMidi",midiSoundFont().empty()?1:0,0,1)!=0;
        player_.master(preferences_.get("master", 100, 0, 500) / 100.f);
        player_.speed(preferences_.get("speed", 100, 50, 200) / 100.f);
        player_.pitch(preferences_.get("pitch", 100, 50, 200) / 100.f);
        const bool currentDefaults = preferences_.get("controlsRevision", 0, 0, 9999) >= 1415;
        speedStep_ = currentDefaults && preferences_.get("speedStep", 1, 1, 10)==10 ? 10 : 1;
        player_.reverb(preferences_.get("reverb", 0, 0, 1) != 0);
        player_.reverbAmount((currentDefaults ? preferences_.get("reverbAmount", 76, 0, 100) : 76) /
                             100.f);
        player_.reverbDecay((currentDefaults ? preferences_.get("reverbDecay", 30, 1, 30) : 30) /
                            10.f);
        player_.repeat(preferences_.get("repeat", 0, 0, 1) != 0);
        autoplay_ = preferences_.get("autoplay", 1, 0, 1) != 0;
        legacyWaveformMotion_ = preferences_.get("legacyWaveformMotion", 0, 0, 1) != 0;
        corrscopeWaveform_ = preferences_.get("waveformModeRevision",0,0,9999)<164?!legacyWaveformMotion_:preferences_.get("corrscopeWaveform",1,0,1)!=0;
        otherWaveform_=preferences_.get("otherWaveform",0,0,1)!=0;
        if(otherWaveform_){legacyWaveformMotion_=false;corrscopeWaveform_=false;}
        if(corrscopeWaveform_)legacyWaveformMotion_=false;
        preferences_.values.erase("infinitePlayback");
        recording_ = recording || preferences_.get("recording", 0, 0, 1) != 0;
        int zoomStep = preferences_.get("waveformZoomStep", -1, 0, 32);
        if(zoomStep>=0)
            setWaveformZoomStep(zoomStep);
        else {
            int zoom = preferences_.get("waveformZoom", -1, 0, 4);
            if (zoom >= 0) {
                const int legacyStep[] = {0, 1, 2, 4, 8};
                setWaveformZoomStep(legacyStep[zoom]);
            } else {
            int samples = preferences_.get("windowSamples", 1024, 64, 4096);
            // The previous default was 2048; migrate only the pre-zoom default.
            if(samples==2048)samples=1024;
            if (samples >= 64 && samples <= 4096)
                windowSamples_ = samples;
            waveformZoomStep_ = windowSamples_ <= 64 ? 32 : windowSamples_ >= 4096 ? 0 :
                                std::clamp(int(std::lround(2048.0 / windowSamples_)), 1, 32);
            }
        }
        width = preferences_.get("width", width, 800, 8192);
        height = preferences_.get("height", height, 490, 8192);
        // A previously available output rate may fail on a different device.
        try {
            player_.rate(preferences_.get("rate", 96000, 16000, 96000));
        } catch (const std::exception &) { /* Keep the output's existing default. */
        }
    }
    loadVisualPreferences();
    virtualMidiAvailable_=virtualMidiInstalled();
    if(!virtualMidiAvailable_){midiDeviceOutput(false);followVirtualMidi_=false;}
    WNDCLASSW wc{};
    wc.hInstance = instance;
    wc.lpszClassName = desktop::WindowClass;
    wc.lpfnWndProc = procedure;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(101), IMAGE_ICON,
                                             GetSystemMetrics(SM_CXICON),
                                             GetSystemMetrics(SM_CYICON), LR_SHARED));
    RegisterClassW(&wc);
    RECT r{0, 0, width, height};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    hwnd_ = CreateWindowW(wc.lpszClassName, L"Nintendo Music Studio · 1.6.6b", WS_OVERLAPPEDWINDOW,
                          screenshot.empty() ? CW_USEDEFAULT : -20000,
                          screenshot.empty() ? CW_USEDEFAULT : -20000, r.right - r.left,
                          r.bottom - r.top, nullptr, nullptr, instance, this);
    if (!hwnd_)
        throw std::runtime_error("Cannot create window.");
    SendMessageW(hwnd_, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(wc.hIcon));
    auto smallIcon =
        LoadImageW(instance, MAKEINTRESOURCEW(101), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                   GetSystemMetrics(SM_CYSMICON), LR_SHARED);
    SendMessageW(hwnd_, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(smallIcon));
    if (screenshot.empty()) {
        if (!SetPropW(hwnd_, desktop::InstanceProperty,
                      reinterpret_cast<HANDLE>(desktop::instanceToken())))
            throw std::runtime_error("Cannot initialize file handoff.");
        auto menu = GetSystemMenu(hwnd_, FALSE);
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, desktop::DefaultAppsCommand,
                    recording_ ? L"Default apps... (F10)" : L"기본 앱 설정... (F10)");
    }
    DragAcceptFiles(hwnd_, TRUE);
    ShowWindow(hwnd_, preferencesEnabled_ && preferences_.get("maximized", 0, 0, 1)
                          ? SW_SHOWMAXIMIZED
                          : SW_SHOW);
    if (!screenshot.empty()) {
        SetWindowPos(hwnd_, nullptr, 0, 0, r.right - r.left, r.bottom - r.top,
                     SWP_NOZORDER | SWP_NOMOVE);
    }
    SetTimer(hwnd_, 1, 16, nullptr);
    framePacer_.start(hwnd_);
    if (preferencesEnabled_)
        SetTimer(hwnd_, 4, 1000, nullptr);
    if (!initial.empty() && open(initial) && playInitial && !player_.playing())
        player_.play();
    if (screenshot.empty())
        PostMessageW(hwnd_, desktop::AskDefaultApps, 0, 0);
    if (!screenshot.empty()) {
        if (player_.loaded() && !player_.playing() && !(desktop::automatedSession() &&
            GetEnvironmentVariableW(L"NGMV_TEST_NO_SNAPSHOT_PLAY",nullptr,0)>0))
            player_.play();
        screenshot_ = screenshot.wstring();
        unsigned delay = 1200;
        if (desktop::automatedSession()) {
            wchar_t value[16]{};
            DWORD size = GetEnvironmentVariableW(L"NGMV_TEST_SNAPSHOT_MS", value, 16);
            if (size && size < 16)
                delay = unsigned(std::clamp(_wtoi(value), 1200, 20000));
        }
        SetTimer(hwnd_, 2, delay, nullptr);
    }
    const bool dropPlaybackTimer=!screenshot_.empty() && desktop::automatedSession() &&
        GetEnvironmentVariableW(L"NGMV_TEST_DISABLE_PLAYBACK_TIMER",nullptr,0)>0;
    // Remote visibility is session-only and independent of recording preference.
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        // Fault-injection only in explicitly isolated snapshot tests: verify
        // transport still advances with no idle timer delivery at all.
        if(dropPlaybackTimer && msg.hwnd==hwnd_ && msg.message==WM_TIMER && msg.wParam==1)continue;
        if(tracksWindow_&&(msg.hwnd==tracksWindow_||IsChild(tracksWindow_,msg.hwnd))){
            if(msg.message==WM_KEYDOWN&&msg.wParam==VK_RETURN){chooseTrackPicker();continue;}
            if(msg.message==WM_KEYDOWN&&msg.wParam==VK_ESCAPE){ShowWindow(tracksWindow_,SW_HIDE);continue;}
            if(IsDialogMessageW(tracksWindow_,&msg))continue;
        }
        auto toolHasMessage=[&](HWND tool){return tool&&(msg.hwnd==tool||IsChild(tool,msg.hwnd));};
        if(msg.message==WM_KEYDOWN&&msg.wParam==VK_F12&&(toolHasMessage(remoteWindow_)||toolHasMessage(equalizerWindow_)||toolHasMessage(spectrumChoiceWindow_)||toolHasMessage(hiddenChannelsWindow_)||toolHasMessage(aboutWindow_)||toolHasMessage(tracksWindow_))){
            PostMessageW(hwnd_,WM_KEYDOWN,VK_F12,msg.lParam);continue;
        }
        if(remoteWindow_&&(msg.hwnd==remoteWindow_||IsChild(remoteWindow_,msg.hwnd))){
            if(msg.message==WM_KEYDOWN&&(msg.wParam==VK_F9||msg.wParam==VK_F6||msg.wParam==VK_F7)){PostMessageW(hwnd_,WM_KEYDOWN,msg.wParam,0);continue;}
            if(IsDialogMessageW(remoteWindow_,&msg))continue;
        }
        if(spectrumChoiceWindow_&&(msg.hwnd==spectrumChoiceWindow_||IsChild(spectrumChoiceWindow_,msg.hwnd))){
            if(msg.message==WM_KEYDOWN&&(msg.wParam==VK_F7||msg.wParam==VK_F6||msg.wParam==VK_F9)){PostMessageW(hwnd_,WM_KEYDOWN,msg.wParam,0);continue;}
            if(IsDialogMessageW(spectrumChoiceWindow_,&msg))continue;
        }
        if(hiddenChannelsWindow_&&(msg.hwnd==hiddenChannelsWindow_||IsChild(hiddenChannelsWindow_,msg.hwnd))){
            if(msg.message==WM_KEYDOWN&&msg.wParam==VK_F9){PostMessageW(hwnd_,WM_KEYDOWN,VK_F9,0);continue;}
            if(IsDialogMessageW(hiddenChannelsWindow_,&msg))continue;
        }
        if(recordingEditor_&&(msg.hwnd==recordingEditor_||IsChild(recordingEditor_,msg.hwnd))&&IsDialogMessageW(recordingEditor_,&msg))continue;
        if(equalizerWindow_&&(msg.hwnd==equalizerWindow_||IsChild(equalizerWindow_,msg.hwnd))&&IsDialogMessageW(equalizerWindow_,&msg))continue;
        if (aboutWindow_ && (msg.hwnd == aboutWindow_ || IsChild(aboutWindow_, msg.hwnd))) {
            if (msg.message == WM_KEYDOWN && msg.wParam == VK_F1) {
                showAbout();
                continue;
            }
            if (IsDialogMessageW(aboutWindow_, &msg))
                continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return int(msg.wParam);
}
} // namespace ngmv

