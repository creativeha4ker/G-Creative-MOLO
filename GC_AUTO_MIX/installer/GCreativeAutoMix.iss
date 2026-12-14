#define MyAppName "G-Creative Auto Mix"
#define MyAppVersion "1.0.0"
#define MyAppPublisher "G-Creative"
#define MyPluginFolder "G-CREATIVE AUTO MIX.vst3"

[Setup]
AppId={{8E7A6A91-56E5-4D8C-9F9A-1C3B4D5E6F70}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\G-Creative\G-Creative Auto Mix
DisableProgramGroupPage=yes
ArchitecturesInstallIn64BitMode=x64
OutputDir=Output
OutputBaseFilename=G-Creative_Auto_Mix_Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
Uninstallable=yes

[Files]
Source: "..\..\build\GCreativeAutoMix_artefacts\Release\VST3\{#MyPluginFolder}\*"; DestDir: "{commoncf}\VST3\{#MyPluginFolder}"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf}\VST3\{#MyPluginFolder}"

[Messages]
WelcomeLabel1=Welcome to the G-Creative Auto Mix Setup Wizard
