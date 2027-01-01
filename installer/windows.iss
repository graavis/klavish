; Inno Setup: iscc /DV=0.2.0 installer\windows.iss
[Setup]
AppId={{6E0B7C52-3C0D-4B0E-9C7B-6B1E4A2F5D11}
AppName=Klavish
AppVersion={#V}
AppPublisher=graavis
AppPublisherURL=https://github.com/graavis/klavish
DefaultDirName={commoncf64}\VST3\Klavish.vst3
DisableDirPage=yes
DisableProgramGroupPage=yes
UninstallFilesDir={commonappdata}\Klavish\uninstall
UninstallDisplayName=Klavish
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\dist
OutputBaseFilename=Klavish-{#V}-Windows
Compression=lzma2/fast
WizardStyle=modern
[Messages]
WelcomeLabel2=Klavish is a dry piano plugin: add your own reverb.%n%nClose your music app before you continue.
[Files]
Source: "..\build-win\Klavish_artefacts\Release\VST3\Klavish.vst3\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion
Source: "..\assets\samples\*.piano"; DestDir: "{app}\Contents\Resources"; Flags: ignoreversion nocompression
Source: "..\SOUNDS.md"; DestDir: "{app}\Contents\Resources"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}\Contents\Resources"; Flags: ignoreversion
