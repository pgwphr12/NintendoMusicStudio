#pragma once
#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <dwmapi.h>
#include <algorithm>
#include <string>
#include <vector>
#include "ToolLayout.hpp"
namespace ngmv::tooltheme {
constexpr COLORREF background=RGB(12,18,28),surface=RGB(27,38,53),input=RGB(18,27,40),
    ink=RGB(225,233,245),muted=RGB(133,151,174),accent=RGB(99,218,193),border=RGB(48,67,87);
struct Resources {
 HBRUSH bg=CreateSolidBrush(background),field=CreateSolidBrush(input);
 ~Resources(){DeleteObject(bg);DeleteObject(field);}
};
inline Resources& resources(){static Resources r;return r;}
inline bool highContrast(){HIGHCONTRASTW h{sizeof(h)};return SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(h),&h,0)&&(h.dwFlags&HCF_HIGHCONTRASTON);}
inline void box(HDC dc,RECT r,COLORREF fill,COLORREF edge,int radius=7){
 auto brush=CreateSolidBrush(fill);auto pen=CreatePen(PS_SOLID,1,edge);auto b=SelectObject(dc,brush),p=SelectObject(dc,pen);
 RoundRect(dc,r.left,r.top,r.right,r.bottom,radius,radius);SelectObject(dc,p);SelectObject(dc,b);DeleteObject(pen);DeleteObject(brush);
}
inline void paintControl(HWND h,HDC dc){
 RECT r{};GetClientRect(h,&r);FillRect(dc,&r,resources().bg);int saved=SaveDC(dc);
 wchar_t cls[40]{};GetClassNameW(h,cls,40);const bool enabled=IsWindowEnabled(h)!=FALSE;
 if(!_wcsicmp(cls,L"ComboBox")){
  box(dc,r,input,GetFocus()==h?accent:border,5);int n=GetWindowTextLengthW(h);std::wstring text(size_t(n)+1,L'\0');GetWindowTextW(h,text.data(),n+1);text.resize(size_t(n));
  auto font=SendMessageW(h,WM_GETFONT,0,0);if(font)SelectObject(dc,reinterpret_cast<HFONT>(font));SetBkMode(dc,TRANSPARENT);SetTextColor(dc,enabled?ink:muted);RECT label=r;label.left+=8;label.right-=26;DrawTextW(dc,text.c_str(),int(text.size()),&label,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
  auto pen=CreatePen(PS_SOLID,1,enabled?accent:muted);auto old=SelectObject(dc,pen);int x=r.right-15,y=(r.top+r.bottom)/2;MoveToEx(dc,x-4,y-2,nullptr);LineTo(dc,x,y+2);LineTo(dc,x+4,y-2);SelectObject(dc,old);DeleteObject(pen);
 }else if(!_wcsicmp(cls,TRACKBAR_CLASSW)){
  RECT channel{},thumb{};SendMessageW(h,TBM_GETCHANNELRECT,0,reinterpret_cast<LPARAM>(&channel));SendMessageW(h,TBM_GETTHUMBRECT,0,reinterpret_cast<LPARAM>(&thumb));
  bool vertical=(GetWindowLongPtrW(h,GWL_STYLE)&TBS_VERT)!=0;
  // The native channel/thumbnail rectangles preserve the control's hit testing.
  if(vertical){int x=(thumb.left+thumb.right)/2;channel={x-2,thumb.bottom-(thumb.bottom-thumb.top)/2,x+3,channel.right};
   if(channel.bottom<channel.top)std::swap(channel.top,channel.bottom);
   RECT full{x-2,8,x+3,r.bottom-8};box(dc,full,border,border,4);RECT active{x-2,(thumb.top+thumb.bottom)/2,x+3,r.bottom-8};box(dc,active,accent,accent,4);
  }else{int y=(thumb.top+thumb.bottom)/2;RECT full{channel.left,y-2,channel.right,y+3};box(dc,full,border,border,4);RECT active{channel.left,y-2,(thumb.left+thumb.right)/2,y+3};box(dc,active,accent,accent,4);}
  box(dc,thumb,enabled?accent:muted,enabled?accent:muted,10);
 }else{
  auto style=GetWindowLongPtrW(h,GWL_STYLE)&BS_TYPEMASK;
  const bool toggle=style==BS_CHECKBOX||style==BS_AUTOCHECKBOX||style==BS_3STATE||style==BS_AUTO3STATE||style==BS_RADIOBUTTON||style==BS_AUTORADIOBUTTON;
  const bool checked=SendMessageW(h,BM_GETCHECK,0,0)!=BST_UNCHECKED;
  const bool hot=GetPropW(h,L"NMSThemeHot")!=nullptr;
  const bool down=(SendMessageW(h,BM_GETSTATE,0,0)&BST_PUSHED)!=0;
  int n=GetWindowTextLengthW(h);std::wstring text(size_t(n)+1,L'\0');GetWindowTextW(h,text.data(),n+1);text.resize(size_t(n));
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,enabled?ink:muted);auto font=SendMessageW(h,WM_GETFONT,0,0);if(font)SelectObject(dc,reinterpret_cast<HFONT>(font));
  RECT label=r;
  if(toggle){
   int size=std::min(16,int(r.bottom-r.top-4));RECT check{3,(r.bottom-size)/2,3+size,(r.bottom+size)/2};box(dc,check,checked?accent:input,hot?accent:border,4);
   if(checked){auto pen=CreatePen(PS_SOLID,2,background);auto old=SelectObject(dc,pen);MoveToEx(dc,check.left+3,check.top+size/2,nullptr);LineTo(dc,check.left+size/2-1,check.bottom-4);LineTo(dc,check.right-3,check.top+4);SelectObject(dc,old);DeleteObject(pen);}
   label.left=check.right+8;
  }else{box(dc,r,down?RGB(35,83,83):hot?RGB(36,57,72):surface,hot?accent:border);label.left+=7;label.right-=7;}
  DrawTextW(dc,text.c_str(),int(text.size()),&label,DT_SINGLELINE|DT_VCENTER|(toggle?DT_LEFT:DT_CENTER)|DT_END_ELLIPSIS);
  if(GetFocus()==h){RECT focus=r;InflateRect(&focus,-3,-3);DrawFocusRect(dc,&focus);}
 }
 RestoreDC(dc,saved);
}
inline LRESULT CALLBACK childProc(HWND h,UINT m,WPARAM a,LPARAM b,UINT_PTR id,DWORD_PTR){
 if(m==WM_CTLCOLORLISTBOX||m==WM_CTLCOLOREDIT){auto dc=reinterpret_cast<HDC>(a);SetTextColor(dc,ink);SetBkColor(dc,input);return reinterpret_cast<LRESULT>(resources().field);}
 if(m==WM_PAINT){PAINTSTRUCT p{};auto dc=BeginPaint(h,&p);paintControl(h,dc);EndPaint(h,&p);return 0;}
 if(m==WM_PRINT||m==WM_PRINTCLIENT){paintControl(h,reinterpret_cast<HDC>(a));return 0;}
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_MOUSEMOVE&&!GetPropW(h,L"NMSThemeHot")){SetPropW(h,L"NMSThemeHot",reinterpret_cast<HANDLE>(1));TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,h,0};TrackMouseEvent(&t);InvalidateRect(h,nullptr,FALSE);}
 if(m==WM_MOUSELEAVE){RemovePropW(h,L"NMSThemeHot");InvalidateRect(h,nullptr,FALSE);}
 if(m==WM_NCDESTROY){RemovePropW(h,L"NMSThemeHot");RemoveWindowSubclass(h,childProc,id);}
 auto result=DefSubclassProc(h,m,a,b);
 if(m==BM_SETCHECK||m==BM_SETSTATE||m==CB_SETCURSEL||m==CB_SHOWDROPDOWN||m==WM_ENABLE||m==WM_SETFOCUS||m==WM_KILLFOCUS||m==WM_LBUTTONUP||m==WM_KEYUP||m==TBM_SETPOS)InvalidateRect(h,nullptr,FALSE);
 return result;
}
struct MenuItem{std::wstring text;bool disabled=false,checked=false,separator=false;HFONT font=nullptr;UINT dpi=96;};
inline thread_local const std::vector<MenuItem>* activeMenu=nullptr;
inline const MenuItem* item(ULONG_PTR data){if(activeMenu)for(const auto& e:*activeMenu)if(data==reinterpret_cast<ULONG_PTR>(&e))return &e;return nullptr;}
inline LRESULT CALLBACK parentProc(HWND h,UINT m,WPARAM a,LPARAM b,UINT_PTR id,DWORD_PTR themed){
 if(themed&&m==WM_DRAWITEM){auto info=reinterpret_cast<DRAWITEMSTRUCT*>(b);if(info&&info->CtlType==ODT_LISTBOX){
  int saved=SaveDC(info->hDC);FillRect(info->hDC,&info->rcItem,resources().field);
  if(info->itemID!=UINT(-1)){auto length=SendMessageW(info->hwndItem,LB_GETTEXTLEN,info->itemID,0);if(length>=0&&length<32768){std::wstring text(size_t(length)+1,L'\0');SendMessageW(info->hwndItem,LB_GETTEXT,info->itemID,reinterpret_cast<LPARAM>(text.data()));text.resize(size_t(length));
   if(info->itemState&ODS_SELECTED){auto brush=CreateSolidBrush(surface);FillRect(info->hDC,&info->rcItem,brush);DeleteObject(brush);RECT mark=info->rcItem;mark.right=mark.left+3;brush=CreateSolidBrush(accent);FillRect(info->hDC,&mark,brush);DeleteObject(brush);}
   IntersectClipRect(info->hDC,info->rcItem.left,info->rcItem.top,info->rcItem.right,info->rcItem.bottom);auto font=SendMessageW(info->hwndItem,WM_GETFONT,0,0);if(font)SelectObject(info->hDC,reinterpret_cast<HFONT>(font));SetBkMode(info->hDC,TRANSPARENT);SetTextColor(info->hDC,ink);RECT label=info->rcItem;label.left+=12-GetScrollPos(info->hwndItem,SB_HORZ);DrawTextW(info->hDC,text.c_str(),int(text.size()),&label,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
  }}RestoreDC(info->hDC,saved);return TRUE;
 }}
 if(m==WM_MEASUREITEM){auto info=reinterpret_cast<MEASUREITEMSTRUCT*>(b);if(info&&info->CtlType==ODT_MENU)if(auto entry=item(info->itemData)){
  auto dc=GetDC(h);auto font=SelectObject(dc,entry->font?entry->font:GetStockObject(DEFAULT_GUI_FONT));SIZE extent{};GetTextExtentPoint32W(dc,entry->text.c_str(),int(entry->text.size()),&extent);SelectObject(dc,font);ReleaseDC(h,dc);
  info->itemWidth=std::min<LONG>(MulDiv(760,entry->dpi,96),extent.cx+MulDiv(60,entry->dpi,96));info->itemHeight=MulDiv(entry->separator?9:36,entry->dpi,96);return TRUE;
 }}
 if(m==WM_DRAWITEM){auto info=reinterpret_cast<DRAWITEMSTRUCT*>(b);if(info&&info->CtlType==ODT_MENU)if(auto entry=item(info->itemData)){
  int saved=SaveDC(info->hDC);RECT r=info->rcItem;FillRect(info->hDC,&r,resources().bg);
  if(entry->separator){RECT line{r.left+12,(r.top+r.bottom)/2,r.right-12,(r.top+r.bottom)/2+1};auto brush=CreateSolidBrush(border);FillRect(info->hDC,&line,brush);DeleteObject(brush);}
  else{if(info->itemState&ODS_SELECTED)box(info->hDC,r,surface,border);SetBkMode(info->hDC,TRANSPARENT);SetTextColor(info->hDC,entry->disabled?muted:ink);SelectObject(info->hDC,entry->font?entry->font:GetStockObject(DEFAULT_GUI_FONT));RECT text=r;text.left+=MulDiv(34,entry->dpi,96);text.right-=12;DrawTextW(info->hDC,entry->text.c_str(),int(entry->text.size()),&text,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);if(entry->checked){RECT tick=r;tick.left+=10;tick.right=tick.left+20;SetTextColor(info->hDC,accent);DrawTextW(info->hDC,L"✓",1,&tick,DT_SINGLELINE|DT_VCENTER);}}
  RestoreDC(info->hDC,saved);return TRUE;
 }}
 if(themed){
  if(m==WM_ERASEBKGND){RECT r{};GetClientRect(h,&r);FillRect(reinterpret_cast<HDC>(a),&r,resources().bg);return 1;}
  if(m==WM_CTLCOLORSTATIC||m==WM_CTLCOLORBTN||m==WM_CTLCOLOREDIT||m==WM_CTLCOLORLISTBOX){
   auto dc=reinterpret_cast<HDC>(a);bool field=m==WM_CTLCOLOREDIT||m==WM_CTLCOLORLISTBOX;
   SetTextColor(dc,IsWindowEnabled(reinterpret_cast<HWND>(b))?ink:muted);SetBkColor(dc,field?input:background);return reinterpret_cast<LRESULT>(field?resources().field:resources().bg);
  }
 }
 if(m==WM_NCDESTROY)RemoveWindowSubclass(h,parentProc,id);
 return DefSubclassProc(h,m,a,b);
}
inline void apply(HWND h){
 if(!h||highContrast())return;SetWindowSubclass(h,parentProc,0x4e4d5354,1);
 BOOL dark=TRUE;DwmSetWindowAttribute(h,20,&dark,sizeof(dark));DwmSetWindowAttribute(h,19,&dark,sizeof(dark));
 auto icon=LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(101));if(icon){SendMessageW(h,WM_SETICON,ICON_SMALL,reinterpret_cast<LPARAM>(icon));SendMessageW(h,WM_SETICON,ICON_BIG,reinterpret_cast<LPARAM>(icon));}
 EnumChildWindows(h,[](HWND c,LPARAM)->BOOL{wchar_t cls[40]{};GetClassNameW(c,cls,40);SetWindowTheme(c,L"DarkMode_Explorer",nullptr);
  if(!_wcsicmp(cls,L"Button")||!_wcsicmp(cls,L"ComboBox")||!_wcsicmp(cls,TRACKBAR_CLASSW))SetWindowSubclass(c,childProc,0x4e4d5354,0);
  return TRUE;},0);
 RedrawWindow(h,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}
inline UINT popup(HMENU menu,UINT flags,int x,int y,int reserved,HWND owner,const RECT* rect){
 if(highContrast())return TrackPopupMenu(menu,flags,x,y,reserved,owner,rect);
 SetWindowSubclass(owner,parentProc,0x4e4d5350,0);std::vector<MenuItem> rows;int count=GetMenuItemCount(menu);rows.reserve(size_t(std::max(0,count)));
 HFONT font=reinterpret_cast<HFONT>(SendMessageW(owner,WM_GETFONT,0,0));
 for(int i=0;i<count;++i){MENUITEMINFOW m{sizeof(m)};wchar_t text[4096]{};m.fMask=MIIM_STRING|MIIM_STATE|MIIM_FTYPE;m.dwTypeData=text;m.cch=4096;GetMenuItemInfoW(menu,UINT(i),TRUE,&m);rows.push_back({text,(m.fState&MFS_DISABLED)!=0,(m.fState&MFS_CHECKED)!=0,(m.fType&MFT_SEPARATOR)!=0,font,toolDpi(owner)});}
 for(int i=0;i<count;++i){MENUITEMINFOW m{sizeof(m)};m.fMask=MIIM_FTYPE|MIIM_DATA;m.fType=MFT_OWNERDRAW|(rows[size_t(i)].separator?MFT_SEPARATOR:0);m.dwItemData=reinterpret_cast<ULONG_PTR>(&rows[size_t(i)]);SetMenuItemInfoW(menu,UINT(i),TRUE,&m);}
 MENUINFO info{sizeof(info)};info.fMask=MIM_BACKGROUND;info.hbrBack=resources().bg;SetMenuInfo(menu,&info);
 auto previous=activeMenu;activeMenu=&rows;auto result=TrackPopupMenu(menu,flags,x,y,reserved,owner,rect);activeMenu=previous;return result;
}
}
