[Setup]
AppId={{A8D4B6D0-1B77-4C82-9F32-5D9C3A0E7F21}
AppName=ARCANE
AppVersion=0.1.0
AppPublisher=Hatem Dardour
SetupIconFile=..\assets\arcane.ico
DefaultDirName={localappdata}\Programs\ARCANE
DefaultGroupName=ARCANE
DisableProgramGroupPage=yes
OutputDir=..\dist\installer
OutputBaseFilename=ARCANE-Setup-0.1.0
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=lowest
ArchitecturesInstallIn64BitMode=x64
UninstallDisplayIcon={app}\arcane.exe

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional shortcuts:"; Flags: unchecked

[Files]
Source: "..\dist\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\ARCANE"; Filename: "{app}\arcane.exe"
Name: "{autodesktop}\ARCANE"; Filename: "{app}\arcane.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\arcane.exe"; Description: "Launch ARCANE"; Flags: postinstall nowait skipifsilent
