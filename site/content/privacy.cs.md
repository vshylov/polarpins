+++
title = "Soukromí"
description = "Jaká data Polar Pins ukládá v počítači a zásady ochrany soukromí."
+++

Toto je překlad. V případě rozporu s [anglickou verzí](@/privacy.md) je rozhodující anglický text.

Polar Pins i tento web vyvíjí Vladimir Shylov (dále jen „autor“). Máte-li dotazy ohledně svých
údajů nebo chcete-li požádat o výmaz informací, které má autor k dispozici, napište na
[support@polarpins.com](mailto:support@polarpins.com).

## Program

Polar Pins neodesílá žádná data autorovi ani třetím stranám. Nevyžaduje účet, neobsahuje reklamy
ani telemetrii, nevyhledává aktualizace po síti a neobsahuje žádný síťový kód.

Nainstalovaná verze ukládá ve vašem počítači v rámci vašeho účtu Windows pouze tyto položky:

- **Váš profil** ve složce `%APPDATA%\PolarPins`: kopie přidaných obrázků, rozmístění a vzhled
  fotek na ploše a nastavení programu. Původní soubory zůstávají vždy beze změny.
- **Soubor protokolu** `PolarPins.log` ve složce profilu (do verze 0.6.0 ve složce programu). Při
  každém spuštění Polar Pins se přepíše od začátku a zaznamenává průběh běhu a číselné kódy chyb –
  nikdy však obrázky, popisky ani názvy souborů.
- **Záznam automatického spuštění** v uživatelské větvi registru Windows, pokud zapnete volbu
  „Spouštět se systémem Windows“.

Přenosná verze naproti tomu ukládá profil do složky `Data` vedle spustitelného souboru a do
registru nic nezapisuje. Pamatujte, že kdokoli má přístup k této složce, má přístup i k vašim
obrázkům.

Edice z Microsoft Storu uchovává profil i protokol v oddělené datové složce balíčku pod
`%LOCALAPPDATA%\Packages`. Při zapnutí „Spouštět se systémem Windows“ nemění registr, ale
zaregistruje spouštěcí úlohu viditelnou mezi aplikacemi po spuštění v Nastavení Windows a ve
Správci úloh, kde ji lze kdykoli vypnout.

Záloha se ukládá výhradně do souboru, který sami zvolíte, a obsahuje kopie vašich obrázků – chraňte
ji stejně pečlivě jako samotné fotografie.

Chcete-li beze zbytku odstranit nainstalovanou verzi, odinstalujte Polar Pins a poté smažte složku
profilu. U přenosné verze stačí smazat rozbalenou složku. Při odinstalaci edice z Microsoft Storu
systém Windows automaticky odstraní i její profil včetně všech uložených fotek – pokud si je chcete
ponechat, vytvořte si předem zálohu profilu.

## Microsoft Store

Edice z Microsoft Storu je tentýž program a sama o sobě rovněž nic neodesílá. Distribuci a
aktualizace však zajišťuje Microsoft a systém Windows předává Microsoftu diagnostiku používání a
pádů aplikací ze Storu v rozsahu povoleném v nastavení systému (část „Diagnostika a zpětná vazba“).
Podrobnosti o shromažďování a zpracování dat uvádí
[Prohlášení společnosti Microsoft o zásadách ochrany osobních údajů](https://www.microsoft.com/privacy/privacystatement).

Stejně jako u jiných aplikací ve Storu zpřístupňuje Microsoft autorovi souhrnné přehledy:

- **Statistiky**: počty získání, instalací, aktivních uživatelů (včetně doby používání) a
  odinstalací v členění podle dnů, zemí, typů zařízení, verzí Windows a Polar Pins i podle věkových
  skupin a pohlaví uvedených uživateli u Microsoftu. Jména ani adresy součástí těchto přehledů
  nejsou.
- **Hlášení o selhání**: místo v programu, kde došlo k pádu nebo zamrznutí, spolu s datem, zemí,
  verzí Windows a modelem počítače. Po dobu 30 dnů může autor získat i chybové hlášení vytvořené
  systémem Windows – to se odesílá pouze tehdy, máte-li povoleno odesílání volitelných
  diagnostických dat. Výpis paměti může obsahovat části dat zpracovávaných v okamžiku chyby,
  například název souboru nebo část obrázku. Autor hlášení smaže ihned po objasnění příčiny,
  nejpozději do 30 dnů.
- **Nákupy**: platbu přijímá Microsoft, který autorovi nesděluje vaše jméno ani údaje o kartě či
  účtu. U každého nákupu nebo vrácení platby vidí autor jen číslo transakce, datum, cenu a daň,
  způsob úhrady (karta, PayPal apod.), zemi a pro daňové účely také region, město a PSČ.
- **Recenze**: veřejný komentář napsaný ve Storu pod vaším zobrazovaným jménem, doplněný o zemi,
  verze Windows a Polar Pins a kategorii počítače.

Autor tyto údaje využívá výhradně k opravám chyb a přehledu o využití Polar Pins a nikomu je
nepředává.

## Okno nápovědy

Stránky nápovědy i všechny ilustrace jsou přímo součástí Polar Pins a program je vykresluje sám.
Nápověda nikam nepřistupuje po síti; externí odkazy se otevírají ve vašem prohlížeči.

## Tento web

Tento web nepoužívá soubory cookie ani analytické nástroje a nenačítá žádné prvky z cizích serverů.
Jediný skript zobrazuje místní čas a datum vašeho počítače na nakresleném hlavním panelu na dvou
stránkách a nic neodesílá. Web běží na infrastruktuře Amazon Web Services, která technicky
zpracovává vaši IP adresu pouze za účelem doručení stránek. Přístupové protokoly serveru jsou
vypnuté.

## E-mail

Zprávy zaslané na [support@polarpins.com](mailto:support@polarpins.com) a hlášení nevhodného
chování na [conduct@polarpins.com](mailto:conduct@polarpins.com) přijímá služba Amazon Web Services
a přeposílá je autorovi. Kopie zůstává na serveru uložena po dobu 30 dnů a poté se automaticky
smaže. Autor vaši zprávu použije výhradně k vyřízení dotazu a odpovědi.
