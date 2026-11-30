; Instalador do Birds&Cashews para Windows (Inno Setup 6).
; Uso: iscc /DAppVersion=1.0.0 /DSourceDir=..\..\dist\windows packaging\windows\birds.iss
; Instala na pasta do usuario, sem pedir administrador; os saves ficam ao lado do jogo.

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\..\dist\windows"
#endif

[Setup]
AppId={{6A4C1B3E-2F7D-4E9A-9C51-B1DC0A5E2026}
AppName=Birds&Cashews
AppVersion={#AppVersion}
AppPublisher=Neto e Daniel
DefaultDirName={autopf}\Birds-Cashews
DefaultGroupName=Birds&Cashews
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\..\dist
OutputBaseFilename=Birds-Cashews-{#AppVersion}-Windows-Instalador
SetupIconFile=birds.ico
UninstallDisplayIcon={app}\birds.exe
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "ptbr"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Birds&Cashews"; Filename: "{app}\birds.exe"; WorkingDir: "{app}"
Name: "{group}\Birds&Cashews (teclado, sem webcam)"; Filename: "{app}\birds.exe"; Parameters: "--teclado"; WorkingDir: "{app}"
Name: "{group}\Desinstalar Birds&Cashews"; Filename: "{uninstallexe}"
Name: "{autodesktop}\Birds&Cashews"; Filename: "{app}\birds.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\birds.exe"; Description: "{cm:LaunchProgram,Birds&Cashews}"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent
