; The installer of Polar Pins. It needs Inno Setup 7. tools\make_installer.ps1 builds it
; and passes these in:
;
;   /DAppVersion=1.2.3 or 1.2.3-suffix
;   /DProgram=the PolarPins.exe to install
;
; It installs for the current user without asking for administrator rights. The program
; keeps nothing in its own folder, and its startup entry is of the user, too.

#ifndef AppVersion
  #error AppVersion is not set. Use tools\make_installer.ps1
#endif
#ifndef Program
  #error Program is not set. Use tools\make_installer.ps1
#endif

; The version in the properties of a file may have nothing but numbers.
#define Dash Pos("-", AppVersion)
#if Dash > 0
  #define NumericVersion Copy(AppVersion, 1, Dash - 1)
#else
  #define NumericVersion AppVersion
#endif

[Setup]
; Never change the id: it is how an update finds what it has to replace.
AppId={{A3BD2CFC-CAE6-4989-92C2-D75B80002263}
AppName=Polar Pins
AppVersion={#AppVersion}
AppVerName=Polar Pins {#AppVersion}
AppPublisher=Vladimir Shylov
AppPublisherURL=https://polarpins.com
AppSupportURL=https://polarpins.com
AppUpdatesURL=https://polarpins.com
AppCopyright=Copyright (c) 2026 Vladimir Shylov
VersionInfoVersion={#NumericVersion}
VersionInfoProductTextVersion={#AppVersion}
VersionInfoDescription=Polar Pins Setup

PrivilegesRequired=lowest
DefaultDirName={autopf}\Polar Pins
DisableProgramGroupPage=yes
DisableDirPage=auto
; As in src\app\app.manifest and README.md: 64-bit Windows 10 version 1703, the oldest that has
; what the program imports (docs\decisions\0038-windows-10-from-version-1703.md).
MinVersion=10.0.15063
SetupArchitecture=x64
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; The code below closes the program. It saves what it has to on the way.
CloseApplications=no

OutputDir={#SourcePath}..\..\dist
OutputBaseFilename=polarpins-{#AppVersion}-x64-setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern dynamic
; Not LicenseFile, which makes the user accept the terms. Section 9 of the GPL says that
; nobody has to accept it to receive or run a copy.
InfoBeforeFile={#SourcePath}..\..\NOTICE.txt
SetupIconFile={#SourcePath}..\..\resources\app.ico
WizardSmallImageFile={#SourcePath}wizard.png
; Without it the dark theme shows a picture of Inno Setup. The corners of this one are clear.
WizardSmallImageFileDynamicDark={#SourcePath}wizard.png
UninstallDisplayName=Polar Pins
UninstallDisplayIcon={app}\PolarPins.exe

; The languages of the program, see resources\languages. Setup offers the one of Windows: the
; language with the same number, or else the first here that is the same language of another
; country. So English comes first, for every Windows that has none of them, and Portuguese as
; in Portugal before that of Brazil, for every other country, as in the program. Setup itself
; does not offer Simplified Chinese on a Windows in Traditional Chinese.
[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "cs"; MessagesFile: "compiler:Languages\Czech.isl"
Name: "de"; MessagesFile: "compiler:Languages\German.isl"
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "fr"; MessagesFile: "compiler:Languages\French.isl"
Name: "it"; MessagesFile: "compiler:Languages\Italian.isl"
Name: "ja"; MessagesFile: "compiler:Languages\Japanese.isl"
Name: "ko"; MessagesFile: "compiler:Languages\Korean.isl"
Name: "pl"; MessagesFile: "compiler:Languages\Polish.isl"
Name: "pt"; MessagesFile: "compiler:Languages\Portuguese.isl"
Name: "pt_BR"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "ru"; MessagesFile: "compiler:Languages\Russian.isl"
Name: "uk"; MessagesFile: "compiler:Languages\Ukrainian.isl"
Name: "zh_CN"; MessagesFile: "compiler:Languages\ChineseSimplified.isl"

; The fonts that the language files of the program name, see decision 0034. Without them, a
; Windows in English without Meiryo UI drew Japanese in MS UI Gothic, not smoothed, and a
; Chinese word in two fonts. Korean looked the same with Malgun Gothic and without it.
[LangOptions]
ja.DialogFontName=Yu Gothic UI
ja.WelcomeFontName=Yu Gothic UI
zh_CN.DialogFontName=Microsoft YaHei UI
zh_CN.WelcomeFontName=Microsoft YaHei UI

; The terms themselves are in English in every language, and the texts say so.
[Messages]
en.WizardInfoBefore=License
en.InfoBeforeLabel=Polar Pins is free software under the GNU General Public License, version 3 only.
en.InfoBeforeClickLabel=You may use, change and share it on the terms below. There is no warranty. The full text of the license will be in LICENSE.txt, in the folder of the program.
cs.WizardInfoBefore=Licence
cs.InfoBeforeLabel=Polar Pins je svobodný software pod licencí GNU General Public License, pouze ve verzi 3.
cs.InfoBeforeClickLabel=Můžete ho používat, měnit a šířit za níže uvedených podmínek (jsou v angličtině). Neposkytuje se žádná záruka. Úplný text licence bude v souboru LICENSE.txt ve složce programu.
de.WizardInfoBefore=Lizenz
de.InfoBeforeLabel=Polar Pins ist freie Software unter der GNU General Public License, ausschließlich Version 3.
de.InfoBeforeClickLabel=Sie dürfen das Programm zu den folgenden Bedingungen (in englischer Sprache) verwenden, ändern und weitergeben. Es besteht keine Gewährleistung. Der vollständige Text der Lizenz wird als LICENSE.txt im Ordner des Programms liegen.
es.WizardInfoBefore=Licencia
es.InfoBeforeLabel=Polar Pins es software libre bajo la Licencia Pública General de GNU, únicamente en su versión 3.
es.InfoBeforeClickLabel=Puede usarlo, modificarlo y compartirlo según los términos siguientes (están en inglés). No hay ninguna garantía. El texto completo de la licencia estará en LICENSE.txt, en la carpeta del programa.
fr.WizardInfoBefore=Licence
fr.InfoBeforeLabel=Polar Pins est un logiciel libre sous la licence publique générale GNU, version 3 uniquement.
fr.InfoBeforeClickLabel=Vous pouvez l’utiliser, le modifier et le partager selon les conditions ci-dessous (elles sont en anglais). Il est fourni sans aucune garantie. Le texte complet de la licence se trouvera dans LICENSE.txt, dans le dossier du programme.
it.WizardInfoBefore=Licenza
it.InfoBeforeLabel=Polar Pins è software libero distribuito con la GNU General Public License, solo versione 3.
it.InfoBeforeClickLabel=È possibile usarlo, modificarlo e condividerlo alle condizioni riportate di seguito (in inglese). Non c’è alcuna garanzia. Il testo completo della licenza sarà in LICENSE.txt, nella cartella del programma.
ja.WizardInfoBefore=ライセンス
ja.InfoBeforeLabel=Polar Pins は、GNU General Public License バージョン 3 のみに基づく自由ソフトウェアです。
ja.InfoBeforeClickLabel=以下の条件 (英語) に従って、使用、変更、配布できます。保証はありません。ライセンスの全文は、プログラムのフォルダーの LICENSE.txt に置かれます。
ko.WizardInfoBefore=라이선스
ko.InfoBeforeLabel=Polar Pins는 GNU 일반 공중 사용 허가서(GPL) 버전 3만 적용되는 자유 소프트웨어입니다.
ko.InfoBeforeClickLabel=아래 조건(영어)에 따라 사용, 변경 및 공유할 수 있습니다. 보증은 없습니다. 라이선스 전문은 프로그램 폴더의 LICENSE.txt에 저장됩니다.
pl.WizardInfoBefore=Licencja
pl.InfoBeforeLabel=Polar Pins jest wolnym oprogramowaniem na licencji GNU General Public License, wyłącznie w wersji 3.
pl.InfoBeforeClickLabel=Można go używać, zmieniać i rozpowszechniać na poniższych warunkach (są w języku angielskim). Program jest rozpowszechniany bez żadnej gwarancji. Pełny tekst licencji będzie w pliku LICENSE.txt, w folderze programu.
pt.WizardInfoBefore=Licença
pt.InfoBeforeLabel=O Polar Pins é software livre ao abrigo da GNU General Public License, apenas versão 3.
pt.InfoBeforeClickLabel=Pode utilizá-lo, alterá-lo e partilhá-lo nos termos abaixo (estão em inglês). Não há qualquer garantia. O texto completo da licença ficará em LICENSE.txt, na pasta do programa.
pt_BR.WizardInfoBefore=Licença
pt_BR.InfoBeforeLabel=O Polar Pins é um software livre sob a Licença Pública Geral GNU, somente versão 3.
pt_BR.InfoBeforeClickLabel=Você pode usá-lo, alterá-lo e compartilhá-lo nos termos abaixo (estão em inglês). Não há nenhuma garantia. O texto completo da licença ficará em LICENSE.txt, na pasta do programa.
ru.WizardInfoBefore=Лицензия
ru.InfoBeforeLabel=Polar Pins — свободная программа под лицензией GNU GPL только версии 3.
ru.InfoBeforeClickLabel=Её можно использовать, изменять и распространять на условиях ниже (они на английском языке). Гарантий нет. Полный текст лицензии будет в файле LICENSE.txt в папке программы.
uk.WizardInfoBefore=Ліцензія
uk.InfoBeforeLabel=Polar Pins — вільна програма за ліцензією GNU GPL лише версії 3.
uk.InfoBeforeClickLabel=Її можна використовувати, змінювати та поширювати на умовах, наведених нижче (вони англійською мовою). Гарантій немає. Повний текст ліцензії буде у файлі LICENSE.txt у папці програми.
zh_CN.WizardInfoBefore=许可证
zh_CN.InfoBeforeLabel=Polar Pins 是自由软件，仅依据 GNU 通用公共许可证第 3 版发布。
zh_CN.InfoBeforeClickLabel=可以按照以下条款（英文）使用、修改和分享它。本软件不提供任何担保。许可证全文将保存在程序文件夹的 LICENSE.txt 中。

[CustomMessages]
en.CloseProgram=Polar Pins is still running. Close it with the menu of its icon in the notification area, and try again.
cs.CloseProgram=Program Polar Pins je stále spuštěný. Zavřete ho pomocí nabídky jeho ikony v oznamovací oblasti a zkuste to znovu.
de.CloseProgram=Polar Pins wird noch ausgeführt. Schließen Sie das Programm über das Menü seines Symbols im Infobereich und versuchen Sie es erneut.
es.CloseProgram=Polar Pins sigue en ejecución. Ciérrelo con el menú de su icono en el área de notificación e inténtelo de nuevo.
fr.CloseProgram=Polar Pins est toujours en cours d’exécution. Fermez-le avec le menu de son icône dans la zone de notification, puis réessayez.
it.CloseProgram=Polar Pins è ancora in esecuzione. Chiuderlo dal menu della sua icona nell’area di notifica e riprovare.
ja.CloseProgram=Polar Pins はまだ実行中です。通知領域のアイコンのメニューから終了して、もう一度お試しください。
ko.CloseProgram=Polar Pins가 아직 실행 중입니다. 알림 영역에 있는 아이콘의 메뉴에서 닫은 후 다시 시도하세요.
pl.CloseProgram=Program Polar Pins nadal działa. Zamknij go za pomocą menu jego ikony w obszarze powiadomień i spróbuj ponownie.
pt.CloseProgram=O Polar Pins ainda está em execução. Feche-o através do menu do respetivo ícone na área de notificação e tente novamente.
pt_BR.CloseProgram=O Polar Pins ainda está em execução. Feche-o pelo menu do ícone dele na área de notificação e tente novamente.
ru.CloseProgram=Программа Polar Pins ещё работает. Закройте её с помощью меню значка в области уведомлений и попробуйте снова.
uk.CloseProgram=Програма Polar Pins ще працює. Закрийте її за допомогою меню піктограми в області сповіщень і спробуйте ще раз.
zh_CN.CloseProgram=Polar Pins 仍在运行。请通过通知区域中其图标的菜单将其关闭，然后重试。

[Files]
Source: "{#Program}"; DestDir: "{app}"; DestName: "PolarPins.exe"; Flags: ignoreversion
Source: "{#SourcePath}..\..\LICENSE.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#SourcePath}..\..\NOTICE.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Polar Pins"; Filename: "{app}\PolarPins.exe"

; A program that Setup has closed always starts again, also after a silent update. With
; "smart autorun" it has deleted its startup entry, as if the user had closed it, and
; only starting it brings the entry back.
[Run]
Filename: "{app}\PolarPins.exe"; Flags: nowait runasoriginaluser; Check: ProgramClosed
Filename: "{app}\PolarPins.exe"; Description: "{cm:LaunchProgram,Polar Pins}"; Flags: nowait postinstall skipifsilent; Check: not ProgramClosed

; The profile in the roaming folder has the photos of the user and always stays.
[UninstallDelete]
Type: files; Name: "{app}\PolarPins.log"

; Version 0.6.0 had its log there. It is in the profile since then.
[InstallDelete]
Type: files; Name: "{app}\PolarPins.log"

[Code]
const
  { The mutex of src\app\main.cpp. }
  ProgramMutex = 'Local\PolarPins.Instance';
  { The entry of src\win\auto_start.cpp. }
  RunKey = 'Software\Microsoft\Windows\CurrentVersion\Run';
  RunValue = 'Polar Pins';
  LongestWait = 15000;
  Pause = 100;

var
  WasClosed: Boolean;

function ProgramClosed: Boolean;
begin
  Result := WasClosed;
end;

{ Closes the program the way its own menu does, and waits until it is gone. }
function CloseProgram: Boolean;
var
  Installed: String;
  WasRunning: Boolean;
  ResultCode, Waited: Integer;
begin
  Installed := ExpandConstant('{app}\PolarPins.exe');
  WasRunning := CheckForMutexes(ProgramMutex);
  if WasRunning and FileExists(Installed) and
     Exec(Installed, '--quit', '', SW_HIDE, ewWaitUntilTerminated, ResultCode) then
  begin
    Waited := 0;
    while CheckForMutexes(ProgramMutex) and (Waited < LongestWait) do
    begin
      Sleep(Pause);
      Waited := Waited + Pause;
    end;
  end;
  Result := not CheckForMutexes(ProgramMutex);
  { It may be called again if the first try has failed. }
  if WasRunning and Result then
    WasClosed := True;
end;

{ Runs after the user has chosen to install, before any file is replaced. }
function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if not CloseProgram then
    Result := CustomMessage('CloseProgram');
end;

function InitializeUninstall: Boolean;
begin
  Result := CloseProgram;
  if not Result then
    SuppressibleMsgBox(CustomMessage('CloseProgram'), mbError, MB_OK, IDOK);
end;

{ The program makes this entry itself when it is told to start with Windows. One
  that starts another copy of the program is left alone. }
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Command: String;
begin
  if (CurUninstallStep = usUninstall) and
     RegQueryStringValue(HKEY_CURRENT_USER, RunKey, RunValue, Command) and
     (CompareText(RemoveQuotes(Command), ExpandConstant('{app}\PolarPins.exe')) = 0) then
    RegDeleteValue(HKEY_CURRENT_USER, RunKey, RunValue);
end;
