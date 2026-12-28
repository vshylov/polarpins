+++
title = "Prywatność"
description = "Jakie dane Polar Pins zapisuje lokalnie i polityka prywatności."
+++

To jest tłumaczenie. W razie rozbieżności z [wersją angielską](@/privacy.md) wiążący jest tekst
angielski.

Polar Pins oraz tę witrynę tworzy Vladimir Shylov (dalej „autor”). W razie pytań o Twoje dane lub
chęci usunięcia informacji będących w posiadaniu autora napisz na adres
[support@polarpins.com](mailto:support@polarpins.com).

## Program

Polar Pins nie wysyła żadnych danych ani do autora, ani do podmiotów trzecich. Nie wymaga konta,
nie zawiera reklam ani telemetrii, nie sprawdza aktualizacji w sieci i nie ma żadnego kodu
sieciowego.

Wersja instalacyjna zapisuje na Twoim komputerze, w ramach Twojego konta systemu Windows, wyłącznie
następujące elementy:

- **Twój profil** w folderze `%APPDATA%\PolarPins`: kopie dodanych obrazów, układ i wygląd zdjęć na
  pulpicie oraz Twoje ustawienia. Oryginalne pliki nigdy nie są modyfikowane.
- **Plik dziennika**, `PolarPins.log`, w folderze profilu (a do wersji 0.6.0 w folderze programu).
  Jest tworzony od nowa przy każdym uruchomieniu Polar Pins i rejestruje przebieg działania oraz
  kody błędów — bez zapisywania obrazów, podpisów ani nazw plików.
- **Wpis autostartu** w gałęzi użytkownika rejestru systemu Windows, tylko po włączeniu opcji
  „Uruchamiaj z systemem Windows”.

Wersja przenośna przechowuje profil w folderze `Data` tuż obok pliku wykonywalnego i nie modyfikuje
rejestru. Pamiętaj, że każdy, kto ma dostęp do tego folderu, ma również dostęp do Twoich obrazów.

Wersja ze sklepu Microsoft Store przechowuje profil wraz z dziennikiem w odizolowanym folderze
danych pakietu wewnątrz `%LOCALAPPDATA%\Packages`. Po włączeniu opcji „Uruchamiaj z systemem
Windows” nie tworzy wpisu w rejestrze, lecz rejestruje zadanie autostartu widoczne na liście
aplikacji autostartu w Ustawieniach systemu Windows i w Menedżerze zadań, skąd można je w każdej
chwili wyłączyć.

Kopia zapasowa trafia wyłącznie do wskazanego przez Ciebie pliku i zawiera kopie Twoich obrazów —
chroń ją tak samo starannie jak same fotografie.

Aby usunąć wszelkie dane wersji instalacyjnej, odinstaluj Polar Pins, a następnie usuń folder
profilu. W wersji przenośnej wystarczy usunąć rozpakowany folder. Podczas odinstalowywania edycji
z Microsoft Store system Windows automatycznie usuwa przypisany jej profil wraz ze wszystkimi
zdjęciami — utwórz wcześniej kopię zapasową, jeśli chcesz je zachować.

## Sklep Microsoft Store

Edycja ze sklepu Microsoft Store to ten sam program i sama z siebie również niczego nie wysyła. Jej
dystrybucją i aktualizacjami zajmuje się jednak Microsoft, a system Windows przekazuje firmie
Microsoft dane o używaniu i awariach aplikacji ze sklepu w zakresie dozwolonym w ustawieniach
systemowych (sekcja „Diagnostyka i opinie”). Szczegóły gromadzenia i przetwarzania danych opisuje
[oświadczenie firmy Microsoft o ochronie prywatności](https://www.microsoft.com/privacy/privacystatement).

Podobnie jak w przypadku każdej aplikacji w sklepie, Microsoft udostępnia autorowi zbiorcze
zestawienia:

- **Statystyki**: liczba pobrań, instalacji, aktywnych użytkowników (wraz z czasem korzystania)
  oraz deinstalacji, z podziałem na dni, kraje, typy urządzeń, wersje systemu Windows i Polar Pins,
  a także przedziały wiekowe i płeć podane firmie Microsoft przez użytkowników. Dane te nie
  zawierają imion, nazwisk ani adresów.
- **Raporty o awariach**: miejsce w kodzie, w którym program uległ awarii lub przestał odpowiadać,
  wraz z datą, krajem, wersją systemu Windows i modelem komputera. Przez 30 dni autor może również
  pobrać raport błędu wygenerowany przez system Windows — wysyłany tylko wtedy, gdy wyrażono zgodę
  na przesyłanie opcjonalnych danych diagnostycznych. Taki zrzut pamięci może zawierać fragmenty
  przetwarzanych w chwili błędu danych, na przykład nazwę pliku lub wycinek obrazu. Autor usuwa
  raport niezwłocznie po ustaleniu przyczyny problemu, najpóźniej w ciągu 30 dni.
- **Zakupy**: płatność obsługuje Microsoft, nie ujawniając autorowi Twojego imienia i nazwiska ani
  danych karty czy konta. Przy każdym zakupie lub zwrocie autor widzi jedynie identyfikator
  transakcji, datę, kwotę i podatek, metodę płatności (karta, PayPal itp.), kraj oraz — do celów
  podatkowych — region lub stan, miejscowość i kod pocztowy.
- **Recenzje**: publiczną opinię wystawioną w sklepie pod wyświetlaną tam nazwą użytkownika, wraz
  z krajem, wersjami systemu Windows i Polar Pins oraz rodzajem komputera.

Autor wykorzystuje te informacje wyłącznie do usuwania błędów i orientacji, gdzie używany jest
Polar Pins, i nikomu ich nie udostępnia.

## Okno pomocy

Strony pomocy wraz z ilustracjami są wbudowane bezpośrednio w Polar Pins i rysowane przez sam
program. Pomoc nie łączy się z siecią; odnośniki zewnętrzne otwierają się w domyślnej
przeglądarce.

## Ta witryna

Witryna nie zapisuje plików cookie, nie korzysta z narzędzi analitycznych i nie pobiera zasobów
z zewnętrznych serwerów. Jej jedyny skrypt wyświetla lokalną godzinę i datę Twojego komputera na
pasku zadań narysowanym na dwóch stronach, nie wysyłając żadnych danych. Hosting zapewnia usługa
Amazon Web Services, która przetwarza adres IP wyłącznie w celu dostarczenia stron. Dzienniki
dostępu serwera są wyłączone.

## Poczta elektroniczna

Wiadomości kierowane na adres [support@polarpins.com](mailto:support@polarpins.com) oraz zgłoszenia
naruszeń zasad zachowania wysyłane na [conduct@polarpins.com](mailto:conduct@polarpins.com) odbiera
usługa Amazon Web Services i przekazuje autorowi. Kopia wiadomości jest przechowywana na serwerze
przez 30 dni, po czym ulega automatycznemu usunięciu. Autor korzysta z korespondencji wyłącznie po
to, aby zbadać zgłoszoną sprawę i udzielić Ci odpowiedzi.
