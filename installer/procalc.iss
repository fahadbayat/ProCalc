#ifndef MyAppVersion
  #define MyAppVersion "1.0.2"
#endif

[Setup]
AppId={{8F4C2E91-5B3A-4D7E-9A1C-2F6B8D4E7A10}
AppName=ProCalc
AppVersion={#MyAppVersion}
AppPublisher=ProCalc
DefaultDirName={autopf}\ProCalc
DefaultGroupName=ProCalc
OutputDir=output
OutputBaseFilename=ProCalc-Setup-{#MyAppVersion}
SetupIconFile=..\resources\procalc.ico
UninstallDisplayIcon={app}\procalc.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "..\dist\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\ProCalc"; Filename: "{app}\procalc.exe"
Name: "{group}\{cm:UninstallProgram,ProCalc}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\ProCalc"; Filename: "{app}\procalc.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\procalc.exe"; Description: "{cm:LaunchProgram,ProCalc}"; Flags: nowait postinstall skipifsilent