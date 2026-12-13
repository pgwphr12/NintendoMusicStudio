#include "Window.hpp"
#include "ToolLayout.hpp"
#include "ToolTheme.hpp"
#include "UiLanguage.hpp"
#include "app/WindowsIntegration.hpp"
#include <commctrl.h>
#include <cwctype>
#include <stdexcept>
namespace ngmv {
std::wstring wide(const std::string&);
void Window::updateTrackPicker(bool force){
 if(!tracksWindow_||changing_)return;
 auto list=GetDlgItem(tracksWindow_,2901);
 const auto key=file_.wstring()+L"|"+std::to_wstring(playlist_.files.size())+L"|"+std::to_wstring(player_.tracks().size())+L"|"+std::to_wstring(uiEnglish());
 if(!force&&key==tracksCache_)return;
 tracksCache_=key;wchar_t query[256]{};GetDlgItemTextW(tracksWindow_,2900,query,256);std::wstring needle=query;
 auto lower=[](std::wstring s){for(auto&c:s)c=wchar_t(std::towlower(c));return s;};needle=lower(needle);
 const bool folder=playlist_.active();size_t count=folder?playlist_.files.size():player_.tracks().size();
 SendMessageW(list,WM_SETREDRAW,FALSE,0);SendMessageW(list,LB_RESETCONTENT,0,0);int current=-1,extent=0;
 auto measure=GetDC(list);auto font=SelectObject(measure,reinterpret_cast<HFONT>(SendMessageW(list,WM_GETFONT,0,0)));
 for(size_t i=0;i<count;++i){
  std::wstring title=folder?playlist_.files[i].filename().wstring():wide(player_.tracks()[i].title);
  if(title.empty())title=L"Track "+std::to_wstring(i+1);
  title=std::to_wstring(i+1)+L"   "+title;
  if(!needle.empty()&&lower(title).find(needle)==std::wstring::npos)continue;
  auto row=SendMessageW(list,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(title.c_str()));
  if(row==LB_ERR||row==LB_ERRSPACE)continue;
  SendMessageW(list,LB_SETITEMDATA,row,LPARAM(i));if(i==(folder?playlist_.current:size_t(std::max(0,player_.track()))))current=int(row);
  SIZE size{};GetTextExtentPoint32W(measure,title.c_str(),int(title.size()),&size);extent=std::max(extent,int(size.cx)+28);
 }
 SelectObject(measure,font);ReleaseDC(list,measure);
 const int shown=int(SendMessageW(list,LB_GETCOUNT,0,0));if(shown)SendMessageW(list,LB_SETCURSEL,current<0?0:current,0);
 SendMessageW(list,LB_SETHORIZONTALEXTENT,extent,0);SendMessageW(list,WM_SETREDRAW,TRUE,0);InvalidateRect(list,nullptr,TRUE);
 setUiText(GetDlgItem(tracksWindow_,2902),(std::to_wstring(shown)+L" / "+std::to_wstring(count)+ (uiEnglish()?L" tracks — double-click or Enter to play":L"곡 — 더블클릭 또는 Enter로 재생")).c_str());
 EnableWindow(GetDlgItem(tracksWindow_,IDOK),shown>0);
}
void Window::chooseTrackPicker(){
 if(changing_||!tracksWindow_)return;auto list=GetDlgItem(tracksWindow_,2901);auto row=SendMessageW(list,LB_GETCURSEL,0,0);if(row==LB_ERR)return;
 auto index=SendMessageW(list,LB_GETITEMDATA,row,0);if(index<0)return;
 if(playlist_.active()){if(size_t(index)<playlist_.files.size())selectFolder(size_t(index),true);}
 else if(size_t(index)<player_.tracks().size()){
  player_.select(int(index));resetSpectrum();otherWaveforms_.clear();waveformTrackers_.clear();corrscopeScales_.clear();if(corrscopeWorker_)corrscopeWorker_->reset();waveformTransitions_.clear();waveformPaintTime_={};waveformTail_.clear();refreshHiddenChannels();loadChannelWaveformZooms();player_.play();
 }
 updateTrackPicker(true);InvalidateRect(hwnd_,nullptr,FALSE);
}
void Window::tracksMenu(){
 if(changing_||(!playlist_.active()&&player_.tracks().empty()))return;
 if(tracksWindow_&&IsWindow(tracksWindow_)){updateTrackPicker(true);placeToolVisible(tracksWindow_);ShowWindow(tracksWindow_,desktop::automatedSession()?SW_SHOWNOACTIVATE:SW_SHOWNORMAL);return;}
 WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"NintendoMusicStudioTracks";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_BTNFACE+1);
 wc.lpfnWndProc=[](HWND h,UINT m,WPARAM a,LPARAM b)->LRESULT{
  auto self=reinterpret_cast<Window*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(m==WM_NCCREATE){self=static_cast<Window*>(reinterpret_cast<CREATESTRUCTW*>(b)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));}
  if(m==WM_CREATE){
   auto control=[&](const wchar_t* cls,const wchar_t* text,int id,DWORD style,int x,int y,int w,int height){auto c=CreateWindowExW(0,cls,text,WS_CHILD|WS_VISIBLE|style,x,y,w,height,h,reinterpret_cast<HMENU>(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);setUiText(c,text);return c;};
   control(L"EDIT",L"",2900,WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP,16,16,588,30);
   control(L"LISTBOX",L"",2901,WS_BORDER|WS_VSCROLL|WS_HSCROLL|WS_TABSTOP|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|LBS_DISABLENOSCROLL|(tooltheme::highContrast()?0:LBS_OWNERDRAWFIXED|LBS_HASSTRINGS),16,60,588,418);
   control(L"STATIC",L"",2902,0,16,490,588,26);
   control(L"BUTTON",L"선택한 곡 재생",IDOK,WS_TABSTOP|BS_DEFPUSHBUTTON,16,530,230,34);
   control(L"BUTTON",L"닫기",IDCANCEL,WS_TABSTOP,484,530,120,34);SetTimer(h,1,250,nullptr);return 0;
  }
  if(!self)return DefWindowProcW(h,m,a,b);
  if(m==WM_TIMER){self->updateTrackPicker();return 0;}
  if(m==WM_MOUSEWHEEL){SendMessageW(GetDlgItem(h,2901),m,a,b);return 0;}
  if(m==WM_COMMAND){if(LOWORD(a)==2900&&HIWORD(a)==EN_CHANGE){self->updateTrackPicker(true);return 0;}if(LOWORD(a)==IDOK||(LOWORD(a)==2901&&HIWORD(a)==LBN_DBLCLK)){self->chooseTrackPicker();return 0;}if(LOWORD(a)==IDCANCEL){ShowWindow(h,SW_HIDE);return 0;}}
  if(m==WM_CLOSE){ShowWindow(h,SW_HIDE);return 0;}
  if(m==WM_DESTROY){KillTimer(h,1);self->tracksWindow_=nullptr;self->tracksCache_.clear();return 0;}
  return DefWindowProcW(h,m,a,b);
 };
 if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)throw std::runtime_error("Cannot create track picker.");
 tracksWindow_=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_CONTROLPARENT,wc.lpszClassName,translateUi(L"트랙 선택").c_str(),WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,640,620,hwnd_,nullptr,wc.hInstance,this);
 if(!tracksWindow_)throw std::runtime_error("Cannot open track picker.");fitToolWindow(tracksWindow_,620,584);rememberUiTree(tracksWindow_);SendDlgItemMessageW(tracksWindow_,2901,LB_SETITEMHEIGHT,0,MulDiv(28,toolDpi(tracksWindow_),96));SendDlgItemMessageW(tracksWindow_,2900,EM_SETCUEBANNER,TRUE,reinterpret_cast<LPARAM>(translateUi(L"번호 또는 이름으로 검색").c_str()));updateTrackPicker(true);ShowWindow(tracksWindow_,desktop::automatedSession()?SW_SHOWNOACTIVATE:SW_SHOWNORMAL);
}
}
