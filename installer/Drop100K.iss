; Drop100K 2.1 setup - built by build-setup.cmd with Inno Setup 7 (see PLAN.md Task 9/10).
; The mod is installed into the larp folder found by FindLarpDir (never into {app}); {app} holds only the
; uninstaller. Nothing here touches the game folder, Drop100K.vehicles or any other file in mods\.

#define MyAppName "Drop100K"
#define MyAppVersion "2.1"
#define MyAppPublisher "Bijoy"
#define MyAppURL "https://github.com/bijoymuzid/GTA-6-PC-Port-MM"

[Setup]
AppId={{7D3B4E0A-5C6B-4E2D-9F10-0B1A2C3D4E5F}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
VersionInfoVersion=2.1.0.0
VersionInfoCompany={#MyAppPublisher}
VersionInfoProductName={#MyAppName}
DefaultDirName={localappdata}\Drop100K
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
DisableDirPage=yes
DisableReadyPage=yes
UsePreviousAppDir=no
UninstallDisplayIcon=art\drop100k.ico
OutputDir=..\dist
OutputBaseFilename=Drop100K-Setup
SetupIconFile=art\drop100k.ico
Compression=lzma2
SolidCompression=yes
WizardStyle=modern dark includetitlebar
WizardImageFile=art\wizard.bmp
WizardSmallImageFile=art\wizard-small.bmp
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
MinVersion=10.0
; REMOVED for Inno 7.1.1: UninstallDeleteTargetDir is not a recognized directive (ISCC exit 2). Default uninstaller behaviour is verified by the fake-larp test instead.
CloseApplications=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[CustomMessages]
english.GameRunning=The game or larp is still running. Close it, then press Retry.
english.LarpTitle=Where is larp?
english.LarpSubtitle=Drop100K goes into the mods folder of your larp folder (the one with series-x.cmd).
english.LarpFound=Found larp:
english.LarpMissing=This folder has no bin\larp.exe. Pick the folder that contains series-x.cmd.
english.Browse=Browse...

[Messages]
WelcomeLabel2=This installs Drop100K 2.1 by Bijoy into the mods folder of your larp folder.%n%nIt finds larp on its own; you only press Install.%n%nClose the game before you continue. The game folder is never modified.%n%nThis installer is not code-signed, so Windows may show an unknown-publisher warning.
FinishedLabelNoIcons=Drop100K 2.1 is installed. Start the game with series-x.cmd, load a story save and press F8 for the menu.
FinishedHeadingLabel=Drop100K 2.1 is in
ClickFinish=Press Finish to close this installer.
ExitSetupMessage=Drop100K is not installed yet. Exit?
AboutSetupNote=Drop100K 2.1 - made by Bijoy
BeveledLabel=Drop100K - Bijoy
SetupAppTitle=Drop100K 2.1 Setup
UninstallAppTitle=Drop100K 2.1 Uninstall

[Files]
Source: "..\dist\Drop100K.asi"; DestDir: "{code:GetLarpDir}\mods"; Flags: ignoreversion
Source: "..\dist\ViceHook.dll"; DestDir: "{code:GetLarpDir}\mods"; Flags: ignoreversion; Check: InstallViceHook

[Dirs]
Name: "{code:GetLarpDir}\mods"; Flags: uninsneveruninstall

[Icons]
Name: "{group}\Drop100K log"; Filename: "notepad.exe"; Parameters: """{code:GetLarpDir}\mods\ViceHook.log"""; WorkingDir: "{code:GetLarpDir}\mods"

[Registry]
Root: HKCU; Subkey: "Software\Drop100K"; ValueType: string; ValueName: "InstallDir"; ValueData: "{code:GetLarpDir}"; Flags: uninsdeletevalue

[Code]
const
  TH32CS_SNAPPROCESS = $2;

type
  TProcessEntry32W = record
    dwSize, cntUsage, th32ProcessID: DWORD;
    th32DefaultHeapID: ULONG_PTR;
    th32ModuleID, cntThreads, th32ParentProcessID: DWORD;
    pcPriClassBase: Longint;
    dwFlags: DWORD;
    szExeFile: array[0..259] of WideChar;
  end;

function CreateToolhelp32Snapshot(dwFlags, th32ProcessID: DWORD): THandle;
  external 'CreateToolhelp32Snapshot@kernel32.dll stdcall';
function Process32FirstW(hSnapshot: THandle; var lppe: TProcessEntry32W): BOOL;
  external 'Process32FirstW@kernel32.dll stdcall';
function Process32NextW(hSnapshot: THandle; var lppe: TProcessEntry32W): BOOL;
  external 'Process32NextW@kernel32.dll stdcall';
function CloseHandle(hObject: THandle): BOOL;
  external 'CloseHandle@kernel32.dll stdcall';   { NOT predefined in Inno 7.1.1 (ISCC compile6) }
function GetDriveTypeW(lpRootPathName: String): UINT;
  external 'GetDriveTypeW@kernel32.dll stdcall';   { GetDriveType is NOT predefined (ISCC compile8) }

var
  LarpDir: String;
  LarpEdit: TNewEdit;
  LarpStatus: TNewStaticText;

{ Inno 7: szExeFile is a WideChar array, not a String; CompareText/String() do not convert it. Compare char by char (case-sensitive: both sides are the lower-case names passed in). }
function ExeNameMatches(const Entry: TProcessEntry32W; const Name: String): Boolean;
var
  i: Integer;
begin
  Result := True;
  for i := 1 to Length(Name) do
    if Entry.szExeFile[i - 1] <> Name[i] then begin
      Result := False;
      Break;
    end;
  if Result and (Entry.szExeFile[Length(Name)] <> #0) then
    Result := False;
end;

function IsProcessRunning(const Name: string): Boolean;
var
  Snapshot: THandle;
  Entry: TProcessEntry32W;
begin
  Result := False;
  Snapshot := CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if Snapshot = THandle(-1) then Exit;   { INVALID_HANDLE_VALUE is not predefined in Inno 7 Pascal Script (ISCC error, compile2) }
  try
    Entry.dwSize := DWORD(SizeOf(Entry));   { Inno 7: SizeOf is not implicitly DWORD }
    if Process32FirstW(Snapshot, Entry) then
      repeat
        if ExeNameMatches(Entry, Name) then begin
          Result := True;
          Break;
        end;
      until not Process32NextW(Snapshot, Entry);
  finally
    CloseHandle(Snapshot);
  end;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if IsProcessRunning('larp.exe') or IsProcessRunning('game_scarlett_master.exe') then
    Result := CustomMessage('GameRunning');
end;

function LarpOk(const Dir: string): Boolean;
begin
  { Updated larp layouts may not ship bin\larp.exe at the old place; series-x.cmd + bin\launch.ps1 is the updated-layout marker. }
  Result := (Dir <> '') and
    (FileExists(AddBackslash(Dir) + 'bin\larp.exe') or
     (FileExists(AddBackslash(Dir) + 'series-x.cmd') and FileExists(AddBackslash(Dir) + 'bin\launch.ps1')));
end;

{ Returns AddBackslash(Dir) when Dir itself is a larp folder, else the first larp folder found Depth levels
  below Dir (depth-first, in name order), else ''. }
function Scan(const Dir: string; Depth: Integer): String;
var
  FindRec: TFindRec;
  Sub: string;
begin
  Result := '';
  if LarpOk(Dir) then begin
    Result := AddBackslash(Dir);
    Exit;
  end;
  if Depth <= 0 then Exit;
  if FindFirst(AddBackslash(Dir) + '*', FindRec) then
    try
      repeat
        if ((FindRec.Attributes and FILE_ATTRIBUTE_DIRECTORY) <> 0) and
           (FindRec.Name <> '.') and (FindRec.Name <> '..') then begin
          Sub := AddBackslash(Dir) + FindRec.Name;
          Result := Scan(Sub, Depth - 1);
          if Result <> '' then Break;
        end;
      until not FindNext(FindRec);
    finally
      FindClose(FindRec);
    end;
end;

function FindLarpDir(): String;
var
  S: string;
  Ch: Integer;   { Inno 7: 'C'..'Z' Char literals do not type-match; loop 67..90 }
  Root: string;
begin
  Result := '';
  S := ExtractFileDir(ExpandConstant('{srcexe}'));         // 1a. the folder the setup EXE sits in
  if LarpOk(S) then Result := AddBackslash(S);
  if Result = '' then begin                                 // 1b. its parent
    S := ExtractFileDir(S);
    if LarpOk(S) then Result := AddBackslash(S);
  end;
  if Result = '' then                                       // 2. a previous install
    if RegQueryStringValue(HKCU, 'Software\Drop100K', 'InstallDir', S) then
      if LarpOk(S) then Result := AddBackslash(S);
  if Result = '' then Result := Scan(ExpandConstant('{userprofile}\Desktop'), 2);       // 3.
  if Result = '' then Result := Scan(ExpandConstant('{userprofile}\Downloads'), 2);
  if Result = '' then Result := Scan(ExpandConstant('{userprofile}\Documents'), 2);
  if Result = '' then
    for Ch := 67 to 90 do begin   { 'C'..'Z' }
      Root := Chr(Ch) + ':\';
      if GetDriveTypeW(Root) = 3 then begin   { DRIVE_FIXED = 3 }
        Result := Scan(Root, 2);
        if Result <> '' then Break;
      end;
    end;
end;

function GetLarpDir(Param: string): String;
begin
  Result := LarpDir;
end;

{ Auto-patch rule for an updated larp: a ViceHook.dll already in mods\ that is NOT the bundled 0.3.2 file
  (different SHA256) is a newer hook shipped by the updated larp - keep it, do not downgrade. Missing or
  bundled-identical copies are (re)installed. }
function InstallViceHook(): Boolean;
var
  Existing: String;
begin
  Existing := AddBackslash(GetLarpDir('')) + 'mods\ViceHook.dll';
  Result := True;
  if FileExists(Existing) then
    try
      Result := CompareText(GetSHA256OfFile(Existing), 'a3baf57ebe495979ee49126096110a0f1bd1db4a056108f329834700ab0981c3') = 0;
    except
      Result := True;
    end;
end;

procedure UpdateLarpState;
begin
  LarpDir := AddBackslash(RemoveBackslashUnlessRoot(LarpEdit.Text));
  WizardForm.NextButton.Enabled := LarpOk(LarpDir);
  if LarpOk(LarpDir) then begin
    LarpStatus.Caption := CustomMessage('LarpFound') + ' ' + LarpDir;
    LarpStatus.Font.Color := clGreen;
  end else begin
    LarpStatus.Caption := CustomMessage('LarpMissing');
    LarpStatus.Font.Color := clRed;
  end;
end;

procedure LarpEditChange(Sender: TObject);
begin
  UpdateLarpState;
end;

procedure LarpBrowseClick(Sender: TObject);
var
  S: string;
begin
  S := LarpEdit.Text;
  if BrowseForFolder(CustomMessage('LarpTitle'), S, False) then begin
    LarpEdit.Text := S;
    UpdateLarpState;
  end;
end;

procedure InitializeWizard();
var
  LarpPage: TWizardPage;
  BrowseBtn: TNewButton;
begin
  LarpPage := CreateCustomPage(wpWelcome, CustomMessage('LarpTitle'), CustomMessage('LarpSubtitle'));
  LarpEdit := TNewEdit.Create(WizardForm);
  LarpEdit.Parent := LarpPage.Surface;
  LarpEdit.SetBounds(ScaleX(0), ScaleY(0), ScaleX(330), ScaleY(23));
  LarpEdit.Text := FindLarpDir();
  LarpEdit.OnChange := @LarpEditChange;   { Inno 7 examples use @Proc for events }
  BrowseBtn := TNewButton.Create(WizardForm);
  BrowseBtn.Parent := LarpPage.Surface;
  BrowseBtn.SetBounds(ScaleX(340), ScaleY(0), ScaleX(90), ScaleY(25));
  BrowseBtn.Caption := CustomMessage('Browse');
  BrowseBtn.OnClick := @LarpBrowseClick;
  LarpStatus := TNewStaticText.Create(WizardForm);
  LarpStatus.Parent := LarpPage.Surface;
  LarpStatus.SetBounds(ScaleX(0), ScaleY(40), ScaleX(430), ScaleY(34));
  LarpStatus.AutoSize := False;
  LarpStatus.WordWrap := True;
  UpdateLarpState;
end;
