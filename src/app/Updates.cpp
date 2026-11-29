#include "Updates.hpp"
#include <filesystem>
#include <string>
#include <thread>
#include <atomic>
namespace ngmv::updates {
static std::atomic<bool> checking{false};
static DWORD run(bool startup) {
 wchar_t buffer[32768];DWORD n=GetModuleFileNameW(nullptr,buffer,32768);if(!n||n>=32768)return 1;
 auto root=std::filesystem::path(buffer).parent_path(),helper=root/L"NMSMaintenance.exe";
 if(!std::filesystem::is_regular_file(helper))return 1;
 std::wstring command=L"\""+helper.wstring()+L"\" "+(startup?L"--startup":L"--check")+L" --install-dir \""+root.wstring()+L"\" --owner-pid "+std::to_wstring(GetCurrentProcessId());
 STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};if(!CreateProcessW(helper.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,root.c_str(),&si,&pi))return 1;
 CloseHandle(pi.hThread);WaitForSingleObject(pi.hProcess,INFINITE);DWORD code=0;GetExitCodeProcess(pi.hProcess,&code);CloseHandle(pi.hProcess);return code;
}
bool startup(){return run(true)==77;}
void manual(HWND owner){if(checking.exchange(true))return;std::thread([owner]{DWORD code=run(false);checking=false;if(IsWindow(owner)){if(code==77)PostMessageW(owner,WM_CLOSE,0,0);else if(code==1)MessageBoxW(owner,L"Cannot open the update checker. Please reinstall the application.",L"Nintendo Music Studio",MB_OK|MB_ICONINFORMATION);}}).detach();}
}
