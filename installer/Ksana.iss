#define MyAppName "刹那"
#define MyAppNameEn "Ksana"
#ifndef MyAppVersion
  #error MyAppVersion must be supplied by the release packaging script
#endif
#define MyAppPublisher "Miles Li"
#define MyAppExeName "ksana-ui.exe"
#ifndef MyPackageName
  #define MyPackageName "Ksana-" + MyAppVersion + "-windows-x64"
#endif
#define MyAppIcon "..\apps\ksana-ui\resources\ksana.ico"
#ifndef MyPackageSourceDir
  #define MyPackageSourceDir "..\deploy\ksana-windows-x64\bin"
#endif

[Setup]
AppId={{7E3C6B1A-52D4-4A8E-9B6F-2C5D8A1F4E90}
AppName={#MyAppNameEn} ({#MyAppName})
AppVersion={#MyAppVersion}
AppVerName={#MyAppNameEn} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL=https://github.com/lkimuk/ksana
AppSupportURL=https://github.com/lkimuk/ksana/issues
AppUpdatesURL=https://github.com/lkimuk/ksana/releases
DefaultDirName={autopf}\{#MyAppNameEn}
DefaultGroupName={#MyAppNameEn} ({#MyAppName})
AllowNoIcons=yes
DisableProgramGroupPage=yes
LicenseFile={#SourcePath}\..\LICENSE
OutputDir={#SourcePath}\..\deploy
OutputBaseFilename={#MyPackageName}-setup
SetupIconFile={#MyAppIcon}
UninstallDisplayIcon={app}\bin\{#MyAppExeName}
UninstallDisplayName={#MyAppNameEn} ({#MyAppName})
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
MinVersion=10.0
VersionInfoVersion={#MyAppVersion}.0
VersionInfoCompany={#MyAppPublisher}
VersionInfoDescription={#MyAppNameEn} Setup
VersionInfoProductName={#MyAppNameEn}
VersionInfoProductVersion={#MyAppVersion}

[Languages]
Name: "chinesesimplified"; MessagesFile: "compiler:Languages\ChineseSimplified.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#MyPackageSourceDir}\*"; DestDir: "{app}\bin"; Flags: ignoreversion recursesubdirs createallsubdirs

[InstallDelete]
; Remove the previous runtime before copying the new one so stale plugins never linger.
Type: filesandordirs; Name: "{app}\bin"

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\bin\{#MyAppExeName}"; WorkingDir: "{app}\bin"
Name: "{group}\卸载 {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\bin\{#MyAppExeName}"; WorkingDir: "{app}\bin"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Run]
Filename: "{app}\bin\{#MyAppExeName}"; WorkingDir: "{app}\bin"; Description: "{cm:LaunchProgram,{#MyAppName}}"; Flags: nowait postinstall skipifsilent
