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
OutFile "ParentalControl-Windows.exe"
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
VIAddVersionKey "CompanyName" "PakerSoft"

!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"
!include "LogicLib.nsh"
!include "nsDialogs.nsh"
!include "skroty.nsh"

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
Page custom LangPageShow LangPageLeave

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
  ${NSD_CreateTimer} WelcomeAnimTick 250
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
!insertmacro MUI_LANGUAGE "German"
!insertmacro MUI_LANGUAGE "French"
!insertmacro MUI_LANGUAGE "Spanish"
!insertmacro MUI_LANGUAGE "Italian"
!insertmacro MUI_LANGUAGE "PortugueseBR"
!insertmacro MUI_LANGUAGE "Dutch"
!insertmacro MUI_LANGUAGE "Czech"
!insertmacro MUI_LANGUAGE "Slovak"
!insertmacro MUI_LANGUAGE "Ukrainian"
!insertmacro MUI_LANGUAGE "Russian"
!insertmacro MUI_LANGUAGE "Turkish"
!insertmacro MUI_LANGUAGE "SimpChinese"
!include "langpage.nsh"
!insertmacro MUI_RESERVEFILE_LANGDLL

LangString T_NAME ${LANG_ENGLISH} "Parental Control by Paker"
LangString T_NAME ${LANG_POLISH} "Kontrola rodzicielska by Paker"
LangString T_NAME ${LANG_GERMAN} "Kindersicherung by Paker"
LangString T_NAME ${LANG_FRENCH} "Contrôle parental by Paker"
LangString T_NAME ${LANG_SPANISH} "Control parental by Paker"
LangString T_NAME ${LANG_ITALIAN} "Controllo parentale by Paker"
LangString T_NAME ${LANG_PORTUGUESEBR} "Controle parental by Paker"
LangString T_NAME ${LANG_DUTCH} "Ouderlijk toezicht by Paker"
LangString T_NAME ${LANG_CZECH} "Rodičovská kontrola by Paker"
LangString T_NAME ${LANG_SLOVAK} "Rodičovská kontrola by Paker"
LangString T_NAME ${LANG_UKRAINIAN} "Батьківський контроль by Paker"
LangString T_NAME ${LANG_RUSSIAN} "Родительский контроль by Paker"
LangString T_NAME ${LANG_TURKISH} "Ebeveyn Denetimi by Paker"
LangString T_NAME ${LANG_SIMPCHINESE} "家长控制 by Paker"
LangString T_WELCOME ${LANG_ENGLISH} "Parental Control by Paker"
LangString T_WELCOME_TEXT ${LANG_ENGLISH} "sets time, app and website limits on the child's computer$\r$\n$\r$\nA free program from the Paker family – no account needed. Click Next to continue.$\r$\n$\r$\nTest version. After installation you will set the parent PIN. The child needs their own standard Windows account."
LangString T_FINISH ${LANG_ENGLISH} "Done"
LangString T_FINISH_TEXT ${LANG_ENGLISH} "Parental Control by Paker is installed."
LangString T_RUN ${LANG_ENGLISH} "Set the parent PIN"
LangString M_X64 ${LANG_ENGLISH} "This program requires 64-bit Windows 10 or 11."
LangString M_SHORTCUT ${LANG_ENGLISH} "sets time, app and website limits on the child's computer"
LangString T_WELCOME ${LANG_POLISH} "Kontrola rodzicielska by Paker"
LangString T_WELCOME_TEXT ${LANG_POLISH} "ustawi limity czasu, gier i stron na komputerze dziecka$\r$\n$\r$\nDarmowy program z rodziny Paker – bez konta. Kliknij Dalej, aby kontynuować.$\r$\n$\r$\nWersja testowa. Po instalacji ustawisz PIN rodzica. Dziecko powinno mieć własne, zwykłe konto w Windows."
LangString T_FINISH ${LANG_POLISH} "Gotowe"
LangString T_FINISH_TEXT ${LANG_POLISH} "Kontrola rodzicielska by Paker jest zainstalowany."
LangString T_RUN ${LANG_POLISH} "Ustaw PIN rodzica"
LangString M_X64 ${LANG_POLISH} "Ten program wymaga 64-bitowego Windows 10 lub 11."
LangString M_SHORTCUT ${LANG_POLISH} "ustawi limity czasu, gier i stron na komputerze dziecka"
LangString M_SERVICE ${LANG_ENGLISH} "The program\'s service could not be started. Restart the computer; if that does not help, install again."
LangString M_SERVICE ${LANG_POLISH} "Nie udało się uruchomić usługi programu. Uruchom ponownie komputer, a jeśli to nie pomoże – zainstaluj program jeszcze raz."
LangString T_WELCOME ${LANG_GERMAN} "Kindersicherung by Paker"
LangString T_WELCOME_TEXT ${LANG_GERMAN} "setzt Limits für Zeit, Programme und Websites auf dem Computer des Kindes$\r$\n$\r$\nEin kostenloses Programm aus der Paker-Familie – ohne Konto. Klicken Sie auf „Weiter“, um fortzufahren.$\r$\n$\r$\nTestversion. Nach der Installation legen Sie die Eltern-PIN fest. Das Kind braucht ein eigenes Windows-Standardkonto."
LangString T_FINISH ${LANG_GERMAN} "Fertig"
LangString T_FINISH_TEXT ${LANG_GERMAN} "Kindersicherung by Paker wurde installiert."
LangString T_RUN ${LANG_GERMAN} "Eltern-PIN festlegen"
LangString M_X64 ${LANG_GERMAN} "Dieses Programm benötigt Windows 10 oder 11 (64 Bit)."
LangString M_SHORTCUT ${LANG_GERMAN} "setzt Limits für Zeit, Programme und Websites auf dem Computer des Kindes"
LangString M_SERVICE ${LANG_GERMAN} "Der Programmdienst konnte nicht gestartet werden. Starten Sie den Computer neu; hilft das nicht, installieren Sie erneut."
LangString T_WELCOME ${LANG_FRENCH} "Contrôle parental by Paker"
LangString T_WELCOME_TEXT ${LANG_FRENCH} "limite le temps, les programmes et les sites sur l’ordinateur de l’enfant$\r$\n$\r$\nUn programme gratuit de la famille Paker – sans compte. Cliquez sur Suivant pour continuer.$\r$\n$\r$\nVersion de test. Après l’installation, vous définirez le PIN parental. L’enfant doit avoir son propre compte Windows standard."
LangString T_FINISH ${LANG_FRENCH} "Terminé"
LangString T_FINISH_TEXT ${LANG_FRENCH} "Contrôle parental by Paker est installé."
LangString T_RUN ${LANG_FRENCH} "Définir le PIN parental"
LangString M_X64 ${LANG_FRENCH} "Ce programme nécessite Windows 10 ou 11 en 64 bits."
LangString M_SHORTCUT ${LANG_FRENCH} "limite le temps, les programmes et les sites sur l’ordinateur de l’enfant"
LangString M_SERVICE ${LANG_FRENCH} "Le service du programme n’a pas pu démarrer. Redémarrez l’ordinateur ; si cela ne suffit pas, réinstallez."
LangString T_WELCOME ${LANG_SPANISH} "Control parental by Paker"
LangString T_WELCOME_TEXT ${LANG_SPANISH} "limita el tiempo, los programas y los sitios en el ordenador del niño$\r$\n$\r$\nUn programa gratuito de la familia Paker, sin cuenta. Haga clic en Siguiente para continuar.$\r$\n$\r$\nVersión de prueba. Tras la instalación crearás el PIN parental. El niño necesita su propia cuenta estándar de Windows."
LangString T_FINISH ${LANG_SPANISH} "Listo"
LangString T_FINISH_TEXT ${LANG_SPANISH} "Control parental by Paker está instalado."
LangString T_RUN ${LANG_SPANISH} "Crear el PIN parental"
LangString M_X64 ${LANG_SPANISH} "Este programa requiere Windows 10 u 11 de 64 bits."
LangString M_SHORTCUT ${LANG_SPANISH} "limita el tiempo, los programas y los sitios en el ordenador del niño"
LangString M_SERVICE ${LANG_SPANISH} "No se pudo iniciar el servicio del programa. Reinicia el ordenador; si no ayuda, instálalo de nuevo."
LangString T_WELCOME ${LANG_ITALIAN} "Controllo parentale by Paker"
LangString T_WELCOME_TEXT ${LANG_ITALIAN} "limita tempo, programmi e siti sul computer del bambino$\r$\n$\r$\nUn programma gratuito della famiglia Paker, senza account. Fai clic su Avanti per continuare.$\r$\n$\r$\nVersione di prova. Dopo l’installazione imposterai il PIN genitore. Il bambino deve avere un proprio account Windows standard."
LangString T_FINISH ${LANG_ITALIAN} "Fine"
LangString T_FINISH_TEXT ${LANG_ITALIAN} "Controllo parentale by Paker è installato."
LangString T_RUN ${LANG_ITALIAN} "Imposta il PIN genitore"
LangString M_X64 ${LANG_ITALIAN} "Questo programma richiede Windows 10 o 11 a 64 bit."
LangString M_SHORTCUT ${LANG_ITALIAN} "limita tempo, programmi e siti sul computer del bambino"
LangString M_SERVICE ${LANG_ITALIAN} "Impossibile avviare il servizio del programma. Riavvia il computer; se non basta, reinstalla."
LangString T_WELCOME ${LANG_PORTUGUESEBR} "Controle parental by Paker"
LangString T_WELCOME_TEXT ${LANG_PORTUGUESEBR} "limita o tempo, os programas e os sites no computador da criança$\r$\n$\r$\nUm programa gratuito da família Paker, sem conta. Clique em Seguinte para continuar.$\r$\n$\r$\nVersão de teste. Após a instalação você definirá o PIN dos pais. A criança precisa de uma conta padrão própria no Windows."
LangString T_FINISH ${LANG_PORTUGUESEBR} "Concluído"
LangString T_FINISH_TEXT ${LANG_PORTUGUESEBR} "Controle parental by Paker foi instalado."
LangString T_RUN ${LANG_PORTUGUESEBR} "Definir o PIN dos pais"
LangString M_X64 ${LANG_PORTUGUESEBR} "Este programa requer Windows 10 ou 11 de 64 bits."
LangString M_SHORTCUT ${LANG_PORTUGUESEBR} "limita o tempo, os programas e os sites no computador da criança"
LangString M_SERVICE ${LANG_PORTUGUESEBR} "Não foi possível iniciar o serviço do programa. Reinicie o computador; se não ajudar, instale de novo."
LangString T_WELCOME ${LANG_DUTCH} "Ouderlijk toezicht by Paker"
LangString T_WELCOME_TEXT ${LANG_DUTCH} "beperkt tijd, programma’s en sites op de computer van het kind$\r$\n$\r$\nEen gratis programma uit de Paker-familie – zonder account. Klik op Volgende om door te gaan.$\r$\n$\r$\nTestversie. Na de installatie stel je de ouderpincode in. Het kind heeft een eigen standaardaccount in Windows nodig."
LangString T_FINISH ${LANG_DUTCH} "Klaar"
LangString T_FINISH_TEXT ${LANG_DUTCH} "Ouderlijk toezicht by Paker is geïnstalleerd."
LangString T_RUN ${LANG_DUTCH} "Ouderpincode instellen"
LangString M_X64 ${LANG_DUTCH} "Dit programma vereist 64-bits Windows 10 of 11."
LangString M_SHORTCUT ${LANG_DUTCH} "beperkt tijd, programma’s en sites op de computer van het kind"
LangString M_SERVICE ${LANG_DUTCH} "De service van het programma kon niet starten. Start de computer opnieuw op; helpt dat niet, installeer opnieuw."
LangString T_WELCOME ${LANG_CZECH} "Rodičovská kontrola by Paker"
LangString T_WELCOME_TEXT ${LANG_CZECH} "nastaví limity času, programů a webů na počítači dítěte$\r$\n$\r$\nBezplatný program z rodiny Paker – bez účtu. Pokračujte kliknutím na Další.$\r$\n$\r$\nTestovací verze. Po instalaci nastavíte rodičovský PIN. Dítě potřebuje vlastní standardní účet Windows."
LangString T_FINISH ${LANG_CZECH} "Hotovo"
LangString T_FINISH_TEXT ${LANG_CZECH} "Rodičovská kontrola by Paker je nainstalován."
LangString T_RUN ${LANG_CZECH} "Nastavit rodičovský PIN"
LangString M_X64 ${LANG_CZECH} "Tento program vyžaduje 64bitový Windows 10 nebo 11."
LangString M_SHORTCUT ${LANG_CZECH} "nastaví limity času, programů a webů na počítači dítěte"
LangString M_SERVICE ${LANG_CZECH} "Službu programu se nepodařilo spustit. Restartujte počítač; pokud to nepomůže, nainstalujte znovu."
LangString T_WELCOME ${LANG_SLOVAK} "Rodičovská kontrola by Paker"
LangString T_WELCOME_TEXT ${LANG_SLOVAK} "nastaví limity času, programov a webov na počítači dieťaťa$\r$\n$\r$\nBezplatný program z rodiny Paker – bez účtu. Pokračujte kliknutím na Ďalej.$\r$\n$\r$\nTestovacia verzia. Po inštalácii nastavíte rodičovský PIN. Dieťa potrebuje vlastný štandardný účet Windows."
LangString T_FINISH ${LANG_SLOVAK} "Hotovo"
LangString T_FINISH_TEXT ${LANG_SLOVAK} "Rodičovská kontrola by Paker je nainštalovaný."
LangString T_RUN ${LANG_SLOVAK} "Nastaviť rodičovský PIN"
LangString M_X64 ${LANG_SLOVAK} "Tento program vyžaduje 64-bitový Windows 10 alebo 11."
LangString M_SHORTCUT ${LANG_SLOVAK} "nastaví limity času, programov a webov na počítači dieťaťa"
LangString M_SERVICE ${LANG_SLOVAK} "Službu programu sa nepodarilo spustiť. Reštartujte počítač; ak to nepomôže, nainštalujte znova."
LangString T_WELCOME ${LANG_UKRAINIAN} "Батьківський контроль by Paker"
LangString T_WELCOME_TEXT ${LANG_UKRAINIAN} "обмежує час, програми й сайти на комп’ютері дитини$\r$\n$\r$\nБезкоштовна програма з родини Paker – без облікового запису. Натисніть «Далі», щоб продовжити.$\r$\n$\r$\nТестова версія. Після встановлення ви задасте батьківський PIN. Дитині потрібен власний звичайний запис Windows."
LangString T_FINISH ${LANG_UKRAINIAN} "Готово"
LangString T_FINISH_TEXT ${LANG_UKRAINIAN} "Батьківський контроль by Paker встановлено."
LangString T_RUN ${LANG_UKRAINIAN} "Задати батьківський PIN"
LangString M_X64 ${LANG_UKRAINIAN} "Для програми потрібна 64-бітна Windows 10 або 11."
LangString M_SHORTCUT ${LANG_UKRAINIAN} "обмежує час, програми й сайти на комп’ютері дитини"
LangString M_SERVICE ${LANG_UKRAINIAN} "Не вдалося запустити службу програми. Перезавантажте комп’ютер, а якщо не допоможе – встановіть знову."
LangString T_WELCOME ${LANG_RUSSIAN} "Родительский контроль by Paker"
LangString T_WELCOME_TEXT ${LANG_RUSSIAN} "ограничивает время, программы и сайты на компьютере ребёнка$\r$\n$\r$\nБесплатная программа из семейства Paker – без учётной записи. Нажмите «Далее», чтобы продолжить.$\r$\n$\r$\nТестовая версия. После установки вы зададите родительский PIN. Ребёнку нужна своя обычная запись Windows."
LangString T_FINISH ${LANG_RUSSIAN} "Готово"
LangString T_FINISH_TEXT ${LANG_RUSSIAN} "Родительский контроль by Paker установлен."
LangString T_RUN ${LANG_RUSSIAN} "Задать родительский PIN"
LangString M_X64 ${LANG_RUSSIAN} "Для программы нужна 64-разрядная Windows 10 или 11."
LangString M_SHORTCUT ${LANG_RUSSIAN} "ограничивает время, программы и сайты на компьютере ребёнка"
LangString M_SERVICE ${LANG_RUSSIAN} "Не удалось запустить службу программы. Перезагрузите компьютер, а если не поможет – установите заново."
LangString T_WELCOME ${LANG_TURKISH} "Ebeveyn Denetimi by Paker"
LangString T_WELCOME_TEXT ${LANG_TURKISH} "çocuğun bilgisayarında süre, program ve site sınırları koyar$\r$\n$\r$\nPaker ailesinden ücretsiz bir program – hesap gerekmez. Devam etmek için İleri’ye tıklayın.$\r$\n$\r$\nTest sürümü. Kurulumdan sonra ebeveyn PIN’ini belirleyeceksiniz. Çocuğun kendi standart Windows hesabı olmalı."
LangString T_FINISH ${LANG_TURKISH} "Bitti"
LangString T_FINISH_TEXT ${LANG_TURKISH} "Ebeveyn Denetimi by Paker kuruldu."
LangString T_RUN ${LANG_TURKISH} "Ebeveyn PIN’ini belirle"
LangString M_X64 ${LANG_TURKISH} "Bu program 64 bit Windows 10 veya 11 gerektirir."
LangString M_SHORTCUT ${LANG_TURKISH} "çocuğun bilgisayarında süre, program ve site sınırları koyar"
LangString M_SERVICE ${LANG_TURKISH} "Programın hizmeti başlatılamadı. Bilgisayarı yeniden başlatın; yardımcı olmazsa yeniden kurun."
LangString T_WELCOME ${LANG_SIMPCHINESE} "家长控制 by Paker"
LangString T_WELCOME_TEXT ${LANG_SIMPCHINESE} "限制孩子电脑的使用时间、程序和网站$\r$\n$\r$\nPaker 家族的免费程序，无需账号。 点击“下一步”继续。$\r$\n$\r$\n测试版。安装后请设置家长 PIN。孩子需要自己的 Windows 标准账户。"
LangString T_FINISH ${LANG_SIMPCHINESE} "完成"
LangString T_FINISH_TEXT ${LANG_SIMPCHINESE} "家长控制 by Paker 已安装。"
LangString T_RUN ${LANG_SIMPCHINESE} "设置家长 PIN"
LangString M_X64 ${LANG_SIMPCHINESE} "本程序需要 64 位 Windows 10 或 11。"
LangString M_SHORTCUT ${LANG_SIMPCHINESE} "限制孩子电脑的使用时间、程序和网站"
LangString M_SERVICE ${LANG_SIMPCHINESE} "无法启动程序服务。请重启电脑；如果仍无效，请重新安装。"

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
  Delete "$SMPROGRAMS\Parental Control by Paker.lnk"
  ; jako część Ochrony AI by Paker (/CZESC) otwiera się z jej okna, więc bez osobnego skrótu
  ${GetParameters} $R0
  ClearErrors
  ${GetOptions} $R0 "/CZESC" $R1
  ${If} ${Errors}
  CreateShortCut "$SMPROGRAMS\$(T_NAME).lnk" "$INSTDIR\${EXE}" "" "$INSTDIR\${EXE}" 0 SW_SHOWNORMAL "" "$(M_SHORTCUT)"
  ${Else}
    Delete "$SMPROGRAMS\$(T_NAME).lnk"
    WriteRegDWORD HKLM "Software\Paker\ParentalControl" "Czesc" 1
  ${EndIf}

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
  Call LangParse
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
  !insertmacro PakerUsunSkroty "$INSTDIR\${EXE}" all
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
