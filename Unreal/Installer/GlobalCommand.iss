; GLOBAL COMMAND installer source. Compile with Inno Setup 6 after Win64 packaging.
#ifndef PackageDir
  #error PackageDir must point to the packaged Windows directory
#endif
#ifndef OutputDir
  #define OutputDir "."
#endif
#ifndef GameVersion
  #define GameVersion "0.1.0"
#endif
[Setup]
AppId={{D42F3A38-9B87-45C1-B4B7-1E271C42BE09}
AppName=GLOBAL COMMAND
AppVersion={#GameVersion}
AppPublisher=GLOBAL COMMAND
DefaultDirName={localappdata}\Programs\GlobalCommand
DefaultGroupName=GLOBAL COMMAND
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir={#OutputDir}
OutputBaseFilename=GlobalCommand-Setup-{#GameVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={app}\GlobalCommand.exe
CloseApplications=yes
RestartApplications=no
[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "turkish"; MessagesFile: "compiler:Languages\Turkish.isl"
[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
[Files]
Source: "{#PackageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
[Icons]
Name: "{group}\GLOBAL COMMAND"; Filename: "{app}\GlobalCommand.exe"; WorkingDir: "{app}"
Name: "{group}\{cm:UninstallProgram,GLOBAL COMMAND}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\GLOBAL COMMAND"; Filename: "{app}\GlobalCommand.exe"; WorkingDir: "{app}"; Tasks: desktopicon
[Run]
Filename: "{app}\Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe"; Parameters: "/quiet /norestart"; StatusMsg: "Installing Unreal runtime prerequisites..."; Check: FileExists(ExpandConstant('{app}\Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe'))
Filename: "{app}\GlobalCommand.exe"; Description: "{cm:LaunchProgram,GLOBAL COMMAND}"; Flags: nowait postinstall skipifsilent
; No UninstallDelete entries: generated user saves and configuration are preserved.
