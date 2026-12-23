[Setup]
AppName=SPX90 DSP
AppVersion=2.1.0
AppPublisher=SPX90 DSP Audio
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
OutputDir=dist_win
OutputBaseFilename=SPX90_DSP_v2.1.0_Windows_Setup
SetupIconFile=Assets\SPX90_Icon_1024.png
Compression=lzma2
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64compatible

[Types]
Name: "full"; Description: "Installation complete (VST3 + Application Standalone)"
Name: "vst3only"; Description: "Plugin VST3 uniquement"
Name: "custom"; Description: "Installation personnalisee"; Flags: iscustom

[Components]
Name: "vst3"; Description: "Plugin VST3 (64-bit)"; Types: full vst3only custom; Flags: fixed
Name: "standalone"; Description: "Application autonome (SPX90_DSP.exe)"; Types: full custom

[Files]
Source: "build_win\SPX90_DSP_artefacts\Release\VST3\SPX90_DSP.vst3\*"; DestDir: "{commoncf64}\VST3\SPX90_DSP.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "build_win\SPX90_DSP_artefacts\Release\Standalone\SPX90_DSP.exe"; DestDir: "{autopf64}\SPX90 DSP"; Components: standalone; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\SPX90 DSP"; Filename: "{autopf64}\SPX90 DSP\SPX90_DSP.exe"; Components: standalone
Name: "{autodesktop}\SPX90 DSP"; Filename: "{autopf64}\SPX90 DSP\SPX90_DSP.exe"; Components: standalone; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Creer un raccourci sur le Bureau"; Components: standalone
