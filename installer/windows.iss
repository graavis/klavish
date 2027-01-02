; Inno Setup: iscc /DV=0.2.1 installer\windows.iss
[Setup]
AppId={{6E0B7C52-3C0D-4B0E-9C7B-6B1E4A2F5D11}
AppName=Klavish
AppVersion={#V}
AppPublisher=internetadraugi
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
OutputBaseFilename=Klavish-Windows
Compression=lzma2/fast
WizardStyle=modern
[Messages]
WelcomeLabel2=Klavish is a dry piano plugin: add your own reverb.%n%nClose your music app before you continue.
[Files]
Source: "..\build-win\Klavish_artefacts\Release\VST3\Klavish.vst3\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion
Source: "..\assets\samples\*.piano"; DestDir: "{app}\Contents\Resources"; Flags: ignoreversion nocompression
Source: "..\SOUNDS.md"; DestDir: "{app}\Contents\Resources"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}\Contents\Resources"; Flags: ignoreversion
[Code]
// Removes every other copy of Klavish from the plugin folders, so music apps find only the new one.
// A copy is known by the plugin's own ID, not by its file name.
function IsKlavish(const Dir: String): Boolean;
var S: AnsiString;
begin
  Result := (LoadStringFromFile(Dir + '\Contents\Resources\moduleinfo.json', S) or LoadStringFromFile(Dir + '\Contents\moduleinfo.json', S))
    and (Pos('ABCDEF019182FAEB447669734B6C6176', String(S)) > 0);
end;
procedure Clean(const Dir: String; Depth: Integer);
var R: TFindRec; P: String;
begin
  if not FindFirst(Dir + '\*', R) then exit;
  try
    repeat
      if (R.Name = '.') or (R.Name = '..') or (R.Attributes and $10 = 0) or (R.Attributes and $400 <> 0) then continue;    // folders only, and no links
      P := Dir + '\' + R.Name;
      if CompareText(ExtractFileExt(R.Name), '.vst3') <> 0 then begin if Depth < 2 then Clean(P, Depth + 1); end
      else if IsKlavish(P) and (CompareText(P, ExpandConstant('{app}')) <> 0) then
      begin
        if DelTree(P, True, True, True) then Log('Removed the old copy ' + P) else Log('Could not remove ' + P);
        if Depth > 0 then RemoveDir(Dir);    // the maker's folder, if that left it empty
      end;
    until not FindNext(R);
  finally
    FindClose(R);
  end;
end;
procedure CurStepChanged(CurStep: TSetupStep);
var R: TFindRec; Users: String;
begin
  if CurStep <> ssPostInstall then exit;
  Clean(ExpandConstant('{commoncf64}\VST3'), 0); Clean(ExpandConstant('{commoncf32}\VST3'), 0);
  Users := ExpandConstant('{sd}\Users');
  if FindFirst(Users + '\*', R) then
  try
    repeat
      if (R.Attributes and $10 <> 0) and (R.Attributes and $400 = 0) and (R.Name <> '.') and (R.Name <> '..') then Clean(Users + '\' + R.Name + '\AppData\Local\Programs\Common\VST3', 0);
    until not FindNext(R);
  finally
    FindClose(R);
  end;
end;
