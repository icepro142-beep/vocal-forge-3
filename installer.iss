[Setup]
AppName=MUSIC Vocal Forge
AppVersion=0.2.0
AppId={{6B1E5D1A-4C2B-4F3A-9E57-0A1D6E2F7C11}
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputDir=Output
OutputBaseFilename=MUSIC-Vocal-Forge-Setup
Compression=lzma
PrivilegesRequired=admin
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
[Files]
Source: "dist\MUSIC Vocal Forge.vst3\*"; DestDir: "{commoncf64}\VST3\MUSIC Vocal Forge.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
