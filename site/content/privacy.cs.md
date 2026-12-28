+++
title = "Soukromí"
description = "Co Polar Pins ukládá a co odesílá."
+++

Toto je překlad. V případě rozporu s [anglickou verzí](@/privacy.md) je rozhodující anglický text.

Polar Pins i tento web vyvíjí Vladimir Shylov (dále jen „autor“). Máte-li dotazy ohledně svých
údajů nebo chcete-li požádat o výmaz toho, co o vás autor má, napište na
[support@polarpins.com](mailto:support@polarpins.com).

## Program

Polar Pins neodesílá žádná data autorovi ani třetím stranám. Nevyžaduje účet, neobsahuje reklamy
ani telemetrii, nevyhledává aktualizace a neobsahuje žádný síťový kód.

Nainstalovaná verze ukládá ve vašem počítači v rámci vašeho účtu Windows tyto položky:

- **Váš profil** ve složce `%APPDATA%\PolarPins`: kopie přidaných obrázků, rozmístění fotek na
  ploše, jejich popisky a vzhled a také nastavení programu. Původní soubory zůstávají vždy beze
  změny.
- **Soubor protokolu** `PolarPins.log` ve složce profilu (do verze 0.6.0 ve složce programu). Při
  každém spuštění Polar Pins se přepíše od začátku. Zaznamenává, co program dělal a co se
  nepovedlo – s čísly, ale bez obrázků, popisků a názvů souborů.
- **Záznam automatického spuštění** v uživatelské větvi registru Windows, pokud zapnete volbu
  „Spouštět se systémem Windows“.

Přenosná verze naproti tomu ukládá profil do složky `Data` vedle spustitelného souboru a žádný
záznam automatického spuštění nevytváří. Kdo má přístup k této složce, má přístup i k vašim
obrázkům.

Verze z Microsoft Storu uchovává profil i protokol ve složce, kterou jí systém Windows přiděluje
pro její data, pod `%LOCALAPPDATA%\Packages`. Při zapnutí „Spouštět se systémem Windows“ nevytváří
žádný záznam v registru, ale zapíná spouštěcí úlohu viditelnou mezi aplikacemi po spuštění
v Nastavení Windows a ve Správci úloh, kde ji lze také vypnout.

Záloha se ukládá výhradně do souboru, který sami zvolíte, a obsahuje kopie vašich obrázků – chraňte
ji stejně pečlivě jako samotné fotografie.

Chcete-li odstranit všechno, odinstalujte Polar Pins a poté smažte složku profilu. U přenosné verze
stačí smazat rozbalenou složku. Při odinstalaci verze z Microsoft Storu systém Windows automaticky
odstraní i její profil včetně všech uložených fotek – pokud si je chcete ponechat, vytvořte si
předem zálohu profilu.

## Microsoft Store

Verze z Microsoft Storu je tentýž program a sama o sobě rovněž nic neodesílá. Distribuci a
aktualizace však zajišťuje Microsoft a systém Windows předává Microsoftu diagnostiku používání a
pádů aplikací ze Storu v rozsahu povoleném v nastavení systému (část „Diagnostika a zpětná vazba“).
Podrobnosti o shromažďování a zpracování dat uvádí [Prohlášení společnosti Microsoft o zásadách
ochrany osobních údajů](https://www.microsoft.com/privacy/privacystatement).

Část z toho Microsoft zpřístupňuje autorovi, stejně jako u každé aplikace ve Storu:

- **Statistiky**: počty získání, instalací, aktivních uživatelů (včetně doby používání) a
  odinstalací v členění podle dnů, zemí, typů zařízení, verzí Windows a Polar Pins i podle věkových
  skupin a pohlaví uvedených uživateli u Microsoftu. Jména ani adresy jejich součástí nejsou.
- **Hlášení o selhání**: místo v programu, kde došlo k pádu nebo zamrznutí, spolu s datem, zemí,
  verzí Windows a modelem počítače. Po dobu 30 dnů může autor získat i chybové hlášení vytvořené
  systémem Windows – to se odesílá pouze tehdy, máte-li povoleno odesílání volitelných
  diagnostických dat. Chybové hlášení může obsahovat část toho, co měl program v tu chvíli
  v paměti, například název souboru nebo část obrázku. Autor chybové hlášení smaže ihned po
  objasnění příčiny, nejpozději do 30 dnů.
- **Nákupy**: platbu přijímá Microsoft, který autorovi nesděluje vaše jméno ani údaje o kartě či
  účtu. U každého nákupu nebo vrácení platby vidí autor číslo, datum, cenu a daň, způsob úhrady
  (karta, PayPal apod.), zemi a pro daňové účely také region, město a PSČ.
- **Recenze**: to, co o Polar Pins napíšete ve Storu, kde si to může přečíst každý, spolu se
  jménem, které u vás Store zobrazuje. Autor vidí také vaši zemi, vaše verze Windows a Polar Pins
  a druh počítače, na kterém jste recenzi psali.

Autor tyto údaje využívá k hledání chyb a k přehledu o tom, kde se Polar Pins používá, a nikomu je
nepředává.

## Okno nápovědy

Stránky nápovědy i všechny ilustrace jsou přímo součástí Polar Pins a program je vykresluje sám.
Nápověda nikam nepřistupuje po síti; externí odkazy se otevírají ve vašem prohlížeči.

## Tento web

Tento web nepoužívá soubory cookie ani analytické nástroje a nenačítá žádné prvky z cizích serverů.
Jediný skript zobrazuje místní čas a datum vašeho počítače na nakresleném hlavním panelu na dvou
stránkách a nic neodesílá. Web běží na infrastruktuře Amazon Web Services, která zpracovává vaši IP
adresu, aby vám mohla stránky doručit. Přístupové protokoly serveru jsou vypnuté.

## E-mail

Zprávy zaslané na [support@polarpins.com](mailto:support@polarpins.com) a hlášení nevhodného
chování na [conduct@polarpins.com](mailto:conduct@polarpins.com) přijímá služba Amazon Web Services
a přeposílá je autorovi. Kopie zůstává na serveru uložena po dobu 30 dnů a poté se automaticky
smaže. Autor vaši zprávu použije výhradně k tomu, aby vám odpověděl a prověřil, o čem píšete.
