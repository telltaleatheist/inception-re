; The Windows installer for players who don't use the launcher: Inno Setup
; (jrsoftware.org, free), built by tools/build_package.py --installer from
; the package folder it has just staged:
;   iscc /DAppVersion=<version> /DDist=<package folder> /DStem=<Setup's name, no .exe> /O<out dir> tools\package\installer.iss
; It installs for this user by default into the BattleTech family folder,
; %LOCALAPPDATA%\Programs\BattleTech\Inception Rebuild (or where the other
; games are, battletech-root.txt), with a Start-menu shortcut (a desktop one
; ticked by default) and an uninstaller; for every user, into
; %ProgramFiles%\BattleTech, when asked. (re-kit's DESIGN.md, Where a
; game lives.) The copy of the game the setup makes goes into install\ beside
; the program; settings.ini, the imported text, the saves and the log live in
; %APPDATA%\BattleTech\Inception Rebuild. The uninstaller and every update
; leave both alone.
; No file of the original game is in the installer.
; The installer and the program carry the project's icon (ICONS.md).

#ifndef AppVersion
  #define AppVersion "dev"
#endif
#ifndef Dist
  #error Give /DDist=<the package folder> (build_package.py does).
#endif
; The AppId. This one is the release's, the same every version; a Setup twin (the Windows install checks) gives a
; stand-in (/DAppGuid=<GUID>) so it never touches a real install's registration.
#define ReleaseGuid "11AFD380-EF35-4002-81BC-7312A6971E0F"
#ifndef AppGuid
  #define AppGuid ReleaseGuid
#endif
#define AppIdBraced "{{" + AppGuid
#define UninstallName "{" + AppGuid + "}_is1"
#ifndef Stem
  #define Stem "Inception-Setup-v" + AppVersion
#endif

[Setup]
; This project's own AppId, the same every version: a new installer upgrades
; the old install in place.
AppId={#AppIdBraced}}
AppName=Inception Rebuild
AppVersion={#AppVersion}
AppVerName=Inception Rebuild {#AppVersion}
AppPublisher=Inception Rebuild (a fan project)
AppComments=A rebuild of BattleTech: The Crescent Hawk's Inception; it needs your own copy of the game (the DOS version 1.03 or the Amiga version 2.3).
; The folder: [Code] DefaultDir. The folder page every time, an upgrade's
; too: it offers the folder already installed to, unless that is an earlier
; version's default ({autopf}\Inception Rebuild), which moves into the family
; folder. A silent run with no /DIR (an earlier version's in-game update)
; stays where it is.
DefaultDirName={code:DefaultDir}
UsePreviousAppDir=no
DisableDirPage=no
DefaultGroupName=Inception Rebuild
DisableProgramGroupPage=yes
; For this user by default (no administrator rights); every user when picked
; in the first dialog or with /ALLUSERS. Over an earlier install the scope is
; that install's (every earlier version installed for every user): one
; install, one Add/Remove entry.
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog commandline
UsePreviousPrivileges=yes
; Not append (Inno's default): the list of an update would keep the entries of the version before, and those until
; BT-219 deleted data\ whole. What this list then lacks is removed by [Code], RemoveOurLeftovers.
UninstallLogMode=overwrite
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
SetupIconFile=chi.ico
UninstallDisplayIcon={app}\chi.exe
UninstallDisplayName=Inception Rebuild
; The Setup's file name without .exe: Inception-Setup-v<version> (build_package.py's setup_stem).
OutputBaseFilename={#Stem}
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
#if FileExists(AddBackslash(Dist) + "LICENSE")
LicenseFile={#Dist}\LICENSE
#endif

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Dirs]
; The original game's files the game sets up beside the program. The game runs
; unelevated, so in an all-users install every user may change it. The
; uninstaller removes it only when empty and never a link ([Code],
; RemoveOurLeftovers: Inno's own rule takes a link away); one holding files is
; removed only when the player says so ([Code], the last step).
Name: "{app}\install"; Permissions: users-modify; Flags: uninsneveruninstall; BeforeInstall: MarkEarly

[Files]
; The program last and no [InstallDelete], so a Setup stopped part way (a shutdown) leaves the old game, which updates
; again (docs/RELEASING.md, A Setup stopped part way). A file a version drops goes in RemoveEarlierFiles, by name.
Source: "{#Dist}\*"; DestDir: "{app}"; Excludes: "\chi.exe"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Dist}\chi.exe"; DestDir: "{app}"; Flags: ignoreversion
; The files the Setups before records installed, by name and sum, for an old install with no record ([Code],
; ClearOldInstall; the program's start reads the same table).
Source: "known-files.txt"; DestDir: "{tmp}"; Flags: dontcopy

[Icons]
Name: "{autoprograms}\Inception Rebuild"; Filename: "{app}\chi.exe"; WorkingDir: "{app}"; Comment: "The Crescent Hawk's Inception, rebuilt"
Name: "{autoprograms}\Inception Rebuild - Read me"; Filename: "{app}\README.txt"
Name: "{autodesktop}\Inception Rebuild"; Filename: "{app}\chi.exe"; WorkingDir: "{app}"; Comment: "The Crescent Hawk's Inception, rebuilt"; Tasks: desktopicon

[Run]
Filename: "{app}\chi.exe"; Description: "{cm:LaunchProgram,Inception Rebuild}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
; Nothing whole: a player's file may be in data\ or licenses\ (docs/RELEASING.md, Uninstalling). %APPDATA% stays too.
Type: dirifempty; Name: "{app}"

[Messages]
UninstalledAll=%1 was removed from your computer.%n%nYour settings, the imported text and saved games are kept in %APPDATA%\BattleTech\Inception Rebuild, and the copy of the game it set up in the install folder where it was installed (an earlier version's in that %APPDATA% folder). Delete them to remove them too. Your own copy of the game was never changed.

[CustomMessages]
RemoveGameFiles=Also remove the copy of the game it set up, in %1?%n%nYour own copy of the game is not there and is never changed.

[Code]
// The family folder (re-kit's DESIGN.md, Where a game lives): every game's
// folder in one family root, the one battletech-root.txt records, so each game
// installs beside the others. Shared by the three games' Setups, these names
// changed.
const
  GameKey = 'chi';
  GameFolder = 'Inception Rebuild';
  GameProgram = 'chi.exe';
  OldDefault = 'Inception Rebuild';  // what every earlier Setup defaulted to, under {autopf}
  UninstallKey = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{#UninstallName}';

var
  PreviousLooked: Boolean;
  PreviousDir: String;

{ --- Two self-contained pieces every game's Setup shares (2026-11-28: the same in MW3, PM, MW1 Rebuild, Inception,
  Revenge); copy them as they are. --- }

{ A UTF-8 file's text (the kit writes its records UTF-8 without a BOM). LoadStringFromFile hands over the bytes as an
  AnsiString, and UTF8Decode took them through the ANSI code page first, so every letter outside it became "?". Here
  Windows decodes the bytes themselves. False (Text '') when the file can't be read or isn't UTF-8; a BOM is dropped. }
function MultiByteToWideChar(CodePage, Flags: Cardinal; const Src: AnsiString; SrcLen: Integer; Dst: String; DstLen: Integer): Integer;
  external 'MultiByteToWideChar@kernel32.dll stdcall';

function ReadUtf8File(const Path: String; var Text: String): Boolean;
var
  Raw: AnsiString;
  N: Integer;
begin
  Text := '';
  Result := False;
  if not LoadStringFromFile(Path, Raw) then exit;
  if Length(Raw) = 0 then begin
    Result := True;
    exit;
  end;
  N := MultiByteToWideChar(65001, 8, Raw, Length(Raw), Text, 0);  { CP_UTF8, MB_ERR_INVALID_CHARS }
  if N <= 0 then exit;
  SetLength(Text, N);
  if MultiByteToWideChar(65001, 8, Raw, Length(Raw), Text, N) <> N then begin
    Text := '';
    exit;
  end;
  if Ord(Text[1]) = $FEFF then Delete(Text, 1, 1);
  Result := True;
end;

{ S without spaces, tabs and line ends at either end, by index: Inno's Trim takes text through the ANSI code page, so a
  path's letters outside it became '?' (bt dev 2, case 3c). Use it, never Trim, on anything that can hold a path. }
function TrimText(const S: String): String;
var
  A, B: Integer;
begin
  A := 1;
  B := Length(S);
  while (A <= B) and ((S[A] = ' ') or (S[A] = #9) or (S[A] = #13) or (S[A] = #10)) do A := A + 1;
  while (B >= A) and ((S[B] = ' ') or (S[B] = #9) or (S[B] = #13) or (S[B] = #10)) do B := B - 1;
  Result := Copy(S, A, B - A + 1);
end;

{ Whether Dir is a whole folder path Windows takes: a drive's (X:\...) or a share's (\\server\share...), no control
  character and none of < > " | ? *, and no colon past the drive's. }
function UsableFolderPath(const Dir: String): Boolean;
var
  I: Integer;
  C: Char;
begin
  Result := False;
  if Length(Dir) < 3 then exit;
  { Each character compared as itself: Pos(C, '...') takes a Char through the ANSI code page, so a letter outside it
    (日, Cyrillic on a Western one) became '?' and matched (bt dev 2, case 3c). }
  C := Dir[1];
  if not (((Copy(Dir, 2, 2) = ':\') and (((Ord(C) >= Ord('A')) and (Ord(C) <= Ord('Z'))) or ((Ord(C) >= Ord('a')) and (Ord(C) <= Ord('z'))))) or
          (Copy(Dir, 1, 2) = '\\')) then exit;
  for I := 1 to Length(Dir) do begin
    C := Dir[I];
    if (Ord(C) < 32) or (C = '<') or (C = '>') or (C = '"') or (C = '|') or (C = '?') or (C = '*') or ((C = ':') and (I <> 2)) then exit;
  end;
  Result := True;
end;

{ One copy per AppId: Inno reads only this run's own registry root (HKA), so a run the other way (for everyone when it
  is installed for just this user, or the reverse) would install a second copy with a second Apps entry. Refused with
  plain words (a box, unless silent; always logged) while that copy's folder is there. True: refused, stop. }
function RefuseOtherScope(const Game, KeyName: String): Boolean;
var
  Key, Dir, Now_, Then_: String;
  Found: Boolean;
begin
  Result := False;
  Key := 'Software\Microsoft\Windows\CurrentVersion\Uninstall\' + KeyName;
  if IsAdminInstallMode then
    Found := RegQueryStringValue(HKCU, Key, 'Inno Setup: App Path', Dir)
  else begin
    Found := IsWin64 and RegQueryStringValue(HKLM64, Key, 'Inno Setup: App Path', Dir);
    if not Found then Found := RegQueryStringValue(HKLM32, Key, 'Inno Setup: App Path', Dir);
  end;
  if not Found or (Dir = '') then exit;
  Dir := RemoveBackslashUnlessRoot(Dir);
  if IsAdminInstallMode then begin
    Then_ := 'just you';
    Now_ := 'everyone on this computer';
  end else begin
    Then_ := 'everyone on this computer';
    Now_ := 'just you';
  end;
  if not DirExists(Dir) then begin
    Log(Game + ' Setup: a registration for ' + Then_ + ' names ' + Dir + ', which is not there: not a copy, installed for ' + Now_);
    exit;
  end;
  Log(Game + ' Setup: already installed for ' + Then_ + ' in ' + Dir + ': this run for ' + Now_ + ' refused');
  if not WizardSilent then
    MsgBox(Game + ' is already installed for ' + Then_ + ', in ' + Dir + '.' + #13#10#13#10 +
           'Uninstall it first (Settings, Apps), or run this Setup again and install it for ' + Then_ + '.', mbError, MB_OK);
  Result := True;
end;

{ --- end of the shared pieces --- }

function SameDir(A, B: String): Boolean;
begin
  Result := (A <> '') and (B <> '') and (CompareText(RemoveBackslashUnlessRoot(A), RemoveBackslashUnlessRoot(B)) = 0);
end;

function RegisteredDir(Root: Integer; var Dir: String): Boolean;
var
  Found: String;
begin
  Result := RegQueryStringValue(Root, UninstallKey, 'Inno Setup: App Path', Found) and (Found <> '');
  if Result then Dir := Found;
end;

// The earlier install's folder, in either scope, "" for none.
function PreviousAppDir(): String;
begin
  if not PreviousLooked then begin
    PreviousLooked := True;
    PreviousDir := '';
    if not RegisteredDir(HKA, PreviousDir) then
      if not RegisteredDir(HKCU, PreviousDir) then
        if not RegisteredDir(HKLM64, PreviousDir) then
          RegisteredDir(HKLM32, PreviousDir);
  end;
  Result := PreviousDir;
end;

function IsOldDefault(Dir: String): Boolean;
begin
  Result := SameDir(Dir, ExpandConstant('{commonpf64}\') + OldDefault) or
            SameDir(Dir, ExpandConstant('{commonpf32}\') + OldDefault) or
            SameDir(Dir, ExpandConstant('{userpf}\') + OldDefault);
end;

function DirGiven(): Boolean;
var
  I: Integer;
begin
  Result := False;
  for I := 1 to ParamCount do
    if CompareText(Copy(ParamStr(I), 1, 5), '/DIR=') = 0 then Result := True;
end;

function FamilyRecord(): String;
begin
  Result := ExpandConstant('{userappdata}\BattleTech\battletech-root.txt');
end;

// battletech-root.txt's root and scope (key=value lines, unknown keys ignored).
function RecordedRoot(var Scope: String): String;
var
  Text, Line, Key: String;
  Cut, Eq: Integer;
begin
  Result := '';
  Scope := '';
  if not ReadUtf8File(FamilyRecord(), Text) then exit;
  StringChangeEx(Text, #13#10, #10, True);
  Text := Text + #10;
  while Text <> '' do begin
    Cut := Pos(#10, Text);
    Line := Copy(Text, 1, Cut - 1);
    Delete(Text, 1, Cut);
    Eq := Pos('=', Line);
    if Eq > 0 then begin
      Key := TrimText(Copy(Line, 1, Eq - 1));
      if Key = 'root' then Result := TrimText(Copy(Line, Eq + 1, MaxInt))
      else if Key = 'scope' then Scope := TrimText(Copy(Line, Eq + 1, MaxInt));
    end;
  end;
end;

// The root a new install goes in: the recorded one while it is there or can be
// made again and is of this install's scope (never a per-user root for every
// user, never an all-users root for this user alone); else the default.
function FamilyRoot(): String;
var
  Scope: String;
begin
  Result := RecordedRoot(Scope);
  if (Result <> '') and not UsableFolderPath(Result) then begin
    Log(GameFolder + ' Setup: battletech-root.txt names ' + Result + ', not a folder path: the default family folder is used');
    Result := '';
  end;
  if (Result <> '') and not (DirExists(Result) or DirExists(ExtractFileDir(RemoveBackslashUnlessRoot(Result)))) then Result := '';
  if IsAdminInstallMode() and (Scope <> 'all') then Result := '';
  if not IsAdminInstallMode() and (Scope = 'all') then Result := '';
  if Result = '' then begin
    if IsAdminInstallMode() then Result := ExpandConstant('{commonpf}\BattleTech')
    else Result := ExpandConstant('{userpf}\BattleTech');
  end;
end;

function DefaultDir(Param: String): String;
var
  Previous: String;
begin
  Previous := PreviousAppDir();
  // An earlier version's in-game update runs this silently and restarts the
  // program from where it was: it stays there; its next update moves it.
  if WizardSilent() and not DirGiven() and (Previous <> '') then begin
    Result := Previous;
    exit;
  end;
  // A folder the player picked stays; an earlier default moves.
  if (Previous <> '') and not IsOldDefault(Previous) then begin
    Result := Previous;
    exit;
  end;
  Result := AddBackslash(FamilyRoot()) + GameFolder;
end;

procedure WriteUtf8(FileName: String; Lines: TArrayOfString);
var
  Temp: String;
begin
  Temp := FileName + '.new';
  if SaveStringsToUTF8FileWithoutBOM(Temp, Lines, False) then begin
    DeleteFile(FileName);
    if not RenameFile(Temp, FileName) then DeleteFile(Temp);
  end;
end;

// The game's own mark in Dir: rebuild-game-folder.txt (re-kit's
// game_folder.h) with a game=<this game> line. The launcher writes it, so does
// this Setup, and an uninstall that kept the copy of the game keeps it.
function MarkedForUs(const Dir: String): Boolean;
var
  Lines: TArrayOfString;
  I: Integer;
begin
  Result := False;
  if not LoadStringsFromFile(AddBackslash(Dir) + 'rebuild-game-folder.txt', Lines) then exit;
  for I := 0 to GetArrayLength(Lines) - 1 do
    if TrimText(Lines[I]) = 'game=' + GameKey then Result := True;
end;

function HoldsAnything(const Dir: String): Boolean;
var
  F: TFindRec;
begin
  Result := False;
  if not FindFirst(AddBackslash(Dir) + '*', F) then exit;
  try
    repeat
      if (F.Name <> '.') and (F.Name <> '..') then Result := True;
    until Result or not FindNext(F);
  finally
    FindClose(F);
  end;
end;

// --- The old-installs pass, from mech3-re's tools/windows/installer.iss and the Remake's (2026-11-29). ---
var
  Notes: String;

procedure Say(const S: String);
begin
  Log(GameFolder + ' Setup: ' + S);
end;

// Said in the log and on the finish page.
procedure Note(const S: String);
begin
  Say(S);
  if Notes <> '' then Notes := Notes + #13#10#13#10;
  Notes := Notes + S;
end;

// A segment Windows reads as the folder itself or its parent: only dots, spaces and tabs, or empty.
function DotsOnly(const Part: String): Boolean;
var
  I: Integer;
begin
  Result := True;
  for I := 1 to Length(Part) do
    if (Part[I] <> '.') and (Part[I] <> ' ') and (Part[I] <> #9) then Result := False;
end;

// A record's path that stays inside its folder: relative ('/' made '\'), no drive, UNC, leading separator, ':' or
// dots-only segment.
function SafeRel(var Rel: String): Boolean;
var
  Rest, Part: String;
  I: Integer;
begin
  StringChangeEx(Rel, '/', '\', True);
  Result := (Rel <> '') and (Rel[1] <> '\') and (Pos(':', Rel) = 0);
  Rest := Rel + '\';
  while Result and (Rest <> '') do begin
    I := Pos('\', Rest);
    Part := Copy(Rest, 1, I - 1);
    Rest := Copy(Rest, I + 1, MaxInt);
    if DotsOnly(Part) then Result := False;
  end;
  if not Result then Say('skipped a line of rebuild-files.sha256 that leaves its folder: ' + Rel);
end;

// Dir holds nothing but our mark.
function OnlyMarkLeft(const Dir: String): Boolean;
var
  F: TFindRec;
begin
  Result := True;
  if FindFirst(AddBackslash(Dir) + '*', F) then
    try
      repeat
        if (F.Name <> '.') and (F.Name <> '..') and (CompareText(F.Name, 'rebuild-game-folder.txt') <> 0) then begin
          Result := False;
          break;
        end;
      until not FindNext(F);
    finally
      FindClose(F);
    end;
end;

// Old installs no uninstaller points to (re-kit docs/plan-old-installs.md; the kit's clear_old_installs at the
// game's start is the same rule). A folder is cleared only when it is not this install's, not a registered
// InstallLocation of this AppId or the release's, a real folder (never a link or junction), and holds Inno's
// unins000.dat or .exe: a zip copy, our mark alone or the player's folder never qualifies. Only what we shipped there
// goes, each file only while its SHA-256 is the one we shipped: the lines of its rebuild-files.sha256, else (a Setup
// before records) known-files.txt beside this script. Never a file in install\ (the player's copy of
// the game). A changed file stays and is said on the finish page; a folder cleared whole is said in the log only.
function IsLinkOrJunction(const Dir: String): Boolean;
var
  F: TFindRec;
begin
  Result := True;
  if not FindFirst(RemoveBackslash(Dir), F) then exit;
  try
    Result := (F.Attributes and $400) <> 0;  // FILE_ATTRIBUTE_REPARSE_POINT
  finally
    FindClose(F);
  end;
end;

function IsRegisteredAt(const Dir, KeyName: String): Boolean;
var
  Key, Loc: String;
begin
  Key := 'Software\Microsoft\Windows\CurrentVersion\Uninstall\' + KeyName;
  Result := False;
  if RegQueryStringValue(HKCU, Key, 'InstallLocation', Loc) and (CompareText(RemoveBackslash(Loc), Dir) = 0) then Result := True;
  if RegQueryStringValue(HKLM32, Key, 'InstallLocation', Loc) and (CompareText(RemoveBackslash(Loc), Dir) = 0) then Result := True;
  if IsWin64 and RegQueryStringValue(HKLM64, Key, 'InstallLocation', Loc) and (CompareText(RemoveBackslash(Loc), Dir) = 0) then Result := True;
end;

// Where earlier Setups' folders are looked for: Program Files (64- and 32-bit) or the user's Programs ('pf64', 'pf32',
// 'userpf'). A Setup twin (a stand-in AppId) looks only under /DOldInstallsRoot=<scratch>\<kind>, and nowhere
// without it, so a check never touches a real install; '' is none.
function OldParent(const Kind: String): String;
begin
#if AppGuid == ReleaseGuid
  if Kind = 'pf64' then Result := ExpandConstant('{commonpf64}')
  else if Kind = 'pf32' then Result := ExpandConstant('{commonpf32}')
  else Result := ExpandConstant('{userpf}');
#else
  #ifdef OldInstallsRoot
  Result := '{#OldInstallsRoot}\' + Kind;
  #else
  Result := '';
  #endif
#endif
end;

// Proven: the folder this AppId's own registration named before this install (its Setup's, uninstaller or not).
function IsOldInstall(const Dir: String; Proven: Boolean): Boolean;
begin
  Result := DirExists(Dir) and not SameDir(Dir, ExpandConstant('{app}')) and
            not IsRegisteredAt(Dir, '{#UninstallName}') and
            not IsRegisteredAt(Dir, '{' + '{#ReleaseGuid}' + '}_is1') and
            not IsLinkOrJunction(Dir) and
            (Proven or FileExists(AddBackslash(Dir) + 'unins000.dat') or FileExists(AddBackslash(Dir) + 'unins000.exe'));
end;

// install\: never followed (the player's copy of the game).
function PlayersPart(const Rel: String): Boolean;
var
  First: String;
begin
  First := Rel;
  if Pos('\', First) > 0 then First := Copy(First, 1, Pos('\', First) - 1);
  Result := (CompareText(First, 'install') = 0);
end;

function SumOf(const Path: String): String;
begin
  Result := '';
  try
    Result := Lowercase(GetSHA256OfFile(Path));
  except
    Result := '';
  end;
end;

// Rel in Dir when its sum is Sum: 1 removed (then the folders it leaves empty), 2 ours but not removable (no rights),
// 0 not ours, not there, or reached through a link (never followed).
function RemoveIfOurs(const Dir, Rel, Sum: String): Integer;
var
  Path, Up: String;
begin
  Result := 0;
  Path := AddBackslash(Dir) + Rel;
  if not FileExists(Path) or IsLinkOrJunction(Path) then exit;
  Up := ExtractFileDir(Path);
  while Length(Up) > Length(Dir) do begin
    if IsLinkOrJunction(Up) then begin
      Say(Rel + ': reached through a link, not followed');
      exit;
    end;
    Up := ExtractFileDir(Up);
  end;
  if SumOf(Path) <> Lowercase(Sum) then exit;
  if not DeleteFile(Path) then begin
    Result := 2;
    exit;
  end;
  Result := 1;
  Up := ExtractFileDir(Path);
  while (Length(Up) > Length(Dir)) and RemoveDir(Up) do Up := ExtractFileDir(Up);
end;

procedure ClearOldInstall(const Dir: String; Proven: Boolean);
var
  Text, Rel, Sum, Kept: String;
  Lines, Done: TStringList;
  I, Gone, Stayed, Refused: Integer;
  ByTable: Boolean;
begin
  if not IsOldInstall(Dir, Proven) then exit;
  Gone := 0;
  Stayed := 0;
  Refused := 0;
  Kept := '';
  // A record there that can't be read (no rights, or not UTF-8): left, never taken for a record-less release.
  if FileExists(AddBackslash(Dir) + 'rebuild-files.sha256') and not ReadUtf8File(AddBackslash(Dir) + 'rebuild-files.sha256', Text) then begin
    Note('The earlier ' + GameFolder + ' folder ' + Dir + ' could not be read; it was left there.');
    exit;
  end;
  ByTable := not FileExists(AddBackslash(Dir) + 'rebuild-files.sha256');
  if ByTable then begin
    ExtractTemporaryFile('known-files.txt');
    if not ReadUtf8File(ExpandConstant('{tmp}\known-files.txt'), Text) then begin
      Say('the known-files table could not be read: ' + Dir + ' left there');
      exit;
    end;
  end;
  Lines := TStringList.Create;
  Done := TStringList.Create;
  try
    Lines.Text := Text;
    for I := 0 to Lines.Count - 1 do begin
      if (Length(Lines[I]) < 67) or (Lines[I][1] = '#') then continue;
      Sum := Copy(Lines[I], 1, 64);
      Rel := TrimText(Copy(Lines[I], 66, MaxInt));  // "<64 hex>  <path>"
      if (Rel <> '') and (Rel[1] = '*') then Rel := Copy(Rel, 2, MaxInt);
      if (Rel = '') or not SafeRel(Rel) then continue;
      if PlayersPart(Rel) then begin
        Say(Rel + ': in the player''s folders, never removed');
        continue;
      end;
      if Done.IndexOf(Lowercase(Rel)) >= 0 then continue;
      case RemoveIfOurs(Dir, Rel, Sum) of
        1: begin
             Gone := Gone + 1;
             Done.Add(Lowercase(Rel));
           end;
        2: begin
             Refused := Refused + 1;
             Done.Add(Lowercase(Rel));
           end;
      end;
    end;
    // What we shipped that is still there (changed since): said. The table lists a name once per sum, so a file is
    // kept only when none of its sums matched.
    for I := 0 to Lines.Count - 1 do begin
      if (Length(Lines[I]) < 67) or (Lines[I][1] = '#') then continue;
      Rel := TrimText(Copy(Lines[I], 66, MaxInt));
      if (Rel <> '') and (Rel[1] = '*') then Rel := Copy(Rel, 2, MaxInt);
      if (Rel = '') or not SafeRel(Rel) or PlayersPart(Rel) or (Done.IndexOf(Lowercase(Rel)) >= 0) then continue;
      if FileExists(AddBackslash(Dir) + Rel) then begin
        Done.Add(Lowercase(Rel));
        Stayed := Stayed + 1;
        if Stayed <= 5 then begin
          if Kept <> '' then Kept := Kept + ', ';
          Kept := Kept + Rel;
        end;
      end;
    end;
  finally
    Lines.Free;
    Done.Free;
  end;
  if Refused > 0 then begin
    // The record, unins000.* and the mark stay, so the game's start finds the folder and tries again.
    Note('The earlier ' + GameFolder + ' folder ' + Dir + ' can''t be cleared without an administrator; the game will try again at its next start.');
    exit;
  end;
  if not ByTable then DeleteFile(AddBackslash(Dir) + 'rebuild-files.sha256');
  DeleteFile(AddBackslash(Dir) + 'unins000.exe');
  DeleteFile(AddBackslash(Dir) + 'unins000.dat');
  DeleteFile(AddBackslash(Dir) + 'unins000.msg');
  // The mark goes only with the folder: one still holding anything keeps it (the game's start finds the folder by it).
  if not HoldsAnything(Dir) or (OnlyMarkLeft(Dir) and MarkedForUs(Dir) and DeleteFile(AddBackslash(Dir) + 'rebuild-game-folder.txt')) then RemoveDir(Dir);
  if ByTable then Say(Dir + ': by name and sum, no record');
  if not DirExists(Dir) then Say('The earlier ' + GameFolder + ' folder ' + Dir + ' was removed (' + IntToStr(Gone) + ' files).')
  else if Stayed > 0 then begin
    if Stayed > 5 then Kept := Kept + ', and ' + IntToStr(Stayed - 5) + ' more';
    Note('The earlier ' + GameFolder + ' folder ' + Dir + ' was cleared; these files in it were changed since and stayed: ' + Kept + '.');
  end else
    Note('The earlier ' + GameFolder + ' folder ' + Dir + ' was cleared; what is left in it is yours and stayed.');
end;

// An earlier Setup's folder by OldParent (the real places, or a twin's stand-ins): the old default under a base, or
// the family folder's under it.
function IsOldPlace(const Dir: String): Boolean;
var
  K: Integer;
  P: String;
begin
  Result := False;
  if CompareText(ExtractFileName(RemoveBackslash(Dir)), OldDefault) <> 0 then exit;
  for K := 0 to 2 do begin
    case K of 0: P := OldParent('pf64'); 1: P := OldParent('pf32'); else P := OldParent('userpf'); end;
    if (P <> '') and (SameDir(ExtractFileDir(RemoveBackslash(Dir)), P) or SameDir(ExtractFileDir(RemoveBackslash(Dir)), P + '\BattleTech')) then Result := True;
  end;
end;

// The folders the Setups used (the program's start is to look in the same ones, the old-installs wiring): the old
// default under each base, and the family folder's since, in both scopes.
procedure ClearOldInstalls();
var
  P: String;
  K: Integer;
begin
  for K := 0 to 2 do begin
    case K of 0: P := OldParent('pf64'); 1: P := OldParent('pf32'); else P := OldParent('userpf'); end;
    if P <> '' then begin
      ClearOldInstall(P + '\' + OldDefault, False);
      ClearOldInstall(P + '\BattleTech\' + OldDefault, False);
    end;
  end;
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  if (CurPageID = wpFinished) and (Notes <> '') then
    WizardForm.FinishedLabel.Caption := WizardForm.FinishedLabel.Caption + #13#10#13#10 + Notes;
end;

// --- A Setup stopped part way (docs/RELEASING.md); the same in every game's Setup but the folders and files named. ---
var
  FolderPassed: String;  // the folder NextButtonClick's check let through
  EarlyMark, Installed: Boolean;
  EarlyRootHad: Boolean;

procedure WriteGameMark(const Dir: String);
var
  Mark: TArrayOfString;
begin
  // re-kit's game_folder.h, its words
  SetArrayLength(Mark, 2);
  Mark[0] := '# A game''s folder, made by a rebuild''s launcher or the game''s setup: its program and its game files.';
  Mark[1] := 'game=' + GameKey;
  WriteUtf8(AddBackslash(Dir) + 'rebuild-game-folder.txt', Mark);
end;

// Before the first file, so the next Setup knows a stopped first install's folder. It names the game, no version.
procedure MarkEarly();
var
  App: String;
begin
  App := ExpandConstant('{app}');
  if EarlyMark or not SameDir(App, FolderPassed) or FileExists(AddBackslash(App) + 'rebuild-game-folder.txt') then exit;
  EarlyMark := True;
  WriteGameMark(App);
end;

// A Setup that failed and took its files back: the mark goes too, and the folders only it kept.
procedure TakeEarlyMarkBack();
var
  App: String;
begin
  if not EarlyMark or Installed then exit;
  App := RemoveBackslashUnlessRoot(ExpandConstant('{app}'));
  if not OnlyMarkLeft(App) then exit;
  DeleteFile(AddBackslash(App) + 'rebuild-game-folder.txt');
  if RemoveDir(App) and not EarlyRootHad then RemoveDir(ExtractFileDir(App));
end;

// Inno's name for a file it is writing: is-<5 to 10 letters and digits>.tmp.
function StoppedName(const Name: String): Boolean;
var
  I: Integer;
begin
  Result := False;
  if (Length(Name) < 12) or (Length(Name) > 17) or (Copy(Name, 1, 3) <> 'is-') or (Copy(Name, Length(Name) - 3, 4) <> '.tmp') then exit;
  for I := 4 to Length(Name) - 4 do
    if not (((Name[I] >= '0') and (Name[I] <= '9')) or ((Name[I] >= 'A') and (Name[I] <= 'Z'))) then exit;
  Result := True;
end;

procedure RemoveStoppedIn(const Dir: String; Deep: Boolean);
var
  F: TFindRec;
begin
  if not FindFirst(Dir + '\*', F) then exit;
  try
    repeat
      if F.Attributes and FILE_ATTRIBUTE_REPARSE_POINT <> 0 then continue;
      if F.Attributes and FILE_ATTRIBUTE_DIRECTORY <> 0 then begin
        if Deep and (F.Name <> '.') and (F.Name <> '..') then RemoveStoppedIn(Dir + '\' + F.Name, True);
      end else if StoppedName(F.Name) then begin
        if DeleteFile(Dir + '\' + F.Name) then Log(GameFolder + ' Setup: a stopped Setup''s file removed: ' + Dir + '\' + F.Name)
        else Log(GameFolder + ' Setup: a stopped Setup''s file could not be removed: ' + Dir + '\' + F.Name);
      end;
    until not FindNext(F);
  finally
    FindClose(F);
  end;
end;

// The program's own folders, never install\ or another the player fills.
procedure RemoveStoppedFiles();
var
  App: String;
begin
  App := RemoveBackslash(ExpandConstant('{app}'));
  RemoveStoppedIn(App, False);
  RemoveStoppedIn(App + '\data', True);
  RemoveStoppedIn(App + '\licenses', True);
end;

// A stopped first install's uninstaller has an empty list (Inno fills it last): it can't run, and Inno would put a
// second one beside it. Before an install only; a list there whose size can't be read is a good one.
procedure RemoveDeadUninstaller();
var
  Un: String;
  ListSize: Integer;
begin
  Un := RemoveBackslash(ExpandConstant('{app}')) + '\unins000';
  if not FileExists(Un + '.exe') then exit;
  if FileExists(Un + '.dat') and (not FileSize(Un + '.dat', ListSize) or (ListSize <> 0)) then exit;
  if not DeleteFile(Un + '.exe') then exit;
  DeleteFile(Un + '.dat');
  Log(GameFolder + ' Setup: a stopped Setup''s uninstaller without its list removed');
end;

// Files earlier versions shipped and this one doesn't, each by its exact name, once this version is all in. None: no
// release since 0.1.0 dropped one. Never a folder whole: a player's file may be in it.
procedure RemoveEarlierFiles();
begin
end;

// Never into a folder holding someone else's files (the original game's own
// folder often has this game's name), as MW3's Setup does. Taken: the folder
// this game is installed in now, one with its mark, an empty one, a new one.
// Refused with a box a silent run (/SUPPRESSMSGBOXES) answers itself, as a
// plain MsgBox waits for ever under /VERYSILENT with /DIR at such a folder;
// always logged. False on a silent run ends it with an error.
function NextButtonClick(CurPageID: Integer): Boolean;
var
  Dir: String;
begin
  Result := True;
  if CurPageID <> wpSelectDir then exit;
  Dir := RemoveBackslashUnlessRoot(WizardDirValue());
  if SameDir(Dir, PreviousAppDir()) or MarkedForUs(Dir) or not HoldsAnything(Dir) then begin
    FolderPassed := Dir;
    exit;
  end;
  Log(GameFolder + ' Setup: refused: ' + Dir + ' already holds files that are not this game''s');
  SuppressibleMsgBox(Dir + ' already holds files that are not this game''s (perhaps the original game''s own folder). ' +
                     'Pick another folder, or an empty one; ' + AddBackslash(FamilyRoot()) + GameFolder + ' is the usual one.',
                     mbError, MB_OK, IDOK);
  Result := False;
end;

function InitializeSetup(): Boolean;
begin
  Result := True;
  if RefuseOtherScope(GameFolder, '{#UninstallName}') then begin
    Result := False;
    exit;
  end;
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Root: TArrayOfString;
  App: String;
begin
  if CurStep = ssInstall then begin
    EarlyRootHad := DirExists(ExtractFileDir(RemoveBackslashUnlessRoot(ExpandConstant('{app}'))));
    RemoveStoppedFiles();
    RemoveDeadUninstaller();
  end;
  if CurStep <> ssPostInstall then exit;
  Installed := True;
  App := ExpandConstant('{app}');
  if FileExists(AddBackslash(App) + GameProgram) then RemoveEarlierFiles();
  // The game's mark, and the family root.
  WriteGameMark(App);
  SetArrayLength(Root, 4);
  Root[0] := 'root=' + ExtractFileDir(RemoveBackslashUnlessRoot(App));
  if IsAdminInstallMode() then Root[1] := 'scope=all' else Root[1] := 'scope=user';
  Root[2] := 'by=' + GameKey;
  Root[3] := 'at=' + GetDateTimeString('yyyy-mm-dd', '-', ':');
  ForceDirectories(ExtractFileDir(FamilyRecord()));
  WriteUtf8(FamilyRecord(), Root);
  // The previous install's folder, now installed elsewhere, when it is an earlier Setup's place (its registration is
  // the proof, uninstaller or not); then every earlier Setup's folder no uninstaller points to.
  if (PreviousAppDir() <> '') and IsOldPlace(PreviousAppDir()) then ClearOldInstall(RemoveBackslash(PreviousAppDir()), True);
  ClearOldInstalls();
end;

procedure DeinitializeSetup();
begin
  TakeEarlyMarkBack();
end;

// Folders of the package's left empty: Inno removes only those its last Setup made. One holding a player's file stays.
procedure RemoveEmptyIn(const Dir: String);
var
  F: TFindRec;
begin
  if not FindFirst(Dir, F) then exit;
  try
    if F.Attributes and FILE_ATTRIBUTE_REPARSE_POINT <> 0 then exit;
  finally
    FindClose(F);
  end;
  if FindFirst(Dir + '\*', F) then
    try
      repeat
        if (F.Attributes and FILE_ATTRIBUTE_DIRECTORY <> 0) and (F.Name <> '.') and (F.Name <> '..') then RemoveEmptyIn(Dir + '\' + F.Name);
      until not FindNext(F);
    finally
      FindClose(F);
    end;
  RemoveDir(Dir);
end;

// What the uninstaller's list may lack (UninstallLogMode): the folders, and a desktop shortcut to this copy an earlier
// Setup made and the last one was told not to. An install\ the player made a link stays.
procedure RemoveOurLeftovers();
var
  App, Link: String;
  Shell: Variant;
begin
  App := RemoveBackslash(ExpandConstant('{app}'));
  RemoveEmptyIn(App + '\data');
  RemoveEmptyIn(App + '\licenses');
  if not IsLinkOrJunction(App + '\install') then RemoveDir(App + '\install');
  Link := ExpandConstant('{autodesktop}\Inception Rebuild.lnk');
  if not FileExists(Link) then exit;
  try
    Shell := CreateOleObject('WScript.Shell');
    if CompareText(Shell.CreateShortcut(Link).TargetPath, App + '\' + GameProgram) = 0 then DeleteFile(Link);
  except
    Log(GameFolder + ' uninstall: ' + Link + ' could not be read: ' + GetExceptionMessage);
  end;
end;

// The folder's marks go with the folder. With a player's file left in it the game's mark stays: without it the next
// Setup would refuse the folder.
procedure RemoveMarks();
var
  App: String;
begin
  App := RemoveBackslash(ExpandConstant('{app}'));
  if not DirExists(App) then exit;
  DeleteFile(App + '\rebuild-game-folder.txt');
  DeleteFile(App + '\rebuild-games.txt');
  if not RemoveDir(App) then WriteGameMark(App);
end;

// The copy of the game the setup made is kept unless the player asks, once,
// in an uninstall with a player at it (default No); a silent uninstall keeps it.
// The marks stay with a kept copy (they keep it found); with no copy they go.
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Install: String;
begin
  if CurUninstallStep = usUninstall then begin
    RemoveStoppedFiles();
    RemoveEarlierFiles();
  end;
  if CurUninstallStep <> usPostUninstall then exit;
  RemoveOurLeftovers();
  Install := ExpandConstant('{app}\install');
  if not DirExists(Install) then begin
    RemoveMarks();
    exit;
  end;
  if UninstallSilent() then exit;
  if MsgBox(FmtMessage(CustomMessage('RemoveGameFiles'), [Install]), mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES then begin
    DelTree(Install, True, True, True);
    RemoveMarks();
  end;
end;
