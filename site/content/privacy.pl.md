+++
title = "Prywatność"
description = "Co Polar Pins przechowuje i co wysyła."
+++

To jest tłumaczenie. Jeśli różni się ono od [strony angielskiej](@/privacy.md), obowiązuje strona
angielska.

Polar Pins i tę witrynę tworzy Vladimir Shylov: to on jest autorem, o którym mówi ta strona. Jeśli
masz pytania dotyczące swoich danych albo chcesz, aby autor usunął coś, co ma na Twój temat, napisz
na adres [support@polarpins.com](mailto:support@polarpins.com).

## Program

Polar Pins niczego nie wysyła ani swojemu autorowi, ani nikomu innemu. Nie ma konta, telemetrii ani
reklam, nie sprawdza, czy są aktualizacje, i nie ma kodu, który korzysta z sieci.

Zainstalowany program przechowuje na Twoim komputerze, na Twoim koncie systemu Windows:

- **Twój profil**, w folderze `%APPDATA%\PolarPins`: kopie obrazów, które dodajesz, położenie zdjęć
  na pulpicie i Twoje ustawienia. Twoje oryginalne pliki nigdy nie są zmieniane.
- **Dziennik**, `PolarPins.log`, w folderze Twojego profilu, a do wersji 0.6.0 w folderze programu.
  Zaczyna się od nowa przy każdym uruchomieniu Polar Pins. Jest w nim zapisane, co program zrobił
  i co poszło nie tak, z liczbami, ale bez obrazów, podpisów i nazw plików.
- **Wpis autostartu** w Twojej części rejestru systemu Windows, jeśli włączysz opcję „Uruchamiaj
  z systemem Windows”.

Wersja przenośna przechowuje natomiast profil w folderze `Data` obok programu i nie tworzy wpisu
autostartu. Każdy, kto ma ten folder, ma Twoje obrazy.

Wersja ze sklepu Microsoft Store przechowuje profil razem z dziennikiem w folderze, który system
Windows przydziela jej na dane, wewnątrz `%LOCALAPPDATA%\Packages`. Dla opcji „Uruchamiaj z systemem
Windows” nie tworzy wpisu w rejestrze. Włącza zadanie autostartu, które system Windows pokazuje
wśród aplikacji autostartu, w Ustawieniach i w Menedżerze zadań, gdzie możesz je także wyłączyć.

Kopia zapasowa trafia tylko do pliku, który wybierzesz, i zawiera Twoje obrazy. Przechowuj ją tak
samo bezpiecznie jak same obrazy.

Aby usunąć wszystko, odinstaluj Polar Pins, a potem usuń folder swojego profilu. W przypadku wersji
przenośnej usuń folder, do którego została rozpakowana. Gdy odinstalowujesz wersję ze sklepu
Microsoft Store, system Windows usuwa razem z nią jej profil, a więc i zdjęcia, które w nim są:
jeśli chcesz je zachować, najpierw utwórz kopię zapasową profilu.

## Sklep Microsoft Store

Wersja ze sklepu Microsoft Store to ten sam program i ona także niczego nie wysyła. Ale to Microsoft
dostarcza ją i jej aktualizacje, a system Windows informuje firmę Microsoft o tym, jak aplikacje ze
sklepu są używane i kiedy ulegają awarii, na ile pozwalają na to jego ustawienia: zobacz w nich
stronę „Diagnostyka i opinie”. Co Microsoft zbiera i co z tym robi, mówi jego
[oświadczenie o ochronie prywatności](https://www.microsoft.com/privacy/privacystatement).

Część z tego Microsoft pokazuje autorowi, tak jak w przypadku każdej aplikacji w sklepie:

- **Liczby**: ile osób nabyło Polar Pins, zainstalowało go, używa go i jak długo oraz ile go
  odinstalowało. Są podawane według dnia, kraju, rodzaju urządzenia oraz wersji systemu Windows
  i Polar Pins, a także według grupy wiekowej i płci, które ludzie podali firmie Microsoft. Nie ma
  przy nich żadnych imion i nazwisk ani adresów.
- **Awarie**: w którym miejscu program uległ awarii albo przestał odpowiadać, z dniem, krajem,
  wersją systemu Windows i modelem komputera. Przez 30 dni autor może też otrzymać raport, który
  system Windows sporządził o awarii. System Windows wysyła taki raport tylko wtedy, gdy wybierzesz
  wysyłanie opcjonalnych danych diagnostycznych. Raport może zawierać część tego, co program miał
  wtedy w pamięci, na przykład nazwę pliku albo fragment obrazu. Autor usuwa raport, gdy tylko
  awaria zostanie wyjaśniona, a najpóźniej po 30 dniach.
- **Zakupy**: płacisz firmie Microsoft, a ona nie podaje autorowi Twojego imienia i nazwiska ani
  danych Twojej karty lub konta. Dla każdego zakupu i zwrotu autor widzi numer, datę, cenę
  i podatek, to, czy zapłacono kartą, przez PayPal czy w inny sposób, oraz kraj i, na potrzeby
  podatku, stan, miasto i kod pocztowy.
- **Recenzje**: to, co piszesz o Polar Pins w sklepie i co każdy może tam przeczytać, z nazwą, pod
  którą pokazuje Cię sklep. Autor widzi też Twój kraj, Twoje wersje systemu Windows i Polar Pins
  oraz to, na jakim rodzaju komputera recenzja została napisana.

Autor korzysta z tego, aby znajdować usterki i widzieć, gdzie Polar Pins jest używany, i nikomu
tego nie przekazuje.

## Okno pomocy

Strony pomocy i ich ilustracje są wbudowane w Polar Pins, a program rysuje je sam. Pomoc z niczym
się nie łączy. Linki do innych witryn otwierają się w Twojej przeglądarce.

## Ta witryna

Ta witryna nie zapisuje plików cookie, nie ma analityki i niczego nie ładuje z innych witryn. Jej
jedyny skrypt pokazuje godzinę i datę Twojego komputera na pasku zadań, który rysują dwie z jej
stron, i niczego nie wysyła. Witryna jest hostowana w usłudze Amazon Web Services, która przetwarza
Twój adres IP, aby wysyłać Ci strony. Dzienniki dostępu witryny są wyłączone.

## Poczta

Wiadomości wysłane na adres [support@polarpins.com](mailto:support@polarpins.com) oraz na adres
[conduct@polarpins.com](mailto:conduct@polarpins.com), na który zgłasza się problemy z zachowaniem
innych osób, odbiera usługa Amazon Web Services i przekazuje je autorowi. Kopia jest tam
przechowywana przez 30 dni, a potem usuwana. Autor używa Twojej wiadomości, aby Ci odpowiedzieć
i przyjrzeć się temu, o czym piszesz, i do niczego innego.
