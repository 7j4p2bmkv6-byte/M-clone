; M-1010 Windows installer (Inno Setup 6)
#ifndef MyAppVersion
  #define MyAppVersion "1.0.0"
#endif
#define MyAppName "M-1010"
#define MyPublisher "Landgren Audio"
#define BuildDir "..\build\M1010_artefacts\Release"

[Setup]
AppId={{6C1A9E10-1010-4D31-A1B2-4D3130313000}
AppName={#MyAppName} Music Workstation
AppVersion={#MyAppVersion}
AppPublisher={#MyPublisher}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
OutputDir=Output
OutputBaseFilename=M-1010-{#MyAppVersion}-Windows-Setup
SetupIconFile=..\icon.ico
UninstallDisplayIcon={app}\M-1010.exe
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern

[Types]
Name: "full"; Description: "Standalone app and VST3 plug-in"
Name: "custom"; Description: "Custom"; Flags: iscustom

[Components]
Name: "app"; Description: "M-1010 standalone app"; Types: full custom
Name: "vst3"; Description: "M-1010 VST3 instrument (Common Files\VST3)"; Types: full custom

[Tasks]
Name: "desktopicon"; Description: "Create a desktop icon"; Components: app

[Files]
Source: "{#BuildDir}\Standalone\M-1010.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion
Source: "{#BuildDir}\VST3\M-1010.vst3\*"; DestDir: "{commoncf64}\VST3\M-1010.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\M-1010"; Filename: "{app}\M-1010.exe"; Components: app
Name: "{group}\Uninstall M-1010"; Filename: "{uninstallexe}"
Name: "{autodesktop}\M-1010"; Filename: "{app}\M-1010.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\M-1010.exe"; Description: "Start M-1010 now"; Flags: nowait postinstall skipifsilent; Components: app
