; Instalator „Parental Control by Paker” – NSIS 3, kodowanie UTF-8
Unicode true
ManifestDPIAware true
!define APPNAME "Parental Control by Paker"
!define EXE "ParentalControl.exe"
!ifndef VERSION
  !define VERSION "0.1.0"
!endif
!ifndef SRCDIR
  !define SRCDIR "stage"
!endif
!define UNINSTKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\PakerParentalControlApp"

Name "${APPNAME}"
OutFile "ParentalControl-Setup.exe"
InstallDir "$PROGRAMFILES64\Parental Control by Paker"
InstallDirRegKey HKLM "${UNINSTKEY}" "InstallLocation"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
SetCompressorDictSize 64
BrandingText "${APPNAME} ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "${APPNAME}"
VIAddVersionKey "FileDescription" "Instalator ${APPNAME}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Copyright © 2026 PakerSoft (pakersoft.com) – licencja GPL v3"
VIAddVersionKey "CompanyName" "Paker"

!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"
!include "LogicLib.nsh"
!include "nsDialogs.nsh"

!define MUI_ICON "icon.ico"
!define MUI_UNICON "icon.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "welcome.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "welcome.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP "header.bmp"
!define MUI_ABORTWARNING
!define MUI_LANGDLL_REGISTRY_ROOT "HKLM"
!define MUI_LANGDLL_REGISTRY_KEY "Software\Paker\ParentalControl"
!define MUI_LANGDLL_REGISTRY_VALUENAME "InstallerLanguage"

!define MUI_WELCOMEPAGE_TITLE "$(T_WELCOME)"
!define MUI_WELCOMEPAGE_TEXT "$(T_WELCOME_TEXT)"

!define MUI_PAGE_CUSTOMFUNCTION_SHOW WelcomeAnimShow
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE WelcomeAnimLeave
!insertmacro MUI_PAGE_WELCOME

; ───── animowany ekran powitalny (4 klatki, kolejność tam i z powrotem) ─────
Var AnimIdx
Var AnimImg
Function WelcomeAnimShow
  InitPluginsDir
  File "/oname=$PLUGINSDIR\wa1.bmp" "welcome-1.bmp"
  File "/oname=$PLUGINSDIR\wa2.bmp" "welcome-2.bmp"
  File "/oname=$PLUGINSDIR\wa3.bmp" "welcome-3.bmp"
  File "/oname=$PLUGINSDIR\wa4.bmp" "welcome-4.bmp"
  StrCpy $AnimIdx 0
  StrCpy $AnimImg ""
  ${NSD_CreateTimer} WelcomeAnimTick 200
FunctionEnd
Function WelcomeAnimTick
  Push $0
  IntOp $AnimIdx $AnimIdx + 1
  ${If} $AnimIdx >= 6
    StrCpy $AnimIdx 0
  ${EndIf}
  ${If} $AnimIdx > 3
    IntOp $0 7 - $AnimIdx
  ${Else}
    IntOp $0 $AnimIdx + 1
  ${EndIf}
  ${If} $AnimImg != ""
    ${NSD_FreeImage} $AnimImg
  ${EndIf}
  ${NSD_SetStretchedImage} $mui.WelcomePage.Image "$PLUGINSDIR\wa$0.bmp" $AnimImg
  Pop $0
FunctionEnd
Function WelcomeAnimLeave
  ${NSD_KillTimer} WelcomeAnimTick
FunctionEnd

!insertmacro MUI_PAGE_LICENSE "license.txt"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES

!define MUI_FINISHPAGE_TITLE "$(T_FINISH)"
!define MUI_FINISHPAGE_TEXT "$(T_FINISH_TEXT)"
!define MUI_FINISHPAGE_RUN ""
!define MUI_FINISHPAGE_RUN_TEXT "$(T_RUN)"
!define MUI_FINISHPAGE_RUN_FUNCTION RunApp
!define MUI_PAGE_CUSTOMFUNCTION_SHOW FinishImgShow
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Polish"
!insertmacro MUI_RESERVEFILE_LANGDLL

LangString T_WELCOME ${LANG_ENGLISH} "Parental Control by Paker"
LangString T_WELCOME_TEXT ${LANG_ENGLISH} "sets time, app and website limits on the child's computer$\r$\n$\r$\nA free program from the Paker family – no account needed. Click Next to continue.$\r$\n$\r$\nTest version. After installation you will set the parent PIN. The child needs their own standard Windows account."
LangString T_FINISH ${LANG_ENGLISH} "Done"
LangString T_FINISH_TEXT ${LANG_ENGLISH} "Parental Control by Paker is installed."
LangString T_RUN ${LANG_ENGLISH} "Set the parent PIN"
LangString M_X64 ${LANG_ENGLISH} "This program requires 64-bit Windows 10 or 11."
LangString M_SHORTCUT ${LANG_ENGLISH} "sets time, app and website limits on the child's computer"
LangString T_WELCOME ${LANG_POLISH} "Parental Control by Paker"
LangString T_WELCOME_TEXT ${LANG_POLISH} "ustawi limity czasu, gier i stron na komputerze dziecka$\r$\n$\r$\nDarmowy program z rodziny Paker – bez konta. Kliknij Dalej, aby kontynuować.$\r$\n$\r$\nWersja testowa. Po instalacji ustawisz PIN rodzica. Dziecko powinno mieć własne, zwykłe konto w Windows."
LangString T_FINISH ${LANG_POLISH} "Gotowe"
LangString T_FINISH_TEXT ${LANG_POLISH} "Parental Control by Paker jest zainstalowany."
LangString T_RUN ${LANG_POLISH} "Ustaw PIN rodzica"
LangString M_X64 ${LANG_POLISH} "Ten program wymaga 64-bitowego Windows 10 lub 11."
LangString M_SHORTCUT ${LANG_POLISH} "ustawi limity czasu, gier i stron na komputerze dziecka"
LangString M_SERVICE ${LANG_ENGLISH} "The program\'s service could not be started. Restart the computer; if that does not help, install again."
LangString M_SERVICE ${LANG_POLISH} "Nie udało się uruchomić usługi programu. Uruchom ponownie komputer, a jeśli to nie pomoże – zainstaluj program jeszcze raz."

; Program wymaga administratora, a instalator już go ma – uruchamiamy bez drugiego pytania o zgodę.
Function RunApp
  Exec '"$INSTDIR\${EXE}" /setup'
FunctionEnd

Var FinImg
Function FinishImgShow
  InitPluginsDir
  File "/oname=$PLUGINSDIR\fin.bmp" "welcome.bmp"
  ${NSD_SetStretchedImage} $mui.FinishPage.Image "$PLUGINSDIR\fin.bmp" $FinImg
FunctionEnd

Section "Program" SecMain
  SectionIn RO
  SetShellVarContext all
  ; zamknij działającą wersję (aktualizacja)
  nsExec::Exec 'sc stop PakerParentalControl'
  Sleep 3000
  nsExec::Exec 'taskkill /im "${EXE}" /f'
  Sleep 400
  ; folder instalacji zawsze kończy się na „Parental Control by Paker” – odinstalowanie nie usunie cudzych plików
  ${GetFileName} "$INSTDIR" $0
  ${If} $0 != "Parental Control by Paker"
    StrCpy $INSTDIR "$INSTDIR\Parental Control by Paker"
  ${EndIf}
  SetOutPath "$INSTDIR"
  ; stary interfejs usuwany, by nie zostały nieużywane pliki po aktualizacji
  Delete "$INSTDIR\Uninstall Parental Control by Paker.exe"
  Delete "$DESKTOP\Parental Control by Paker.lnk"
  File /r /x "*.pdb" "${SRCDIR}\*.*"
  File "license.txt"
  ExecWait '"$INSTDIR\${EXE}" /install' $1
  ${If} $1 != 0
    MessageBox MB_ICONEXCLAMATION "$(M_SERVICE)" /SD IDOK
  ${EndIf}
  WriteUninstaller "$INSTDIR\Odinstaluj.exe"

  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\${EXE}" "" "$INSTDIR\${EXE}"
  CreateShortCut "$SMPROGRAMS\Parental Control by Paker.lnk" "$INSTDIR\${EXE}" "" "$INSTDIR\${EXE}" 0 SW_SHOWNORMAL "" "$(M_SHORTCUT)"

  WriteRegStr HKLM "${UNINSTKEY}" "DisplayName" "${APPNAME}"
  WriteRegStr HKLM "${UNINSTKEY}" "DisplayIcon" "$INSTDIR\${EXE},0"
  WriteRegStr HKLM "${UNINSTKEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${UNINSTKEY}" "Publisher" "pakersoft.com"
  WriteRegStr HKLM "${UNINSTKEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTKEY}" "UninstallString" '"$INSTDIR\Odinstaluj.exe"'
  WriteRegStr HKLM "${UNINSTKEY}" "QuietUninstallString" '"$INSTDIR\Odinstaluj.exe" /S'
  WriteRegDWORD HKLM "${UNINSTKEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINSTKEY}" "NoRepair" 1
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  WriteRegDWORD HKLM "${UNINSTKEY}" "EstimatedSize" "$0"

  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd

; po cichej aktualizacji z programu (/S /RUN) – uruchom nową wersję
Function .onInstSuccess
  ${GetParameters} $R0
  ClearErrors
  ${GetOptions} $R0 "/RUN" $R1
  ${IfNot} ${Errors}
    Exec '"$INSTDIR\${EXE}"'
  ${EndIf}
FunctionEnd

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "$(M_X64)"
    Abort
  ${EndIf}
  SetRegView 64
FunctionEnd

Function un.onInit
  !insertmacro MUI_UNGETLANGUAGE
  SetRegView 64
FunctionEnd

Section "Uninstall"
  SetShellVarContext all
  ExecWait '"$INSTDIR\${EXE}" /uninstall'
  nsExec::Exec 'taskkill /im "${EXE}" /f'
  Sleep 300
  ReadEnvStr $1 "ProgramData"
  ${If} $1 != ""
    RMDir /r "$1\Paker Parental Control"
  ${EndIf}
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\${EXE}"
  DeleteRegKey HKLM "Software\Paker\ParentalControl"
  Delete "$SMPROGRAMS\Parental Control by Paker.lnk"
  ${un.GetFileName} "$INSTDIR" $0
  ${If} $0 == "Parental Control by Paker"
    RMDir /r "$INSTDIR"
  ${Else}
    Delete "$INSTDIR\${EXE}"
    Delete "$INSTDIR\Odinstaluj.exe"
    RMDir "$INSTDIR"
  ${EndIf}
  DeleteRegKey HKLM "${UNINSTKEY}"
  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd
