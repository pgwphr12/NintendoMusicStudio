#include "Window.hpp"
#include "app/WindowsIntegration.hpp"
#include "ToolLayout.hpp"
#include "UiLanguage.hpp"
#include <commctrl.h>
#include <commdlg.h>
#include <cwchar>
#include <stdexcept>
namespace ngmv {
std::wstring wide(const std::string&);
namespace {
HWND ctl(HWND h,const wchar_t* kind,const wchar_t* label,int id,int x,int y,int w,int height,DWORD style=0){
 auto c=CreateWindowExW(0,kind,label,WS_CHILD|WS_VISIBLE|style,x,y,w,height,h,reinterpret_cast<HMENU>(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
 setUiText(c,label);SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);return c;
}
std::wstring input(HWND h,int id){wchar_t b[1024]{};GetDlgItemTextW(h,id,b,1024);return b;}
void put(HWND h,int id,const std::wstring&s){SetDlgItemTextW(h,id,s.c_str());}
void number(HWND h,int id,int n){put(h,id,std::to_wstring(n));}
int number(HWND h,int id,int lo,int hi){BOOL ok=FALSE;int value=int(GetDlgItemInt(h,id,&ok,TRUE));if(!ok||value<lo||value>hi)throw std::runtime_error("A number is outside the allowed range.");return value;}
std::wstring hex(int color){if(color<0)return {};wchar_t b[16]{};swprintf_s(b,L"#%02X%02X%02X",GetRValue(color),GetGValue(color),GetBValue(color));return b;}
int color(HWND h,int id){auto s=input(h,id);if(s.empty())return -1;if(s.front()==L'#')s.erase(s.begin());if(s.size()!=6||s.find_first_not_of(L"0123456789abcdefABCDEF")!=std::wstring::npos)throw std::runtime_error("Enter #RRGGBB, or leave blank for the default.");unsigned n=unsigned(std::stoul(s,nullptr,16));return int(RGB((n>>16)&255,(n>>8)&255,n&255));}
// Common dialogs can inherit an off-screen/default placement from an owned tool.
// Place the real picker over its editor without making either window topmost.
UINT_PTR CALLBACK colorPickerHook(HWND dialog,UINT message,WPARAM,LPARAM data){
 if(message==WM_INITDIALOG){
  const auto* options=reinterpret_cast<const CHOOSECOLORW*>(data);RECT owner{},r{};
  GetWindowRect(options->hwndOwner,&owner);GetWindowRect(dialog,&r);
  const LONG w=r.right-r.left,h=r.bottom-r.top;
  r.left=owner.left+(owner.right-owner.left-w)/2;r.top=owner.top+(owner.bottom-owner.top-h)/2;r.right=r.left+w;r.bottom=r.top+h;
  r=clampToolRect(r,toolWorkArea(options->hwndOwner));
  SetWindowPos(dialog,HWND_TOP,r.left,r.top,0,0,SWP_NOSIZE|SWP_SHOWWINDOW);
  if(!desktop::automatedSession())SetForegroundWindow(dialog);
 }
 return 0;
}
void chooseColor(HWND h,int id){
 int current=color(h,id);static COLORREF custom[16]{};CHOOSECOLORW c{};
 c.lStructSize=sizeof(c);c.hwndOwner=h;c.rgbResult=current<0?(id==2807?RGB(0,0,0):id==2828?RGB(18,24,35):RGB(255,255,255)):COLORREF(current);c.lpCustColors=custom;
 c.Flags=CC_FULLOPEN|CC_RGBINIT|CC_ENABLEHOOK;c.lpfnHook=colorPickerHook;
 if(!desktop::automatedSession())SetForegroundWindow(h);
 if(ChooseColorW(&c))put(h,id,hex(int(c.rgbResult)));
 else if(auto error=CommDlgExtendedError())throw std::runtime_error("Cannot open the color picker (Windows error "+std::to_string(error)+"). Enter #RRGGBB instead.");
}

void channelInputs(HWND h,const RecordingStyle::Channel& c){put(h,2802,c.name);put(h,2803,hex(c.wave));put(h,2805,hex(c.label));SendDlgItemMessageW(h,2832,CB_SETCURSEL,c.pitchColor+1,0);}
void captureChannel(HWND h,RecordingStyle& s,const std::vector<std::string>& keys,int selected){
 if(selected<0||size_t(selected)>=keys.size())return;auto name=input(h,2802);if(name.size()>96||name.find_first_of(L"\r\n\t")!=std::wstring::npos)throw std::runtime_error("A recording label must be one line, at most 96 characters.");
 auto& c=s.channels[keys[size_t(selected)]];c.name=std::move(name);c.wave=color(h,2803);c.label=color(h,2805);
 c.pitchColor=int(SendDlgItemMessageW(h,2832,CB_GETCURSEL,0,0))-1;
 if(c.pitchColor<-1||c.pitchColor>1)throw std::runtime_error("Choose a waveform color mode.");
}
}
const std::string& Window::recordingChannelKey(size_t c)const{
 static const std::string empty;return c<recordingChannelKeys_.size()?recordingChannelKeys_[c]:empty;
}
void Window::updateRecordingEditor(bool force){
 if(!recordingEditor_)return;std::vector<std::string> keys;for(size_t c=0;c<player_.channels().size();++c)keys.push_back(recordingChannelKey(c));
 if(!force&&keys==recordingEditorKeys_)return;
 if(!force)recordingDraft_=recordingStyle_;
 recordingEditorKeys_=keys;auto h=recordingEditor_;
 SendDlgItemMessageW(h,2801,CB_RESETCONTENT,0,0);for(const auto& c:player_.channels()){auto name=wide(c.name);SendDlgItemMessageW(h,2801,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name.c_str()));}
 recordingSelection_=keys.empty()?-1:std::clamp(recordingSelection_,0,int(keys.size()-1));SendDlgItemMessageW(h,2801,CB_SETCURSEL,recordingSelection_,0);
 for(int id:{2801,2802,2803,2804,2805,2806,2824,2832,2833})EnableWindow(GetDlgItem(h,id),!keys.empty());
 if(recordingSelection_>=0)channelInputs(h,recordingDraft_.channel(keys[size_t(recordingSelection_)]));
 SendDlgItemMessageW(h,2834,BM_SETCHECK,recordingDraft_.laneBorders?BST_CHECKED:BST_UNCHECKED,0);
 SendDlgItemMessageW(h,2830,BM_SETCHECK,recordingDraft_.edgeToEdge?BST_CHECKED:BST_UNCHECKED,0);
 SendDlgItemMessageW(h,2831,BM_SETCHECK,recordingDraft_.pitchColors?BST_CHECKED:BST_UNCHECKED,0);
 SendDlgItemMessageW(h,2827,CB_SETCURSEL,recordingDraft_.laneStyle,0);put(h,2828,hex(recordingDraft_.laneBackground));
 put(h,2807,hex(recordingDraft_.background));put(h,2809,recordingDraft_.face);number(h,2810,recordingDraft_.fontSize);number(h,2813,recordingDraft_.lineWidth);
 SendDlgItemMessageW(h,2812,BM_SETCHECK,recordingDraft_.bold?BST_CHECKED:BST_UNCHECKED,0);
 SendDlgItemMessageW(h,2814,CB_SETCURSEL,recordingDraft_.columns,0);
 number(h,2815,recordingDraft_.marginX);number(h,2816,recordingDraft_.marginY);number(h,2817,recordingDraft_.gapX);number(h,2818,recordingDraft_.gapY);
 SendDlgItemMessageW(h,2819,CB_SETCURSEL,recordingDraft_.labelPosition,0);number(h,2820,recordingDraft_.labelX);number(h,2821,recordingDraft_.labelY);
 SendDlgItemMessageW(h,2822,BM_SETCHECK,recordingDraft_.showNames?BST_CHECKED:BST_UNCHECKED,0);
}
void Window::applyRecordingEditor(){
 auto h=recordingEditor_;auto next=recordingDraft_;captureChannel(h,next,recordingEditorKeys_,recordingSelection_);
 next.laneBorders=SendDlgItemMessageW(h,2834,BM_GETCHECK,0,0)==BST_CHECKED;
 next.pitchColors=SendDlgItemMessageW(h,2831,BM_GETCHECK,0,0)==BST_CHECKED;
 next.edgeToEdge=SendDlgItemMessageW(h,2830,BM_GETCHECK,0,0)==BST_CHECKED;next.laneStyle=int(SendDlgItemMessageW(h,2827,CB_GETCURSEL,0,0));if(next.laneStyle<0||next.laneStyle>2)throw std::runtime_error("Choose a lane background style.");next.laneBackground=color(h,2828);next.background=color(h,2807);next.face=input(h,2809);if(next.face.empty()||next.face.size()>31||next.face.find_first_of(L"\r\n\t")!=std::wstring::npos)throw std::runtime_error("Enter a font family, at most 31 characters.");
 next.fontSize=number(h,2810,0,72);next.lineWidth=number(h,2813,1,8);next.columns=int(SendDlgItemMessageW(h,2814,CB_GETCURSEL,0,0));
 next.marginX=number(h,2815,0,200);next.marginY=number(h,2816,0,200);next.gapX=number(h,2817,0,120);next.gapY=number(h,2818,0,60);
 next.labelPosition=int(SendDlgItemMessageW(h,2819,CB_GETCURSEL,0,0));next.labelX=number(h,2820,-200,200);next.labelY=number(h,2821,-200,200);
 next.bold=SendDlgItemMessageW(h,2812,BM_GETCHECK,0,0)==BST_CHECKED;next.showNames=SendDlgItemMessageW(h,2822,BM_GETCHECK,0,0)==BST_CHECKED;
 if(next.columns<0||next.columns>4||next.labelPosition<0||next.labelPosition>5)throw std::runtime_error("Choose a layout and label position.");
 recordingStyle_=next;recordingDraft_=std::move(next);labelCacheKey_=0;InvalidateRect(hwnd_,nullptr,FALSE);
}
void Window::localizeRecordingEditor(){
 if(!recordingEditor_)return;
 auto replace=[&](int id,std::initializer_list<const wchar_t*> values){auto h=GetDlgItem(recordingEditor_,id);auto selected=SendMessageW(h,CB_GETCURSEL,0,0);SendMessageW(h,CB_RESETCONTENT,0,0);for(auto value:values){auto text=translateUi(value);SendMessageW(h,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text.c_str()));}SendMessageW(h,CB_SETCURSEL,selected,0);};
 replace(2827,{L"기존 교차 색상",L"단색",L"파형 칸 숨기기"});
 replace(2832,{L"전체 설정 따름",L"고정 색상",L"음높이 색상 (Corrscope)"});
 replace(2814,{L"자동",L"1열",L"2열",L"3열",L"4열"});
 replace(2819,{L"위 왼쪽",L"위 가운데",L"위 오른쪽",L"아래 왼쪽",L"아래 가운데",L"아래 오른쪽"});
}
void Window::showRecordingEditor(){
 if(recordingEditor_&&IsWindow(recordingEditor_)){placeToolVisible(recordingEditor_);ShowWindow(recordingEditor_,SW_SHOWNORMAL);return;}
 recordingDraft_=recordingStyle_;recordingEditorKeys_.clear();recordingSelection_=-1;
 WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"NintendoMusicStudioRecordingStyle";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_BTNFACE+1);
 wc.lpfnWndProc=[](HWND h,UINT m,WPARAM a,LPARAM b)->LRESULT{
  auto self=reinterpret_cast<Window*>(GetWindowLongPtrW(h,GWLP_USERDATA));
  if(m==WM_CREATE){self=static_cast<Window*>(reinterpret_cast<CREATESTRUCTW*>(b)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
   ctl(h,L"STATIC",L"자동 저장되지 않습니다. 다시 쓰려면 설정을 파일로 저장하세요.",0,20,12,710,24);
   auto edit=[&](int id,int x,int y,int w){return ctl(h,L"EDIT",L"",id,x,y,w,27,WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL);};
   auto label=[&](const wchar_t*t,int x,int y,int w=100){ctl(h,L"STATIC",t,0,x,y,w,24);};
   label(L"전체 배경색",20,52);edit(2807,120,48,130);ctl(h,L"BUTTON",L"색상 선택",2808,260,48,100,28,WS_TABSTOP);
   label(L"선 굵기 (1–8)",20,94);edit(2813,150,90,80);
   label(L"글꼴",20,136);edit(2809,120,132,240);ctl(h,L"BUTTON",L"글꼴 선택…",2811,120,168,132,30,WS_TABSTOP);
   label(L"크기 (0=자동)",20,216,125);edit(2810,150,212,80);ctl(h,L"BUTTON",L"굵게",2812,245,212,110,26,BS_AUTOCHECKBOX|WS_TABSTOP);
   label(L"채널 열 배치",20,258);auto c=ctl(h,WC_COMBOBOXW,L"",2814,150,254,210,180,CBS_DROPDOWNLIST|WS_TABSTOP);for(auto t:{L"자동",L"1열",L"2열",L"3열",L"4열"})SendMessageW(c,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));
   label(L"여백 X / Y",20,300);edit(2815,150,296,80);edit(2816,250,296,80);
   label(L"간격 X / Y",20,342);edit(2817,150,338,80);edit(2818,250,338,80);
   label(L"이름 위치",20,384);c=ctl(h,WC_COMBOBOXW,L"",2819,150,380,210,220,CBS_DROPDOWNLIST|WS_TABSTOP);for(auto t:{L"위 왼쪽",L"위 가운데",L"위 오른쪽",L"아래 왼쪽",L"아래 가운데",L"아래 오른쪽"})SendMessageW(c,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));
   label(L"이름 이동 X / Y",20,426,125);edit(2820,150,422,80);edit(2821,250,422,80);
   label(L"채널",400,52,55);ctl(h,WC_COMBOBOXW,L"",2801,455,48,280,240,CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL);
   label(L"표시 이름",400,96);edit(2802,400,122,335);
   label(L"파형 색상",400,169);edit(2803,400,195,160);ctl(h,L"BUTTON",L"색상 선택",2804,580,195,155,28,WS_TABSTOP);
   label(L"이름 색상",400,242);edit(2805,400,268,160);ctl(h,L"BUTTON",L"색상 선택",2806,580,268,155,28,WS_TABSTOP);
   ctl(h,L"STATIC",L"이름 색상을 비우면 파형 색상을 따릅니다.",0,400,304,335,24);
   label(L"파형 색상 방식",400,340,220);c=ctl(h,WC_COMBOBOXW,L"",2832,400,366,335,170,CBS_DROPDOWNLIST|WS_TABSTOP);for(auto t:{L"전체 설정 따름",L"고정 색상",L"음높이 색상 (Corrscope)"})SendMessageW(c,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));
   ctl(h,L"BUTTON",L"선택한 방식을 전체 채널에 적용",2833,400,407,335,30,WS_TABSTOP);
   ctl(h,L"BUTTON",L"선택 채널 초기화",2824,400,447,335,30,WS_TABSTOP);
   ctl(h,L"BUTTON",L"채널 이름 표시",2822,400,488,335,28,BS_AUTOCHECKBOX|WS_TABSTOP);
   label(L"파형 칸 스타일",20,474,125);c=ctl(h,WC_COMBOBOXW,L"",2827,150,470,210,160,CBS_DROPDOWNLIST|WS_TABSTOP);for(auto t:{L"기존 교차 색상",L"단색",L"파형 칸 숨기기"})SendMessageW(c,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(t));
   ctl(h,L"BUTTON",L"파형 좌우 끝 맞춤",2830,20,510,340,28,BS_AUTOCHECKBOX|WS_TABSTOP);
   ctl(h,L"BUTTON",L"전체 채널 음높이 색상",2831,20,550,340,28,BS_AUTOCHECKBOX|WS_TABSTOP);
   label(L"칸 색상 (단색)",400,536,200);edit(2828,400,560,160);ctl(h,L"BUTTON",L"색상 선택",2829,580,560,155,28,WS_TABSTOP);
   ctl(h,L"BUTTON",L"파형 칸 테두리 표시",2834,20,580,340,26,BS_AUTOCHECKBOX|WS_TABSTOP);
   ctl(h,L"BUTTON",L"파일 불러오기…",2835,20,610,170,34,WS_TABSTOP);
   ctl(h,L"BUTTON",L"파일로 저장…",2836,205,610,170,34,WS_TABSTOP);
   ctl(h,L"BUTTON",L"기존 녹화뷰로 복원",2825,400,610,335,34,WS_TABSTOP);
   ctl(h,L"BUTTON",L"적용",2823,490,654,115,34,WS_TABSTOP);ctl(h,L"BUTTON",L"닫기",2826,620,654,115,34,WS_TABSTOP);
   SetTimer(h,1,250,nullptr);return 0;
  }
  if(!self)return DefWindowProcW(h,m,a,b);
  try{
   if(m==WM_TIMER){self->updateRecordingEditor();return 0;}
   if(m==WM_COMMAND){int id=LOWORD(a);
    if(id==2801&&HIWORD(a)==CBN_SELCHANGE){captureChannel(h,self->recordingDraft_,self->recordingEditorKeys_,self->recordingSelection_);self->recordingSelection_=int(SendDlgItemMessageW(h,2801,CB_GETCURSEL,0,0));if(self->recordingSelection_>=0)channelInputs(h,self->recordingDraft_.channel(self->recordingEditorKeys_.at(size_t(self->recordingSelection_))));return 0;}
    if(HIWORD(a)==BN_CLICKED){
     if(id==2804)chooseColor(h,2803);else if(id==2806)chooseColor(h,2805);else if(id==2808)chooseColor(h,2807);else if(id==2829)chooseColor(h,2828);
     else if(id==2811){LOGFONTW font{};auto face=input(h,2809);wcsncpy_s(font.lfFaceName,face.c_str(),_TRUNCATE);font.lfHeight=-MulDiv((number(h,2810,0,72)?number(h,2810,0,72):24),int(toolDpi(h)),96);font.lfWeight=SendDlgItemMessageW(h,2812,BM_GETCHECK,0,0)==BST_CHECKED?FW_BOLD:FW_NORMAL;CHOOSEFONTW c{sizeof(c)};c.hwndOwner=h;c.lpLogFont=&font;c.Flags=CF_SCREENFONTS|CF_INITTOLOGFONTSTRUCT|CF_LIMITSIZE;c.nSizeMin=8;c.nSizeMax=72;if(ChooseFontW(&c)){put(h,2809,font.lfFaceName);number(h,2810,std::clamp(MulDiv(std::abs(font.lfHeight),96,int(toolDpi(h))),8,72));SendDlgItemMessageW(h,2812,BM_SETCHECK,font.lfWeight>=FW_SEMIBOLD?BST_CHECKED:BST_UNCHECKED,0);}}
     else if(id==2823)self->applyRecordingEditor();
     else if(id==2831){self->recordingDraft_.colorModeForAll(SendDlgItemMessageW(h,2831,BM_GETCHECK,0,0)==BST_CHECKED?1:0);SendDlgItemMessageW(h,2832,CB_SETCURSEL,0,0);}
     else if(id==2833){
      captureChannel(h,self->recordingDraft_,self->recordingEditorKeys_,self->recordingSelection_);
      if(self->recordingSelection_>=0){
       int mode=self->recordingDraft_.channel(self->recordingEditorKeys_[size_t(self->recordingSelection_)]).pitchColor;
       if(mode<0)mode=SendDlgItemMessageW(h,2831,BM_GETCHECK,0,0)==BST_CHECKED?1:0;
       self->recordingDraft_.colorModeForAll(mode);
       SendDlgItemMessageW(h,2831,BM_SETCHECK,mode?BST_CHECKED:BST_UNCHECKED,0);
       SendDlgItemMessageW(h,2832,CB_SETCURSEL,0,0);
      }
     }
     else if(id==2824){if(self->recordingSelection_>=0){self->recordingDraft_.channels.erase(self->recordingEditorKeys_.at(size_t(self->recordingSelection_)));channelInputs(h,{});}}
     else if(id==2825){self->recordingDraft_={};self->updateRecordingEditor(true);self->applyRecordingEditor();}
     else if(id==2835||id==2836){
      wchar_t file[32768]{};if(id==2836)wcscpy_s(file,L"Recording.nmsrecording");
      OPENFILENAMEW dialog{sizeof(dialog)};dialog.hwndOwner=h;dialog.lpstrFile=file;dialog.nMaxFile=32768;
      dialog.lpstrFilter=L"Recording appearance (*.nmsrecording;*.recording)\0*.nmsrecording;*.recording\0All files (*.*)\0*.*\0\0";
      dialog.lpstrDefExt=L"nmsrecording";dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(id==2836?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
      if(id==2836?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog)){
       if(id==2836){self->applyRecordingEditor();if(!self->recordingStyle_.save(file))throw std::runtime_error("Cannot save recording appearance file.");}
       else{
        const std::filesystem::path path(file);std::error_code ec;const auto bytes=std::filesystem::file_size(path,ec);
        if(ec||bytes>262144)throw std::runtime_error("Cannot read recording appearance file.");
        std::ifstream in(path,std::ios::binary);std::string header;std::getline(in,header);if(!header.empty()&&header.back()=='\r')header.pop_back();
        if(!in||header!="version=1")throw std::runtime_error("This is not a recording appearance file.");
        RecordingStyle imported;imported.load(path);self->recordingDraft_=std::move(imported);self->updateRecordingEditor(true);self->applyRecordingEditor();
       }
      }else if(CommDlgExtendedError())throw std::runtime_error("Cannot open the recording appearance file dialog.");
     }
     else if(id==2826)SendMessageW(h,WM_CLOSE,0,0);return 0;
    }
   }
  }catch(const std::exception&e){auto message=wide(e.what());MessageBoxW(h,message.c_str(),L"Nintendo Music Studio",MB_OK|MB_ICONWARNING);return 0;}
  if(m==WM_CLOSE){DestroyWindow(h);return 0;}
  if(m==WM_DESTROY){KillTimer(h,1);self->recordingEditor_=nullptr;self->recordingEditorKeys_.clear();return 0;}
  return DefWindowProcW(h,m,a,b);
 };
 if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)throw std::runtime_error("Cannot create recording customization window.");
 recordingEditor_=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_CONTROLPARENT,wc.lpszClassName,L"녹화뷰 꾸미기",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,780,590,hwnd_,nullptr,wc.hInstance,this);
 if(!recordingEditor_)throw std::runtime_error("Cannot open recording customization window.");
 updateRecordingEditor(true);localizeRecordingEditor();rememberUiTree(recordingEditor_);fitToolWindow(recordingEditor_,760,710);ShowWindow(recordingEditor_,desktop::automatedSession()?SW_SHOWNOACTIVATE:SW_SHOWNORMAL);
}
}
