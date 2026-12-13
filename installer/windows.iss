; Windows installer for chano 1 (Inno Setup 6). Built by .github/workflows/build.yml:
;   ISCC.exe /DAppVersion=0.1.0 installer\windows.iss
; Installs the VST3 where every DAW looks for it and adds an uninstaller.

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif

[Setup]
AppId={{6B0E0E0C-5A0B-4C1E-9D55-C4A6E1C0A001}
AppName=chano 1
AppVersion={#AppVersion}
AppPublisher=Xena Labs
DefaultDirName={autopf}\Xena Labs\chano 1
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
OutputDir=..\dist
OutputBaseFilename=chano-1-{#AppVersion}-windows-setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=chano 1

[Files]
Source: "..\build\Chano1_artefacts\Release\VST3\chano 1.vst3\*"; DestDir: "{commoncf64}\VST3\chano 1.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\chano 1.vst3"

[Code]
// The panel is drawn with Microsoft's WebView2 runtime. Windows 11 has it; some
// Windows 10 machines do not. Warn (do not block) if it is missing.
function WebView2Installed(): Boolean;
var
  V: String;
begin
  Result :=
    (RegQueryStringValue(HKLM, 'SOFTWARE\WOW6432Node\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}', 'pv', V) and (V <> '') and (V <> '0.0.0.0')) or
    (RegQueryStringValue(HKCU, 'Software\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}', 'pv', V) and (V <> '') and (V <> '0.0.0.0'));
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if (CurStep = ssPostInstall) and (not WebView2Installed()) then
    MsgBox('chano 1 is installed, but its panel needs the Microsoft Edge WebView2 Runtime, which was not found on this PC.' + #13#10 + #13#10 +
           'Install it from https://developer.microsoft.com/microsoft-edge/webview2/ and restart your DAW.', mbInformation, MB_OK);
end;
