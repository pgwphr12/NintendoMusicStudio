Unicode true
!include "MUI2.nsh"
!include "FileFunc.nsh"
Name "Nintendo Music Studio 1.6.4b"
OutFile "${OUTPUT}"
InstallDir "$LOCALAPPDATA\Programs\Nintendo Music Studio"
InstallDirRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\NintendoMusicStudio" "InstallLocation"
RequestExecutionLevel user
SetCompressor /SOLID lzma
BrandingText "Nintendo Music Studio"
VIProductVersion "1.6.4.1"
VIAddVersionKey "ProductName" "Nintendo Music Studio"
VIAddVersionKey "FileDescription" "Nintendo Music Studio 1.6.4b Setup"
VIAddVersionKey "FileVersion" "1.6.4b"
VIAddVersionKey "LegalCopyright" "Nintendo Music Studio contributors"
!define MUI_ICON "${APPICON}"
!define MUI_UNICON "${APPICON}"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\NintendoMusicStudio.exe"
!define MUI_FINISHPAGE_RUN_TEXT "$(FinishRun)"
!define MUI_FINISHPAGE_SHOWREADME
!define MUI_FINISHPAGE_SHOWREADME_TEXT "$(FinishDesktop)"
!define MUI_FINISHPAGE_SHOWREADME_FUNCTION CreateDesktopShortcut
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${LICENSEFILE}"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_WELCOME
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Korean"
LangString FinishRun ${LANG_ENGLISH} "Launch Nintendo Music Studio"
LangString FinishRun ${LANG_KOREAN} "Nintendo Music Studio 실행"
LangString FinishDesktop ${LANG_ENGLISH} "Create a desktop shortcut"
LangString FinishDesktop ${LANG_KOREAN} "바탕 화면에 바로가기 만들기"
Var ParentPID
Function CreateDesktopShortcut
  ClearErrors
  ExecWait '"$INSTDIR\NMSMaintenance.exe" --desktop --install-dir "$INSTDIR"' $0
  IfErrors desktopfailed
  IntCmp $0 0 desktopdone
 desktopfailed:
  MessageBox MB_ICONEXCLAMATION "Could not create the desktop shortcut."
 desktopdone:
FunctionEnd
Function .onInit
  System::Call 'kernel32::GetUserDefaultUILanguage()i.r0'
  StrCmp $0 1042 0 +2
    StrCpy $LANGUAGE ${LANG_KOREAN}
  ${GetParameters} $0
  ClearErrors
  ${GetOptions} $0 "--install-dir " $1
  IfErrors +2
    StrCpy $INSTDIR $1
  ClearErrors
  ${GetOptions} $0 "--wait-pid " $ParentPID
  IfErrors waited
  InitPluginsDir
  SetOutPath "$PLUGINSDIR\wait"
  File /oname=NMSMaintenance.exe "${RUNTIME}\NMSMaintenance.exe"
  ExecWait '"$PLUGINSDIR\wait\NMSMaintenance.exe" --wait-only --install-dir "$INSTDIR" --wait-pid $ParentPID' $0
  IntCmp $0 0 waited
    Abort
 waited:
FunctionEnd
Section "Nintendo Music Studio" SEC_MAIN
!ifdef NMS_FINISH_TEST
  Return
!endif
  InitPluginsDir
  SetOutPath "$PLUGINSDIR\payload"
  File /r "${RUNTIME}\*"
  DetailPrint "Installing Nintendo Music Studio..."
  ClearErrors
  ExecWait '"$PLUGINSDIR\payload\NMSMaintenance.exe" --apply --install-dir "$INSTDIR" --payload-dir "$PLUGINSDIR\payload"' $0
  IfErrors instfailed
  IntCmp $0 0 installed
 instfailed:
    MessageBox MB_ICONSTOP "Installation failed. Previous files were restored where possible."
    Abort
 installed:
  SetOutPath "$INSTDIR"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\NintendoMusicStudio" "UninstallString" '"$INSTDIR\Uninstall.exe"'
SectionEnd
Section "Uninstall"
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  ClearErrors
  CopyFiles /SILENT "$INSTDIR\NMSMaintenance.exe" "$PLUGINSDIR\NMSMaintenance.exe"
  IfErrors failed
  ExecWait '"$PLUGINSDIR\NMSMaintenance.exe" --remove-quiet --install-dir "$INSTDIR"' $0
  IntCmp $0 0 removed
 failed:
  MessageBox MB_ICONSTOP "Uninstall failed. Close Nintendo Music Studio and try again."
  Abort
 removed:
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
SectionEnd
