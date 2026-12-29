Unicode True
!include "MUI2.nsh"
!include "x64.nsh"
Name "NetPulse"
OutFile "build\NetPulse-Setup.exe"
InstallDir "$LOCALAPPDATA\Programs\NetPulse"
InstallDirRegKey HKCU "Software\NetPulse" "InstallDir"
RequestExecutionLevel user
SetCompressor /SOLID lzma
BrandingText "NetPulse 2.1.1 | Network speed and data usage"
VIProductVersion "2.1.1.0"
VIAddVersionKey "ProductName" "NetPulse"
VIAddVersionKey "ProductVersion" "2.1.1"
VIAddVersionKey "FileDescription" "NetPulse Windows Installer"
VIAddVersionKey "FileVersion" "2.1.1"
VIAddVersionKey "LegalCopyright" "MIT License"
!define MUI_ICON "assets\netpulse.ico"
!define MUI_UNICON "assets\netpulse.ico"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "Welcome to NetPulse"
!define MUI_WELCOMEPAGE_TEXT "Live network speeds, local data history, and a customizable floating meter.$\r$\n$\r$\nNetPulse installs for your Windows account. No administrator access or extra runtime is required.$\r$\n$\r$\nPlease quit any running copy of NetPulse before continuing."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "LICENSE"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\NetPulse.exe"
!define MUI_FINISHPAGE_RUN_PARAMETERS "--show-dashboard"
!define MUI_FINISHPAGE_RUN_TEXT "Open NetPulse"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "English"
Function .onInit
 ${IfNot} ${RunningX64}
  MessageBox MB_ICONSTOP "This build requires 64-bit Windows."
  Abort
 ${EndIf}
 SetShellVarContext current
FunctionEnd
Function CheckRunning
 retry:
 FindWindow $0 "NetPulse.Main"
 StrCmp $0 0 done
 MessageBox MB_ICONEXCLAMATION|MB_RETRYCANCEL "NetPulse is running. Right-click its tray icon and choose Quit NetPulse, then click Retry." IDRETRY retry
 Abort
 done:
FunctionEnd
Section "NetPulse (required)" SEC_MAIN
 SectionIn RO
 Call CheckRunning
 SetOutPath "$INSTDIR"
 File "build\NetPulse.exe"
 File "README.md"
 File "VALIDATION.md"
 File "CHANGELOG.md"
 File "LICENSE"
 File "THIRD_PARTY_NOTICES.txt"
 SetOutPath "$INSTDIR\third-party"
 File "third-party\*.txt"
 SetOutPath "$INSTDIR"
 WriteUninstaller "$INSTDIR\Uninstall.exe"
 CreateDirectory "$SMPROGRAMS\NetPulse"
 CreateShortcut "$SMPROGRAMS\NetPulse\NetPulse.lnk" "$INSTDIR\NetPulse.exe" "--show-dashboard"
 CreateShortcut "$SMPROGRAMS\NetPulse\Uninstall.lnk" "$INSTDIR\Uninstall.exe"
 CreateShortcut "$DESKTOP\NetPulse.lnk" "$INSTDIR\NetPulse.exe" "--show-dashboard"
 WriteRegStr HKCU "Software\NetPulse" "InstallDir" "$INSTDIR"
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\NetPulse" "DisplayName" "NetPulse"
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\NetPulse" "DisplayVersion" "2.1.1"
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\NetPulse" "DisplayIcon" "$INSTDIR\NetPulse.exe"
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\NetPulse" "UninstallString" '$\"$INSTDIR\Uninstall.exe$\"'
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\NetPulse" "InstallLocation" "$INSTDIR"
 WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\NetPulse" "NoModify" 1
 WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\NetPulse" "NoRepair" 1
SectionEnd
Section /o "Start with Windows (meter and tray only)" SEC_STARTUP
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "NetPulse" '$\"$INSTDIR\NetPulse.exe$\" --background'
SectionEnd
Section "Uninstall"
 SetShellVarContext current
 check:
 FindWindow $0 "NetPulse.Main"
 StrCmp $0 0 remove
 MessageBox MB_ICONEXCLAMATION|MB_RETRYCANCEL "Please quit NetPulse from its tray menu, then click Retry." IDRETRY check
 Abort
 remove:
 DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "NetPulse"
 DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\NetPulse"
 DeleteRegKey HKCU "Software\NetPulse"
 Delete "$DESKTOP\NetPulse.lnk"
 Delete "$SMPROGRAMS\NetPulse\NetPulse.lnk"
 Delete "$SMPROGRAMS\NetPulse\Uninstall.lnk"
 RMDir "$SMPROGRAMS\NetPulse"
 Delete "$INSTDIR\NetPulse.exe"
 Delete "$INSTDIR\README.md"
 Delete "$INSTDIR\VALIDATION.md"
 Delete "$INSTDIR\CHANGELOG.md"
 Delete "$INSTDIR\LICENSE"
 Delete "$INSTDIR\THIRD_PARTY_NOTICES.txt"
 Delete "$INSTDIR\third-party\MinGW-w64.txt"
 Delete "$INSTDIR\third-party\GCC-Runtime.txt"
 Delete "$INSTDIR\third-party\NSIS.txt"
 Delete "$INSTDIR\third-party\LLVM-libcxx.txt"
 Delete "$INSTDIR\third-party\LLVM-libcxxabi.txt"
 Delete "$INSTDIR\third-party\Zig.txt"
 Delete "$INSTDIR\third-party\jsmn.txt"
 RMDir "$INSTDIR\third-party"
 Delete "$INSTDIR\Uninstall.exe"
 RMDir "$INSTDIR"
 ; History and settings are deliberately preserved for reinstall or backup.
SectionEnd
