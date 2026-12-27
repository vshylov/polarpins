+++
title = "Soukromí"
description = "Co Polar Pins uchovává a co odesílá."
+++

Toto je překlad. Pokud se liší od [anglické stránky](@/privacy.md), platí anglická.

Polar Pins a tento web vytváří Vladimir Shylov a je to autor, o kterém tato stránka mluví. Máte-li
dotazy ke svým údajům nebo chcete-li, aby autor odstranil něco, co o vás má, napište na adresu
[support@polarpins.com](mailto:support@polarpins.com).

## Program

Polar Pins neposílá nic svému autorovi ani nikomu jinému. Nemá účet, telemetrii ani reklamu,
nekontroluje aktualizace a nemá žádný kód, který používá síť.

Nainstalovaný program uchovává ve vašem počítači, pod vaším účtem Windows, toto:

- **Váš profil** ve složce `%APPDATA%\PolarPins`: kopie obrázků, které přidáte, umístění fotek na
  ploše a vaše nastavení. Vaše původní soubory se nikdy nemění.
- **Protokol** `PolarPins.log` ve složce vašeho profilu a do verze 0.6.0 ve složce programu. Při
  každém spuštění Polar Pins se začíná psát znovu. Je v něm, co program dělal a co se nepovedlo,
  s čísly, ale bez obrázků, popisků a názvů souborů.
- **Položku automatického spouštění** ve vaší části registru Windows, pokud zapnete „Spouštět se
  systémem Windows“.

Přenosná verze uchovává profil místo toho ve složce `Data` vedle programu a žádnou položku
automatického spouštění nevytváří. Kdo má tuto složku, má vaše obrázky.

Verze z Microsoft Storu uchovává profil i s protokolem ve složce, kterou jí systém Windows dává
pro její data, pod `%LOCALAPPDATA%\Packages`. Pro „Spouštět se systémem Windows“ nevytváří žádnou
položku v registru. Zapíná spouštěcí úlohu, kterou systém Windows uvádí mezi aplikacemi po
spuštění, v Nastavení a ve Správci úloh, kde ji také můžete vypnout.

Záloha se uloží jen do souboru, který zvolíte, a jsou v ní vaše obrázky. Chraňte ji stejně dobře
jako obrázky samotné.

Chcete-li odstranit všechno, odinstalujte Polar Pins a potom odstraňte složku svého profilu.
U přenosné verze odstraňte složku, do které jste ji rozbalili. Když odinstalujete verzi
z Microsoft Storu, systém Windows s ní odstraní i její profil, a tedy i fotky v něm: pokud si je
chcete ponechat, nejprve profil zálohujte.

## Microsoft Store

Verze z Microsoft Storu je stejný program a také nic neposílá. Dodává ji ale i s jejími
aktualizacemi Microsoft a systém Windows sděluje Microsoftu, jak se aplikace ze Storu používají
a kdy selhávají, v rozsahu, který dovoluje jeho nastavení: viz tam stránku „Diagnostika a zpětná
vazba“. [Prohlášení společnosti Microsoft o zásadách ochrany osobních
údajů](https://www.microsoft.com/privacy/privacystatement) říká, co Microsoft shromažďuje a co
s tím dělá.

Část z toho Microsoft ukazuje autorovi, stejně jako u každé aplikace ve Storu:

- **Čísla**: kolik lidí Polar Pins získalo, kolik si ho nainstalovalo, kolik ho používá a jak
  dlouho a kolik ho odinstalovalo. Jsou rozdělená podle dne, země, druhu zařízení a verze systému
  Windows a programu Polar Pins a také podle věkové skupiny a pohlaví, které lidé Microsoftu
  sdělili. Není u nich žádné jméno ani adresa.
- **Selhání**: na kterém místě program spadl nebo přestal odpovídat, se dnem, zemí, verzí systému
  Windows a modelem počítače. Po dobu 30 dnů může autor získat také zprávu, kterou o selhání
  vytvořil systém Windows. Takovou zprávu systém Windows odesílá, jen pokud jste zvolili odesílání
  volitelných diagnostických dat. Může obsahovat něco z toho, co měl program v tu chvíli v paměti,
  například název souboru nebo část obrázku. Autor zprávu odstraní, jakmile selhání porozumí,
  a nejpozději po 30 dnech.
- **Nákupy**: platíte Microsoftu a ten autorovi nesděluje vaše jméno ani údaje o vaší kartě nebo
  účtu. U každého nákupu a každého vrácení peněz autor vidí číslo, datum, cenu a daň, zda se
  platilo kartou, přes PayPal nebo jinak, a zemi a kvůli dani také region, město a poštovní
  směrovací číslo.
- **Recenze**: co o Polar Pins napíšete ve Storu, kde si to může přečíst každý, se jménem, které
  u vás Store zobrazuje. Autor vidí také vaši zemi, vaše verze systému Windows a programu Polar
  Pins a to, na jakém druhu počítače jste recenzi psali.

Autor to používá k hledání chyb a k tomu, aby viděl, kde se Polar Pins používá, a nikomu to
nepředává.

## Okno nápovědy

Stránky nápovědy a jejich obrázky jsou vestavěné do programu Polar Pins a program je kreslí sám.
Nápověda se k ničemu nepřipojuje. Odkazy na jiné weby se otevírají ve vašem prohlížeči.

## Tento web

Tento web neukládá žádné soubory cookie, nemá žádnou analytiku a nic nenačítá z jiných webů. Jeho
jediný skript ukazuje čas a datum vašeho počítače na hlavním panelu, který kreslí dvě jeho stránky,
a nic neodesílá. Web je hostován u Amazon Web Services a tato služba zpracovává vaši IP adresu, aby
vám mohla stránky poslat. Protokoly přístupů k webu jsou vypnuté.

## E-mail

E-maily na adresu [support@polarpins.com](mailto:support@polarpins.com) a na adresu
[conduct@polarpins.com](mailto:conduct@polarpins.com), kam se hlásí problémy s chováním ostatních,
přijímá služba Amazon Web Services a přeposílá je autorovi. Kopie se tam uchovává 30 dnů a potom
se odstraní. Autor váš e-mail použije k tomu, aby vám odpověděl a aby prověřil, o čem píšete,
a k ničemu jinému.
