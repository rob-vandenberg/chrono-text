; SPDX-License-Identifier: AGPL-3.0-only
;
; Chrono Text, a text editor.
; Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
;
; --- Version ------------------------------------------------------------
; chrono-text.iss 2.0.195
;
; --- Version history ----------------------------------------------------
; v2.0.195: An update deletes the former file with the shortcuts of the reference program
; v1.3.182: An uninstall gives the file types back to their former programs
; v1.3.175: Initial release
;
; What the Windows setup holds. Everything it needs is handed to it by build.bat, so no path of any computer is written here.

#ifndef ChronoVersion
  #error Run this through build.bat, which works out the version
#endif
#ifndef ExtensionList
  #error Run this through build.bat, which gives the kinds of file
#endif
#ifndef FormerFile
  #error Run this through build.bat, which names the file of an earlier version
#endif
#ifndef RuntimeInstaller
  #error Run this through build.bat, which finds the C++ runtime
#endif

; The C++ runtime the program needs: the version of the compiler's own runtime library, read here when the setup is made, so the setup
; knows what "older" means on the computer it installs on.
#define RuntimeMajor 0
#define RuntimeMinor 0
#define RuntimeRevision 0
#define RuntimeBuild 0
#define RuntimeVersion ParseVersion(RuntimeLibrary, RuntimeMajor, RuntimeMinor, RuntimeRevision, RuntimeBuild)
#if RuntimeVersion == ""
  #error The version of the C++ runtime library cannot be read
#endif

[Setup]
AppId={{6D1B0E53-7A42-4C0F-8B7D-2F9C5E13A8D4}
AppName=Chrono Text
AppVersion={#ChronoVersion}
AppVerName=Chrono Text {#ChronoVersion}
AppPublisher=Rob Vandenberg
VersionInfoVersion={#ChronoVersion}
; What Qt 6 asks for: Windows 10, version 1809.
MinVersion=10.0.17763
DefaultDirName={autopf}\Chrono Text
DefaultGroupName=Chrono Text
DisableProgramGroupPage=yes
LicenseFile={#ProjectRoot}\LICENSE
OutputDir={#OutDir}
; The library's updater looks for this ending.
OutputBaseFilename=chrono-text-{#ChronoVersion}-x64-setup
SetupIconFile={#ProgramIcon}
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
UninstallDisplayIcon={app}\chrono-text.exe
; Windows is told that the kinds of file it offers programs for have changed: Chrono Text stands in Open with and Default apps the moment it is
; installed, and is gone the moment it is uninstalled.
ChangesAssociations=yes
; All users or just me: Inno's own page asks. The first needs an administrator.
PrivilegesRequiredOverridesAllowed=dialog

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Put a shortcut on the desktop"; GroupDescription: "Shortcuts:"; Flags: unchecked

[InstallDelete]
; A file of an earlier version that has another name now (cmake/windows_program.cmake).
#define Former FileOpen(FormerFile)
Type: files; Name: "{app}\{#Trim(FileRead(Former))}"
#expr FileClose(Former)

[Files]
; The program with Qt and the licences beside it, as build.bat put them there.
Source: "{#Staging}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#ProjectRoot}\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
; Microsoft's own installer of the C++ runtime, never copied to the program's folder: the code below runs it only where it is needed.
Source: "{#RuntimeInstaller}"; DestName: "vc_redist.x64.exe"; Flags: dontcopy

[Registry]
; Chrono Text in Windows' own Open with and Default apps. HKA is the computer's part of the registry for an install for all users, and the
; person's own for one for just them; everything here goes again with the uninstall. Nothing here changes what opens what: that is for the
; person, in Preferences or in Windows.
Root: HKA; Subkey: "Software\Classes\Applications\chrono-text.exe"; ValueType: string; ValueName: "FriendlyAppName"; ValueData: "Chrono Text"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\Applications\chrono-text.exe\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-text.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\ChronoText.Document"; ValueType: string; ValueName: ""; ValueData: "Text document"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ChronoText.Document"; ValueType: string; ValueName: "FriendlyTypeName"; ValueData: "Text document"
Root: HKA; Subkey: "Software\Classes\ChronoText.Document\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\chrono-text.exe,0"
Root: HKA; Subkey: "Software\Classes\ChronoText.Document\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\chrono-text.exe"" ""%1"""
Root: HKA; Subkey: "Software\Chrono Text"; Flags: uninsdeletekeyifempty
Root: HKA; Subkey: "Software\Chrono Text\Capabilities"; ValueType: string; ValueName: "ApplicationName"; ValueData: "Chrono Text"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Chrono Text\Capabilities"; ValueType: string; ValueName: "ApplicationDescription"; ValueData: "A text and source code editor"
Root: HKA; Subkey: "Software\RegisteredApplications"; ValueType: string; ValueName: "Chrono Text"; ValueData: "Software\Chrono Text\Capabilities"; Flags: uninsdeletevalue
; Every extension of every language, from data/langs.xml and data/more_langs.xml (cmake/windows_program.cmake).
#sub Extension
  #define Each Trim(FileRead(Extensions))
  #if Each != "" && Copy(Each, 1, 1) != ";"
Root: HKA; Subkey: "Software\Classes\Applications\chrono-text.exe\SupportedTypes"; ValueType: string; ValueName: ".{#Each}"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\.{#Each}"; Flags: uninsdeletekeyifempty
Root: HKA; Subkey: "Software\Classes\.{#Each}\OpenWithProgids"; ValueType: string; ValueName: "ChronoText.Document"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKA; Subkey: "Software\Chrono Text\Capabilities\FileAssociations"; ValueType: string; ValueName: ".{#Each}"; ValueData: "ChronoText.Document"
  #endif
#endsub
#define Extensions FileOpen(ExtensionList)
#for {0; !FileEof(Extensions); 0} Extension
#expr FileClose(Extensions)

[Icons]
Name: "{group}\Chrono Text"; Filename: "{app}\chrono-text.exe"
Name: "{autodesktop}\Chrono Text"; Filename: "{app}\chrono-text.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\chrono-text.exe"; Description: "Start Chrono Text"; Flags: nowait postinstall skipifsilent

[UninstallRun]
; First of all, while the program is still there: the extensions this person ticked in Preferences go back to the programs they had. An update
; doesn't uninstall, so there they stay.
Filename: "{app}\chrono-text.exe"; Parameters: "-give-back-file-types"; RunOnceId: "FileTypes"; Flags: runhidden skipifdoesntexist

[Code]
// The C++ runtime. The program needs Microsoft's C++ runtime of the version it was built with, or a
// newer one; against an older one it crashes as it starts, without a word. So the setup looks at the runtime's own
// libraries in the machine's system folder, and where one is missing or older, it runs Microsoft's installer of the
// runtime, silently. A newer runtime is left alone.

var
  ARestartIsNeeded: Boolean;

// Microsoft's installer finishes with 3010, or 1641, when the runtime is in use: the new libraries take their
// place only after Windows restarts, so the setup asks for that restart at its end, as any setup does.
function NeedRestart(): Boolean;
begin
  Result := ARestartIsNeeded;
end;

function TheVersionOf(const Name: String; var Major, Minor, Revision, Build: Cardinal): Boolean;
var
  High, Low: Cardinal;
begin
  Result := GetVersionNumbers(ExpandConstant('{sys}\') + Name, High, Low);
  if Result then
  begin
    Major := High shr 16;
    Minor := High and $FFFF;
    Revision := Low shr 16;
    Build := Low and $FFFF;
  end;
end;

function OlderThanNeeded(Major, Minor, Revision, Build: Cardinal): Boolean;
begin
  if Major <> {#RuntimeMajor} then
    Result := Major < {#RuntimeMajor}
  else if Minor <> {#RuntimeMinor} then
    Result := Minor < {#RuntimeMinor}
  else if Revision <> {#RuntimeRevision} then
    Result := Revision < {#RuntimeRevision}
  else
    Result := Build < {#RuntimeBuild};
end;

function MissingOrOlder(const Name: String): Boolean;
var
  Major, Minor, Revision, Build: Cardinal;
begin
  if not TheVersionOf(Name, Major, Minor, Revision, Build) then
    Result := True
  else
    Result := OlderThanNeeded(Major, Minor, Revision, Build);
end;

function TheRuntimeIsMissingOrOlder: Boolean;
begin
  Result := MissingOrOlder('msvcp140.dll') or MissingOrOlder('vcruntime140.dll')
            or MissingOrOlder('vcruntime140_1.dll');
end;

// Windows can't take away a program that runs: the uninstall waits until it is closed.
function ItRuns: Boolean;
var
  Program_: TFileStream;
begin
  Result := False;
  if not FileExists(ExpandConstant('{app}\chrono-text.exe')) then
    exit;
  try
    Program_ := TFileStream.Create(ExpandConstant('{app}\chrono-text.exe'), fmOpenReadWrite);
    Program_.Free;
  except
    Result := True;
  end;
end;

function InitializeUninstall: Boolean;
begin
  Result := True;
  while Result and ItRuns do
    Result := SuppressibleMsgBox('Chrono Text is still running. Close it, then choose OK to uninstall it.', mbError, MB_OKCANCEL, IDCANCEL) = IDOK;
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Installer: String;
  Ran: Boolean;
  ExitCode: Integer;
begin
  if CurStep <> ssPostInstall then
    exit;
  if not TheRuntimeIsMissingOrOlder then
  begin
    Log('The C++ runtime on this machine is {#RuntimeVersion} or newer: nothing to install.');
    exit;
  end;

  Log('The C++ runtime on this machine is missing or older than {#RuntimeVersion}: installing it.');
  WizardForm.StatusLabel.Caption := 'Installing Microsoft''s C++ runtime...';
  ExtractTemporaryFile('vc_redist.x64.exe');
  Installer := ExpandConstant('{tmp}\vc_redist.x64.exe');

  // The runtime belongs to the whole machine, so its installer needs an administrator. A setup for all users
  // already is one; a setup for just this person asks Windows for it, once.
  if IsAdmin then
    Ran := Exec(Installer, '/install /quiet /norestart', '', SW_HIDE, ewWaitUntilTerminated, ExitCode)
  else
    Ran := ShellExec('runas', Installer, '/install /quiet /norestart', '', SW_HIDE, ewWaitUntilTerminated, ExitCode);
  Log(Format('The C++ runtime installer ran: %d, with %d.', [Ord(Ran), ExitCode]));
  if Ran and ((ExitCode = 3010) or (ExitCode = 1641)) then
  begin
    Log('The C++ runtime is installed and takes its place when Windows restarts.');
    ARestartIsNeeded := True;
    exit;
  end;

  // What counts is what the machine holds afterwards, not what the installer answered: the libraries are
  // looked at again, and a person is never left with a program that silently crashes.
  if TheRuntimeIsMissingOrOlder then
  begin
    Log('The C++ runtime is still missing or older after its installer ran.');
    if not WizardSilent then
      MsgBox('Microsoft''s C++ runtime could not be installed, and Chrono Text needs it to start.' + #13#10#13#10
             + 'Install the "Microsoft Visual C++ Redistributable" (x64) from Microsoft, then start Chrono Text.',
             mbError, MB_OK);
  end;
end;
