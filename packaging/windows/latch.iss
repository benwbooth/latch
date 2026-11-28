; Inno Setup script for the Latch Windows installer.
; Built by .github/workflows/release.yml:
;   iscc /DAppVersion=0.1.0 /DSourceDir=<windeployqt folder> /DOutputDir=<out> latch.iss

#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\..\dist\Latch"
#endif
#ifndef OutputDir
  #define OutputDir "..\..\dist"
#endif

[Setup]
AppId={{8E4C7A21-3F9B-4D12-A5C6-1B7E9D4A2F08}
AppName=Latch
AppVersion={#AppVersion}
AppVerName=Latch {#AppVersion}
AppPublisher=Ben Booth
AppPublisherURL=https://github.com/benwbooth/latch
AppSupportURL=https://github.com/benwbooth/latch/issues
DefaultDirName={autopf}\Latch
DefaultGroupName=Latch
DisableProgramGroupPage=yes
; Per-user install by default (no admin prompt); user may opt into all users.
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir={#OutputDir}
OutputBaseFilename=Latch-{#AppVersion}-windows-x64-setup
SetupIconFile=..\icons\latch.ico
UninstallDisplayIcon={app}\latch.ico
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
ChangesAssociations=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "assoc_kdbx"; Description: "Associate .kdbx KeePass vault files with Latch"; GroupDescription: "File Associations"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Latch"; Filename: "{app}\latch.exe"; IconFilename: "{app}\latch.ico"
Name: "{autodesktop}\Latch"; Filename: "{app}\latch.exe"; IconFilename: "{app}\latch.ico"; Tasks: desktopicon

[Registry]
Root: HKA; Subkey: "Software\Classes\.kdbx"; ValueType: string; ValueName: ""; ValueData: "Latch.Vault"; Flags: uninsdeletevalue; Tasks: assoc_kdbx
Root: HKA; Subkey: "Software\Classes\Latch.Vault"; ValueType: string; ValueName: ""; ValueData: "KeePass Password Vault (Latch)"; Flags: uninsdeletekey; Tasks: assoc_kdbx
Root: HKA; Subkey: "Software\Classes\Latch.Vault\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\latch.ico,0"; Tasks: assoc_kdbx
Root: HKA; Subkey: "Software\Classes\Latch.Vault\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\latch.exe"" ""%1"""; Tasks: assoc_kdbx

[Run]
Filename: "{app}\latch.exe"; Description: "{cm:LaunchProgram,Latch}"; Flags: nowait postinstall skipifsilent
