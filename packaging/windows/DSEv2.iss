#ifndef MyAppVersion
  #define MyAppVersion "2.0.0"
#endif

[Setup]
AppId={{8E9B7D1A-4F3C-4B2E-9D6A-3C7E5F1A2B4D}
AppName=DSEv2
AppVersion={#MyAppVersion}
AppVerName=DSEv2 {#MyAppVersion} (Dhaka Stock Exchange)
AppPublisher=Arnab Das
AppPublisherURL=https://github.com/thisisarnabdas/DSEv2
AppSupportURL=https://github.com/thisisarnabdas/DSEv2/issues
DefaultDirName={autopf}\DSEv2
DefaultGroupName=DSEv2
AllowNoIcons=yes
LicenseFile=..\..\LICENSE
SetupIconFile=..\..\build\DSEv2.ico
UninstallDisplayIcon={app}\bin\DSEv2.exe
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
OutputDir=..\..\dist-installer
OutputBaseFilename=DSEv2-{#MyAppVersion}-windows-x86_64-setup

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "..\..\dist\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\DSEv2"; Filename: "{app}\bin\DSEv2.exe"
Name: "{group}\{cm:UninstallProgram,DSEv2}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\DSEv2"; Filename: "{app}\bin\DSEv2.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\bin\DSEv2.exe"; Description: "{cm:LaunchProgram,DSEv2}"; Flags: nowait postinstall skipifsilent
