; NAV Editor Studio - Native Windows x64 Installer Script (NSIS)
!include "MUI2.nsh"

Name "NAV Editor Studio 1.0"
OutFile "../dist/NAV-Editor-Setup.exe"
InstallDir "$PROGRAMFILES64\NAV Editor Studio"
InstallDirRegKey HKLM "Software\NAVEditorStudio" "InstallDir"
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

Section "NAV Editor Studio Core" SecCore
  SectionIn RO
  SetOutPath "$INSTDIR"

  ; Main Native 64-bit Windows Executables
  File "..\dist\NAV-Editor.exe"
  File "..\dist\NAV-Render.exe"
  File "..\README_WINDOWS.txt"

  ; Bundle Effect Shader Definitions & Presets Catalog from NAV-EDITOR Repository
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
  WriteRegStr HKLM "Software\NAVEditorStudio" "InstallDir" "$INSTDIR"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NAVEditorStudio" "DisplayName" "NAV Editor Studio 1.0"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NAVEditorStudio" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NAVEditorStudio" "Publisher" "NAV Studio"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NAVEditorStudio" "DisplayVersion" "1.0.0"
  WriteUninstaller "$INSTDIR\Uninstall.exe"

  ; Start Menu & Desktop Shortcuts
  CreateDirectory "$SMPROGRAMS\NAV Editor Studio"
  CreateShortcut "$SMPROGRAMS\NAV Editor Studio\NAV Editor Studio.lnk" "$INSTDIR\NAV-Editor.exe"
  CreateShortcut "$SMPROGRAMS\NAV Editor Studio\Desinstalar NAV Editor.lnk" "$INSTDIR\Uninstall.exe"
  CreateShortcut "$DESKTOP\NAV Editor Studio.lnk" "$INSTDIR\NAV-Editor.exe"
SectionEnd

Section "Uninstall"
  Delete "$DESKTOP\NAV Editor Studio.lnk"
  Delete "$SMPROGRAMS\NAV Editor Studio\NAV Editor Studio.lnk"
  Delete "$SMPROGRAMS\NAV Editor Studio\Desinstalar NAV Editor.lnk"
  RMDir "$SMPROGRAMS\NAV Editor Studio"
  RMDir /r "$INSTDIR\Shaders"
  Delete "$INSTDIR\NAV-Editor.exe"
  Delete "$INSTDIR\NAV-Render.exe"
  Delete "$INSTDIR\README_WINDOWS.txt"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NAVEditorStudio"
  DeleteRegKey HKLM "Software\NAVEditorStudio"
SectionEnd
