; NAV EDITOR - Native Windows x64 Installer Script (NSIS)
!include "MUI2.nsh"

Name "NAV EDITOR 1.0"
OutFile "../dist/NAV-Editor-Setup.exe"
InstallDir "$PROGRAMFILES64\NAV EDITOR"
InstallDirRegKey HKLM "Software\NAVEditor" "InstallDir"
RequestExecutionLevel admin
Unicode True
SetCompressor /SOLID lzma

!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\NAV-Editor.exe"
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "Spanish"
!insertmacro MUI_LANGUAGE "English"

Section "NAV EDITOR Core" SecCore
  SectionIn RO
  SetOutPath "$INSTDIR"

  ; Main Native 64-bit Windows Executables
  File "..\dist\NAV-Editor.exe"
  File "..\dist\NAV-Render.exe"
  File "..\README_WINDOWS.txt"

  ; Bundle Effect Shader Definitions & Presets Catalog
  SetOutPath "$INSTDIR\Shaders\AdjustColor"
  File "..\..\Resources\DefaultAdjustBundle\FC\AmazingFeature_adjustColor\xshader\colorAdjust.frag"
  SetOutPath "$INSTDIR\Shaders\Chroma2"
  File "..\..\Resources\Chroma2\amazingfeature\xshader\chromakey.frag"
  SetOutPath "$INSTDIR\Shaders\HSL"
  File "..\..\Resources\DefaultAdjustBundle\FC\AmazingFeature_hsl\xshader\fshader.frag"
  SetOutPath "$INSTDIR\Shaders\PrimaryWheel"
  File "..\..\Resources\DefaultAdjustBundle\FC\AmazingFeature_primaryWheel\xshader\fshader.frag"
  SetOutPath "$INSTDIR\Shaders\LogWheel"
  File "..\..\Resources\DefaultAdjustBundle\FC\AmazingFeature_logWheel\xshader\fshader.frag"
  SetOutPath "$INSTDIR\Shaders\Particle"
  File "..\..\Resources\DefaultAdjustBundle\FC\AmazingFeature_particle\xshader\noise.frag"
  SetOutPath "$INSTDIR\Shaders\Sharpen"
  File "..\..\Resources\DefaultAdjustBundle\FC\AmazingFeature_sharpen\prefabs\sharp\fshader.frag"
  SetOutPath "$INSTDIR\Shaders\Vignetting"
  File "..\..\Resources\DefaultAdjustBundle\FC\AmazingFeature_vignetting\xshader\vignetting.frag"

  ; Registry keys for Add/Remove Programs
  WriteRegStr HKLM "Software\NAVEditor" "InstallDir" "$INSTDIR"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NAVEditor" "DisplayName" "NAV EDITOR 1.0"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NAVEditor" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NAVEditor" "Publisher" "NAV"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NAVEditor" "DisplayVersion" "1.0.0"
  WriteUninstaller "$INSTDIR\Uninstall.exe"

  ; Start Menu & Desktop Shortcuts
  CreateDirectory "$SMPROGRAMS\NAV EDITOR"
  CreateShortcut "$SMPROGRAMS\NAV EDITOR\NAV EDITOR.lnk" "$INSTDIR\NAV-Editor.exe"
  CreateShortcut "$SMPROGRAMS\NAV EDITOR\Desinstalar NAV EDITOR.lnk" "$INSTDIR\Uninstall.exe"
  CreateShortcut "$DESKTOP\NAV EDITOR.lnk" "$INSTDIR\NAV-Editor.exe"
SectionEnd

Section "Uninstall"
  Delete "$DESKTOP\NAV EDITOR.lnk"
  Delete "$SMPROGRAMS\NAV EDITOR\NAV EDITOR.lnk"
  Delete "$SMPROGRAMS\NAV EDITOR\Desinstalar NAV EDITOR.lnk"
  RMDir "$SMPROGRAMS\NAV EDITOR"
  RMDir /r "$INSTDIR\Shaders"
  Delete "$INSTDIR\NAV-Editor.exe"
  Delete "$INSTDIR\NAV-Render.exe"
  Delete "$INSTDIR\README_WINDOWS.txt"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NAVEditor"
  DeleteRegKey HKLM "Software\NAVEditor"
SectionEnd
