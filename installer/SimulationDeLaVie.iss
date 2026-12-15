#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif

[Setup]
AppId={{A7A7A5F1-7C4D-4E2C-9C3A-71C5A5D3B912}
AppName=Simulation de la vie
AppVersion={#AppVersion}
AppPublisher=Ulysse11sh-spec
DefaultDirName={localappdata}\Programs\Simulation de la vie
DefaultGroupName=Simulation de la vie
UninstallDisplayIcon={app}\simulation-de-la-vie.exe
OutputDir=..\dist
OutputBaseFilename=Simulation-de-la-vie-Setup
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=lowest
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
RestartApplications=no
DisableProgramGroupPage=yes

[Types]
Name: "full"; Description: "Installation complete"
Name: "update"; Description: "Mettre a jour une installation existante"; Flags: iscustom

[Components]
Name: "program"; Description: "Simulation de la vie"; Types: full update; Flags: fixed

[Tasks]
Name: "desktopicon"; Description: "Creer un raccourci sur le bureau"; GroupDescription: "Raccourcis :"; Flags: unchecked

[Files]
Source: "..\dist\payload\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: program

[Icons]
Name: "{group}\Simulation de la vie"; Filename: "{app}\simulation-de-la-vie.exe"
Name: "{autodesktop}\Simulation de la vie"; Filename: "{app}\simulation-de-la-vie.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\simulation-de-la-vie.exe"; Description: "Lancer Simulation de la vie"; Flags: nowait postinstall skipifsilent

[Messages]
SelectDirLabel3=Choisis le dossier d'installation. Pour une mise a jour, selectionne le dossier deja utilise.
