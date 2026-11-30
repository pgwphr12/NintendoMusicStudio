Unicode true
!include "MUI2.nsh"
!include "FileFunc.nsh"
!include "nsDialogs.nsh"
!include "LogicLib.nsh"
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
Page custom FileTypesCreate FileTypesLeave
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
LangString TypesTitle ${LANG_ENGLISH} "Supported file registration"
LangString TypesTitle ${LANG_KOREAN} "지원 확장자 등록"
LangString TypesSub ${LANG_ENGLISH} "Choose which file types to register for Nintendo Music Studio."
LangString TypesSub ${LANG_KOREAN} "Nintendo Music Studio에 등록할 확장자를 선택하세요."
LangString TypesEnable ${LANG_ENGLISH} "Register selected file types"
LangString TypesEnable ${LANG_KOREAN} "선택한 확장자 등록하기"
LangString TypesHelp ${LANG_ENGLISH} "Adds Open with / Default apps candidates. Your current default apps are kept. Clear the option to skip registration."
LangString TypesHelp ${LANG_KOREAN} "연결 프로그램·기본 앱 후보로 등록합니다. 기존 기본 앱은 유지됩니다. 등록하지 않으려면 체크를 해제하세요."
Var TypesDialog
Var TypesEnableControl
Var TypesEnabled
Var FileTypesArgs
Var ParentPID
Var TypeControl0
Var TypeState0
Var TypeControl1
Var TypeState1
Var TypeControl2
Var TypeState2
Var TypeControl3
Var TypeState3
Var TypeControl4
Var TypeState4
Var TypeControl5
Var TypeState5
Var TypeControl6
Var TypeState6
Var TypeControl7
Var TypeState7
Var TypeControl8
Var TypeState8
Var TypeControl9
Var TypeState9
Var TypeControl10
Var TypeState10
Var TypeControl11
Var TypeState11
Var TypeControl12
Var TypeState12
Var TypeControl13
Var TypeState13
Var TypeControl14
Var TypeState14
Var TypeControl15
Var TypeState15
Var TypeControl16
Var TypeState16
Var TypeControl17
Var TypeState17
Var TypeControl18
Var TypeState18
Var TypeControl19
Var TypeState19
Var TypeControl20
Var TypeState20
Var TypeControl21
Var TypeState21
Var TypeControl22
Var TypeState22
Var TypeControl23
Var TypeState23
Var TypeControl24
Var TypeState24
Function FileTypesCreate
  !insertmacro MUI_HEADER_TEXT "$(TypesTitle)" "$(TypesSub)"
  nsDialogs::Create 1018
  Pop $TypesDialog
  ${If} $TypesDialog == error
    Abort
  ${EndIf}
  ${NSD_CreateCheckbox} 0 0 100% 14u "$(TypesEnable)"
  Pop $TypesEnableControl
  ${NSD_SetState} $TypesEnableControl $TypesEnabled
  ${NSD_OnClick} $TypesEnableControl FileTypesToggleClicked
  ${NSD_CreateLabel} 0 20u 100% 30u "$(TypesHelp)"
  Pop $0
  ${NSD_CreateCheckbox} 0u 44u 59u 16u ".nsf"
  Pop $TypeControl0
  ${NSD_SetState} $TypeControl0 $TypeState0
  ${NSD_OnClick} $TypeControl0 FileTypesChanged
  ${NSD_CreateCheckbox} 60u 44u 59u 16u ".nsfe"
  Pop $TypeControl1
  ${NSD_SetState} $TypeControl1 $TypeState1
  ${NSD_OnClick} $TypeControl1 FileTypesChanged
  ${NSD_CreateCheckbox} 120u 44u 59u 16u ".spc"
  Pop $TypeControl2
  ${NSD_SetState} $TypeControl2 $TypeState2
  ${NSD_OnClick} $TypeControl2 FileTypesChanged
  ${NSD_CreateCheckbox} 180u 44u 59u 16u ".gbs"
  Pop $TypeControl3
  ${NSD_SetState} $TypeControl3 $TypeState3
  ${NSD_OnClick} $TypeControl3 FileTypesChanged
  ${NSD_CreateCheckbox} 240u 44u 59u 16u ".gsf"
  Pop $TypeControl4
  ${NSD_SetState} $TypeControl4 $TypeState4
  ${NSD_OnClick} $TypeControl4 FileTypesChanged
  ${NSD_CreateCheckbox} 0u 60u 59u 16u ".minigsf"
  Pop $TypeControl5
  ${NSD_SetState} $TypeControl5 $TypeState5
  ${NSD_OnClick} $TypeControl5 FileTypesChanged
  ${NSD_CreateCheckbox} 60u 60u 59u 16u ".2sf"
  Pop $TypeControl6
  ${NSD_SetState} $TypeControl6 $TypeState6
  ${NSD_OnClick} $TypeControl6 FileTypesChanged
  ${NSD_CreateCheckbox} 120u 60u 59u 16u ".mini2sf"
  Pop $TypeControl7
  ${NSD_SetState} $TypeControl7 $TypeState7
  ${NSD_OnClick} $TypeControl7 FileTypesChanged
  ${NSD_CreateCheckbox} 180u 60u 59u 16u ".usf"
  Pop $TypeControl8
  ${NSD_SetState} $TypeControl8 $TypeState8
  ${NSD_OnClick} $TypeControl8 FileTypesChanged
  ${NSD_CreateCheckbox} 240u 60u 59u 16u ".miniusf"
  Pop $TypeControl9
  ${NSD_SetState} $TypeControl9 $TypeState9
  ${NSD_OnClick} $TypeControl9 FileTypesChanged
  ${NSD_CreateCheckbox} 0u 76u 59u 16u ".bcstm"
  Pop $TypeControl10
  ${NSD_SetState} $TypeControl10 $TypeState10
  ${NSD_OnClick} $TypeControl10 FileTypesChanged
  ${NSD_CreateCheckbox} 60u 76u 59u 16u ".bcwav"
  Pop $TypeControl11
  ${NSD_SetState} $TypeControl11 $TypeState11
  ${NSD_OnClick} $TypeControl11 FileTypesChanged
  ${NSD_CreateCheckbox} 120u 76u 59u 16u ".brstm"
  Pop $TypeControl12
  ${NSD_SetState} $TypeControl12 $TypeState12
  ${NSD_OnClick} $TypeControl12 FileTypesChanged
  ${NSD_CreateCheckbox} 180u 76u 59u 16u ".bns"
  Pop $TypeControl13
  ${NSD_SetState} $TypeControl13 $TypeState13
  ${NSD_OnClick} $TypeControl13 FileTypesChanged
  ${NSD_CreateCheckbox} 240u 76u 59u 16u ".adx"
  Pop $TypeControl14
  ${NSD_SetState} $TypeControl14 $TypeState14
  ${NSD_OnClick} $TypeControl14 FileTypesChanged
  ${NSD_CreateCheckbox} 0u 92u 59u 16u ".vgm"
  Pop $TypeControl15
  ${NSD_SetState} $TypeControl15 $TypeState15
  ${NSD_OnClick} $TypeControl15 FileTypesChanged
  ${NSD_CreateCheckbox} 60u 92u 59u 16u ".vgz"
  Pop $TypeControl16
  ${NSD_SetState} $TypeControl16 $TypeState16
  ${NSD_OnClick} $TypeControl16 FileTypesChanged
  ${NSD_CreateCheckbox} 120u 92u 59u 16u ".mp3"
  Pop $TypeControl17
  ${NSD_SetState} $TypeControl17 $TypeState17
  ${NSD_OnClick} $TypeControl17 FileTypesChanged
  ${NSD_CreateCheckbox} 180u 92u 59u 16u ".wav"
  Pop $TypeControl18
  ${NSD_SetState} $TypeControl18 $TypeState18
  ${NSD_OnClick} $TypeControl18 FileTypesChanged
  ${NSD_CreateCheckbox} 240u 92u 59u 16u ".ogg"
  Pop $TypeControl19
  ${NSD_SetState} $TypeControl19 $TypeState19
  ${NSD_OnClick} $TypeControl19 FileTypesChanged
  ${NSD_CreateCheckbox} 0u 108u 59u 16u ".flac"
  Pop $TypeControl20
  ${NSD_SetState} $TypeControl20 $TypeState20
  ${NSD_OnClick} $TypeControl20 FileTypesChanged
  ${NSD_CreateCheckbox} 60u 108u 59u 16u ".mid"
  Pop $TypeControl21
  ${NSD_SetState} $TypeControl21 $TypeState21
  ${NSD_OnClick} $TypeControl21 FileTypesChanged
  ${NSD_CreateCheckbox} 120u 108u 59u 16u ".midi"
  Pop $TypeControl22
  ${NSD_SetState} $TypeControl22 $TypeState22
  ${NSD_OnClick} $TypeControl22 FileTypesChanged
  ${NSD_CreateCheckbox} 180u 108u 59u 16u ".gba"
  Pop $TypeControl23
  ${NSD_SetState} $TypeControl23 $TypeState23
  ${NSD_OnClick} $TypeControl23 FileTypesChanged
  ${NSD_CreateCheckbox} 240u 108u 59u 16u ".nes"
  Pop $TypeControl24
  ${NSD_SetState} $TypeControl24 $TypeState24
  ${NSD_OnClick} $TypeControl24 FileTypesChanged
  Call FileTypesToggle
  nsDialogs::Show
FunctionEnd
Function FileTypesToggleClicked
  Pop $0
  Call FileTypesToggle
FunctionEnd
Function FileTypesToggle
  ${NSD_GetState} $TypesEnableControl $TypesEnabled
  EnableWindow $TypeControl0 $TypesEnabled
  EnableWindow $TypeControl1 $TypesEnabled
  EnableWindow $TypeControl2 $TypesEnabled
  EnableWindow $TypeControl3 $TypesEnabled
  EnableWindow $TypeControl4 $TypesEnabled
  EnableWindow $TypeControl5 $TypesEnabled
  EnableWindow $TypeControl6 $TypesEnabled
  EnableWindow $TypeControl7 $TypesEnabled
  EnableWindow $TypeControl8 $TypesEnabled
  EnableWindow $TypeControl9 $TypesEnabled
  EnableWindow $TypeControl10 $TypesEnabled
  EnableWindow $TypeControl11 $TypesEnabled
  EnableWindow $TypeControl12 $TypesEnabled
  EnableWindow $TypeControl13 $TypesEnabled
  EnableWindow $TypeControl14 $TypesEnabled
  EnableWindow $TypeControl15 $TypesEnabled
  EnableWindow $TypeControl16 $TypesEnabled
  EnableWindow $TypeControl17 $TypesEnabled
  EnableWindow $TypeControl18 $TypesEnabled
  EnableWindow $TypeControl19 $TypesEnabled
  EnableWindow $TypeControl20 $TypesEnabled
  EnableWindow $TypeControl21 $TypesEnabled
  EnableWindow $TypeControl22 $TypesEnabled
  EnableWindow $TypeControl23 $TypesEnabled
  EnableWindow $TypeControl24 $TypesEnabled
FunctionEnd
Function FileTypesChanged
  Pop $0
  ${NSD_GetState} $TypeControl0 $TypeState0
  ${NSD_GetState} $TypeControl1 $TypeState1
  ${NSD_GetState} $TypeControl2 $TypeState2
  ${NSD_GetState} $TypeControl3 $TypeState3
  ${NSD_GetState} $TypeControl4 $TypeState4
  ${NSD_GetState} $TypeControl5 $TypeState5
  ${NSD_GetState} $TypeControl6 $TypeState6
  ${NSD_GetState} $TypeControl7 $TypeState7
  ${NSD_GetState} $TypeControl8 $TypeState8
  ${NSD_GetState} $TypeControl9 $TypeState9
  ${NSD_GetState} $TypeControl10 $TypeState10
  ${NSD_GetState} $TypeControl11 $TypeState11
  ${NSD_GetState} $TypeControl12 $TypeState12
  ${NSD_GetState} $TypeControl13 $TypeState13
  ${NSD_GetState} $TypeControl14 $TypeState14
  ${NSD_GetState} $TypeControl15 $TypeState15
  ${NSD_GetState} $TypeControl16 $TypeState16
  ${NSD_GetState} $TypeControl17 $TypeState17
  ${NSD_GetState} $TypeControl18 $TypeState18
  ${NSD_GetState} $TypeControl19 $TypeState19
  ${NSD_GetState} $TypeControl20 $TypeState20
  ${NSD_GetState} $TypeControl21 $TypeState21
  ${NSD_GetState} $TypeControl22 $TypeState22
  ${NSD_GetState} $TypeControl23 $TypeState23
  ${NSD_GetState} $TypeControl24 $TypeState24
FunctionEnd
Function FileTypesLeave
  ${NSD_GetState} $TypesEnableControl $TypesEnabled
  StrCpy $FileTypesArgs ""
  ${NSD_GetState} $TypeControl0 $TypeState0
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState0 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsnsf,"
  ${EndIf}
  ${NSD_GetState} $TypeControl1 $TypeState1
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState1 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsnsfe,"
  ${EndIf}
  ${NSD_GetState} $TypeControl2 $TypeState2
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState2 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsspc,"
  ${EndIf}
  ${NSD_GetState} $TypeControl3 $TypeState3
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState3 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsgbs,"
  ${EndIf}
  ${NSD_GetState} $TypeControl4 $TypeState4
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState4 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsgsf,"
  ${EndIf}
  ${NSD_GetState} $TypeControl5 $TypeState5
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState5 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsminigsf,"
  ${EndIf}
  ${NSD_GetState} $TypeControl6 $TypeState6
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState6 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgs2sf,"
  ${EndIf}
  ${NSD_GetState} $TypeControl7 $TypeState7
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState7 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsmini2sf,"
  ${EndIf}
  ${NSD_GetState} $TypeControl8 $TypeState8
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState8 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsusf,"
  ${EndIf}
  ${NSD_GetState} $TypeControl9 $TypeState9
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState9 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsminiusf,"
  ${EndIf}
  ${NSD_GetState} $TypeControl10 $TypeState10
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState10 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsbcstm,"
  ${EndIf}
  ${NSD_GetState} $TypeControl11 $TypeState11
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState11 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsbcwav,"
  ${EndIf}
  ${NSD_GetState} $TypeControl12 $TypeState12
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState12 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsbrstm,"
  ${EndIf}
  ${NSD_GetState} $TypeControl13 $TypeState13
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState13 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsbns,"
  ${EndIf}
  ${NSD_GetState} $TypeControl14 $TypeState14
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState14 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsadx,"
  ${EndIf}
  ${NSD_GetState} $TypeControl15 $TypeState15
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState15 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsvgm,"
  ${EndIf}
  ${NSD_GetState} $TypeControl16 $TypeState16
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState16 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsvgz,"
  ${EndIf}
  ${NSD_GetState} $TypeControl17 $TypeState17
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState17 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsmp3,"
  ${EndIf}
  ${NSD_GetState} $TypeControl18 $TypeState18
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState18 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgswav,"
  ${EndIf}
  ${NSD_GetState} $TypeControl19 $TypeState19
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState19 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsogg,"
  ${EndIf}
  ${NSD_GetState} $TypeControl20 $TypeState20
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState20 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsflac,"
  ${EndIf}
  ${NSD_GetState} $TypeControl21 $TypeState21
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState21 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsmid,"
  ${EndIf}
  ${NSD_GetState} $TypeControl22 $TypeState22
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState22 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsmidi,"
  ${EndIf}
  ${NSD_GetState} $TypeControl23 $TypeState23
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState23 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsgba,"
  ${EndIf}
  ${NSD_GetState} $TypeControl24 $TypeState24
  ${If} $TypesEnabled == ${BST_CHECKED}
  ${AndIf} $TypeState24 == ${BST_CHECKED}
    StrCpy $FileTypesArgs "$FileTypesArgsnes,"
  ${EndIf}
FunctionEnd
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
  StrCpy $TypesEnabled ${BST_CHECKED}
  StrCpy $FileTypesArgs ""
  StrCpy $TypeState0 ${BST_CHECKED}
  StrCpy $TypeState1 ${BST_CHECKED}
  StrCpy $TypeState2 ${BST_CHECKED}
  StrCpy $TypeState3 ${BST_CHECKED}
  StrCpy $TypeState4 ${BST_CHECKED}
  StrCpy $TypeState5 ${BST_CHECKED}
  StrCpy $TypeState6 ${BST_CHECKED}
  StrCpy $TypeState7 ${BST_CHECKED}
  StrCpy $TypeState8 ${BST_CHECKED}
  StrCpy $TypeState9 ${BST_CHECKED}
  StrCpy $TypeState10 ${BST_CHECKED}
  StrCpy $TypeState11 ${BST_CHECKED}
  StrCpy $TypeState12 ${BST_CHECKED}
  StrCpy $TypeState13 ${BST_CHECKED}
  StrCpy $TypeState14 ${BST_CHECKED}
  StrCpy $TypeState15 ${BST_CHECKED}
  StrCpy $TypeState16 ${BST_CHECKED}
  StrCpy $TypeState17 ${BST_CHECKED}
  StrCpy $TypeState18 ${BST_CHECKED}
  StrCpy $TypeState19 ${BST_CHECKED}
  StrCpy $TypeState20 ${BST_CHECKED}
  StrCpy $TypeState21 ${BST_CHECKED}
  StrCpy $TypeState22 ${BST_CHECKED}
  StrCpy $TypeState23 ${BST_CHECKED}
  StrCpy $TypeState24 ${BST_CHECKED}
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
!ifdef NMS_SELECTION_TEST
  FileOpen $0 "$INSTDIR.selection.txt" w
  FileWrite $0 "$FileTypesArgs"
  FileClose $0
!endif
  Return
!endif
  InitPluginsDir
  SetOutPath "$PLUGINSDIR\payload"
  File /r "${RUNTIME}\*"
  DetailPrint "Installing Nintendo Music Studio..."
  ClearErrors
  ExecWait '"$PLUGINSDIR\payload\NMSMaintenance.exe" --apply --install-dir "$INSTDIR" --payload-dir "$PLUGINSDIR\payload" --file-types "$FileTypesArgs"' $0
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
