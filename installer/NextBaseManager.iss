#define AppName "NextBase Manager"
#define AppVersion "0.2.0"
#define AppPublisher "NEXTDROIDER"
[Setup]
AppId={{A3D62B2A-54D4-4F61-A8E7-7A9D8B2C1E30}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\NextBase Manager
DefaultGroupName=NextBase Manager
OutputDir=Output
OutputBaseFilename=NextBaseManager-Setup
ArchitecturesInstallIn64BitMode=x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={app}\NextBaseManager.exe
[Files]
Source: "..\build\Release\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion
[Icons]
Name: "{group}\NextBase Manager"; Filename: "{app}\NextBaseManager.exe"
Name: "{group}\NextBase YAML Studio"; Filename: "{app}\NextBaseYamlStudio.exe"
Name: "{autodesktop}\NextBase Manager"; Filename: "{app}\NextBaseManager.exe"; Tasks: desktopicon
Name: "{autodesktop}\NextBase YAML Studio"; Filename: "{app}\NextBaseYamlStudio.exe"; Tasks: desktopicon
[Tasks]
Name: "desktopicon"; Description: "Создать ярлыки на рабочем столе"; GroupDescription: "Дополнительные значки:"
[Run]
Filename: "{app}\NextBaseManager.exe"; Description: "Запустить NextBase Manager"; Flags: nowait postinstall skipifsilent
