#define MyAppName "OBS vMix Studio UI"
#define MyAppVersion "0.4.0"
#define MyAppPublisher "Multimaxx Production"
#define MyAppURL "https://github.com/dannywahyuddd-boop/obs-vmix-studio"

[Setup]
AppId={{8E6A4C31-9B12-4F5A-8F34-2E9C1D7B4A10}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
DefaultDirName={commonappdata}\obs-studio\plugins\obs-vmix-ui
DisableDirPage=yes
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
OutputDir=output
OutputBaseFilename=OBS-vMix-Studio-Setup-{#MyAppVersion}-x64
Compression=lzma
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
CloseApplications=yes
CloseApplicationsFilter=*.dll

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "installtheme"; Description: "Pasang tema vMix Dark Studio (vMixDark.ovt) ke profil OBS"; GroupDescription: "Opsi Tampilan:"

[Files]
Source: "..\dist\obs-vmix-ui\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\theme\vMixDark.ovt"; DestDir: "{userappdata}\obs-studio\themes"; Tasks: installtheme; Flags: ignoreversion
