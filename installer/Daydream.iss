[Setup]
AppName=Daydream
AppVersion=1.0.0
AppPublisher=Hanging Puppet Audio
DefaultDirName={autopf64}\Hanging Puppet Audio\Daydream
DefaultGroupName=Hanging Puppet Audio\Daydream
OutputDir=..\installer_out
OutputBaseFilename=Daydream-1.0.0-Windows-Setup
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
Compression=lzma2
SolidCompression=yes

[Components]
Name: "vst3"; Description: "VST3 Plugin (64-bit)"; Types: full compact custom
Name: "clap"; Description: "CLAP Plugin (64-bit)"; Types: full compact custom
Name: "docs"; Description: "User Manual (PDF)"; Types: full custom

[Files]
; VST3 bundle (recursive copy of the .vst3 folder)
Source: "..\build\Daydream_artefacts\Release\VST3\Daydream.vst3\*"; DestDir: "{commoncf64}\VST3\Hanging Puppet Audio\Daydream.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs

; CLAP plugin (single .clap binary)
Source: "..\build\Daydream_artefacts\Release\CLAP\Daydream.clap"; DestDir: "{commoncf64}\CLAP\Hanging Puppet Audio"; Components: clap; Flags: ignoreversion

; User Manual -> Program Files\Hanging Puppet Audio\Daydream
Source: "..\docs\Daydream User Manual.pdf"; DestDir: "{app}"; Components: docs; Flags: ignoreversion

[Run]
Filename: "{app}\Daydream User Manual.pdf"; Description: "Open User Manual"; Components: docs; Flags: postinstall shellexec skipifsilent unchecked