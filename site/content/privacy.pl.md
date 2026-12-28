+++
title = "Prywatność"
description = "Co Polar Pins przechowuje i co wysyła."
+++

To jest tłumaczenie. W razie rozbieżności z [wersją angielską](@/privacy.md) wiążący jest tekst
angielski.

Polar Pins oraz tę witrynę tworzy Vladimir Shylov (dalej „autor”). Jeśli masz pytania o swoje dane
albo chcesz, aby autor usunął coś, co ma na Twój temat, napisz na adres
[support@polarpins.com](mailto:support@polarpins.com).

## Program

Polar Pins nie wysyła żadnych danych ani do autora, ani do podmiotów trzecich. Nie wymaga konta,
nie zawiera reklam ani telemetrii, nie sprawdza aktualizacji w sieci i nie ma żadnego kodu
sieciowego.

Wersja instalacyjna zapisuje na Twoim komputerze, w ramach Twojego konta systemu Windows:

- **Twój profil** w folderze `%APPDATA%\PolarPins`: kopie dodanych obrazów, położenie zdjęć na
  pulpicie, ich podpisy i wygląd oraz Twoje ustawienia. Oryginalne pliki nigdy nie są modyfikowane.
- **Plik dziennika**, `PolarPins.log`, w folderze profilu (a do wersji 0.6.0 w folderze programu).
  Jest tworzony od nowa przy każdym uruchomieniu Polar Pins i rejestruje, co program zrobił i co
  poszło nie tak — z liczbami, ale bez obrazów, podpisów ani nazw plików.
- **Wpis autostartu** w gałęzi użytkownika rejestru systemu Windows, jeśli włączysz opcję
  „Uruchamiaj z systemem Windows”.

Wersja przenośna przechowuje profil w folderze `Data` tuż obok pliku wykonywalnego i nie tworzy
wpisu autostartu. Pamiętaj, że każdy, kto ma dostęp do tego folderu, ma również dostęp do Twoich
obrazów.

Wersja ze sklepu Microsoft Store przechowuje profil wraz z dziennikiem w folderze, który system
Windows przydziela jej na dane, wewnątrz `%LOCALAPPDATA%\Packages`. Po włączeniu opcji „Uruchamiaj
z systemem Windows” nie tworzy wpisu w rejestrze, lecz włącza zadanie autostartu widoczne na liście
aplikacji autostartu w Ustawieniach systemu Windows i w Menedżerze zadań, gdzie również można je
wyłączyć.

Kopia zapasowa trafia wyłącznie do wskazanego przez Ciebie pliku i zawiera kopie Twoich obrazów —
chroń ją tak samo starannie jak same fotografie.

Aby usunąć wszystko, odinstaluj Polar Pins, a następnie usuń folder profilu. W wersji przenośnej
wystarczy usunąć rozpakowany folder. Podczas odinstalowywania wersji ze sklepu Microsoft Store
system Windows automatycznie usuwa przypisany jej profil wraz ze wszystkimi zdjęciami — utwórz
wcześniej kopię zapasową profilu, jeśli chcesz je zachować.

## Sklep Microsoft Store

Wersja ze sklepu Microsoft Store to ten sam program i sama z siebie również niczego nie wysyła. Jej
dystrybucją i aktualizacjami zajmuje się jednak Microsoft, a system Windows przekazuje firmie
Microsoft dane o używaniu i awariach aplikacji ze sklepu w zakresie dozwolonym w ustawieniach
systemowych (sekcja „Diagnostyka i opinie”). Szczegóły gromadzenia i przetwarzania danych opisuje
[oświadczenie firmy Microsoft o ochronie prywatności](https://www.microsoft.com/privacy/privacystatement).

Część tych danych Microsoft pokazuje autorowi, tak jak w przypadku każdej aplikacji w sklepie:

- **Statystyki**: liczba pobrań, instalacji, aktywnych użytkowników (wraz z czasem korzystania)
  oraz deinstalacji, z podziałem na dni, kraje, typy urządzeń, wersje systemu Windows i Polar Pins,
  a także przedziały wiekowe i płeć podane firmie Microsoft przez użytkowników. Dane te nie
  zawierają imion, nazwisk ani adresów.
- **Awarie**: miejsce w kodzie, w którym program uległ awarii lub przestał odpowiadać, wraz z datą,
  krajem, wersją systemu Windows i modelem komputera. Przez 30 dni autor może również pobrać raport
  o awarii wygenerowany przez system Windows — wysyłany tylko wtedy, gdy wyrażono zgodę na
  przesyłanie opcjonalnych danych diagnostycznych. Taki raport może zawierać część tego, co program
  miał wtedy w pamięci, na przykład nazwę pliku lub wycinek obrazu. Autor usuwa raport niezwłocznie
  po ustaleniu przyczyny awarii, najpóźniej w ciągu 30 dni.
- **Zakupy**: płatność obsługuje Microsoft, nie ujawniając autorowi Twojego imienia i nazwiska ani
  danych karty czy konta. Przy każdym zakupie lub zwrocie autor widzi identyfikator transakcji,
  datę, kwotę i podatek, metodę płatności (karta, PayPal itp.), kraj oraz — do celów podatkowych —
  region lub stan, miejscowość i kod pocztowy.
- **Recenzje**: Twoja opinia o Polar Pins wystawiona w sklepie, którą każdy może tam przeczytać,
  wraz z nazwą, pod którą pokazuje Cię sklep. Autor widzi też Twój kraj, Twoje wersje systemu
  Windows i Polar Pins oraz rodzaj komputera, na którym ją napisano.

Autor wykorzystuje te informacje, aby znajdować błędy i widzieć, gdzie Polar Pins jest używany,
i nikomu ich nie udostępnia.

## Okno pomocy

Strony pomocy wraz z ilustracjami są wbudowane bezpośrednio w Polar Pins i rysowane przez sam
program. Pomoc nie łączy się z siecią; odnośniki zewnętrzne otwierają się w domyślnej
przeglądarce.

## Ta witryna

Witryna nie zapisuje plików cookie, nie korzysta z narzędzi analitycznych i nie pobiera zasobów
z zewnętrznych serwerów. Jej jedyny skrypt wyświetla lokalną godzinę i datę Twojego komputera na
pasku zadań narysowanym na dwóch stronach, nie wysyłając żadnych danych. Hosting zapewnia usługa
Amazon Web Services, która przetwarza Twój adres IP, aby dostarczyć Ci strony. Dzienniki dostępu
serwera są wyłączone.

## Poczta elektroniczna

Wiadomości kierowane na adres [support@polarpins.com](mailto:support@polarpins.com) oraz zgłoszenia
naruszeń zasad zachowania wysyłane na [conduct@polarpins.com](mailto:conduct@polarpins.com) odbiera
usługa Amazon Web Services i przekazuje autorowi. Kopia wiadomości jest przechowywana na serwerze
przez 30 dni, po czym ulega automatycznemu usunięciu. Autor korzysta z korespondencji wyłącznie po
to, aby zbadać zgłoszoną sprawę i udzielić Ci odpowiedzi.
