; Edition:
;;  24/12/2026 by Tsukini
;
; File Name:
;;  xsuite.nsi
;
; File Description:
;;  Windows installer of xsuite (NSIS): the files of the bundle, Start menu, Add or remove programs, uninstaller
;;  (the scheduled task of the update policies removed with it). The folder is chosen by the user: the setup
;;  refuses one that holds something else, the uninstaller deletes only the files of the setup
;;  makensis -DVERSION=x.y.z -DSOURCE=<bundle folder> -DFILES=<list> -DOUTFILE=<setup.exe> packaging/windows/xsuite.nsi

Unicode true
SetCompressor /SOLID lzma
SetCompressorDictSize 64

!ifndef VERSION
    !define VERSION "0.0.0"
!endif
!ifndef SOURCE
    !error "SOURCE (folder of the bundle: xsuite.exe and its dll) is required"
!endif
!ifndef FILES
    !error "FILES (the files of the bundle to uninstall, listed by scripts/bundle_windows.sh) is required"
!endif
!ifndef OUTFILE
    !define OUTFILE "xsuite-windows-x64-setup.exe"
!endif
; The hub reads this key to find the applications installed by their setup: keep its values
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\xsuite"

!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"

Name "xsuite ${VERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES64\xsuite"
RequestExecutionLevel admin
BrandingText "xsuite ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "xsuite"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "FileDescription" "xsuite installer"
VIAddVersionKey "CompanyName" "TsukiNi22"
VIAddVersionKey "LegalCopyright" "MIT"

!define MUI_ICON "${__FILEDIR__}\..\..\cmake\windows\xsuite.ico"
!define MUI_UNICON "${__FILEDIR__}\..\..\cmake\windows\xsuite.ico"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\xsuite.exe"
!define MUI_FINISHPAGE_RUN_PARAMETERS "--gui"
!define MUI_FINISHPAGE_RUN_TEXT "Start xsuite"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${SOURCE}\LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "French"

Function .onInit
    ${IfNot} ${RunningX64}
        MessageBox MB_ICONSTOP "xsuite needs a 64 bits Windows." /SD IDOK
        Abort
    ${EndIf}
    SetRegView 64
    SetShellVarContext all
    ; An update goes where the program is: read in the 64 bits view, a /D= folder wins
    ${If} $INSTDIR == "$PROGRAMFILES64\xsuite"
        ReadRegStr $0 HKLM "Software\xsuite" "InstallDir"
        ${If} $0 != ""
            StrCpy $INSTDIR $0
        ${EndIf}
    ${EndIf}
FunctionEnd

Function un.onInit
    SetRegView 64
    SetShellVarContext all
FunctionEnd

Section "xsuite"
    ; Never a folder that holds something else than xsuite
    ${DirState} "$INSTDIR" $0
    ${If} $0 == 1
    ${AndIfNot} ${FileExists} "$INSTDIR\xsuite.exe"
        MessageBox MB_ICONSTOP "$INSTDIR is not empty: choose a folder of its own for xsuite." /SD IDOK
        SetErrorLevel 2
        Abort
    ${EndIf}

    nsExec::Exec 'taskkill /F /IM xsuite.exe' ; an update: the running one stops first
    Pop $0
    SetOutPath "$INSTDIR"
    File /r "${SOURCE}\*"
    File "/oname=xsuite.ico" "${__FILEDIR__}\..\..\cmake\windows\xsuite.ico"
    WriteUninstaller "$INSTDIR\uninstall.exe"

    ; Start menu
    CreateDirectory "$SMPROGRAMS\xsuite"
    CreateShortcut "$SMPROGRAMS\xsuite\xsuite.lnk" "$INSTDIR\xsuite.exe" "--gui" "$INSTDIR\xsuite.ico"
    CreateShortcut "$SMPROGRAMS\xsuite\Uninstall xsuite.lnk" "$INSTDIR\uninstall.exe"

    ; Add or remove programs
    WriteRegStr HKLM "Software\xsuite" "InstallDir" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "xsuite"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "TsukiNi22"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "URLInfoAbout" "https://github.com/TsukiNi22/xsuite"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\xsuite.ico"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1
SectionEnd

Section "Uninstall"
    nsExec::Exec 'taskkill /F /IM xsuite.exe'
    Pop $0
    nsExec::Exec 'schtasks /Delete /F /TN xsuite-agent' ; made by 'xsuite policy', useless without the program
    Pop $0
    Delete "$SMPROGRAMS\xsuite\xsuite.lnk"
    Delete "$SMPROGRAMS\xsuite\Uninstall xsuite.lnk"
    RMDir "$SMPROGRAMS\xsuite"
    ; Only what the setup has written, never /r: the folder may hold files of the user
    !include "${FILES}"
    Delete "$INSTDIR\xsuite.ico"
    Delete "$INSTDIR\uninstall.exe"
    RMDir "$INSTDIR"
    DeleteRegKey HKLM "${UNINSTALL_KEY}"
    DeleteRegKey HKLM "Software\xsuite"
    ; the settings, the records and the applications installed by the hub stay in %LOCALAPPDATA%\xsuite
SectionEnd
