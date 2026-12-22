# M5.07. Yocto a Buildroot

W lekcji M5.04 zbudowaliśmy ten sam produkt za pomocą Buildroota zamiast Yocto. Kod aplikacji i wymagania funkcjonalne pozostały takie same. Zmienił się sposób opisywania, budowania i utrzymywania systemu.

## Architektura i model pracy

Buildroot buduje system Linux na podstawie wybranej konfiguracji. Określamy potrzebne komponenty, sposób ich budowania oraz składania końcowego systemu plików. Wykorzystujemy Make i Kconfig.

Yocto, za pośrednictwem BitBake i OpenEmbedded, opisuje komponenty oprogramowania i zależności między nimi. Receptury wytwarzają pakiety, z których następnie składane są obrazy. Obsługa sprzętu, polityka dystrybucji i oprogramowanie produktu mogą być utrzymywane niezależnie.

| | Buildroot | Yocto |
|---|---|---|
| Silnik budowania | Make | BitBake |
| Konfiguracja | Kconfig | Metadane i pliki konfiguracyjne |
| Opis oprogramowania | `.mk`, `Config.in` | `.bb`, `.bbappend`, `.bbclass` |
| Dostosowanie systemu | Drzewa zewnętrzne, overlaye, skrypty | Warstwy, receptury, klasy |
| Główny artefakt | Obraz systemu | Pakiety i obrazy systemu |
| Warianty produktu | Osobne konfiguracje | Kombinacje metadanych |
| Obsługa zależności | Zależności pakietów i etapy budowania | Graf zależności zadań i sygnatury |

W naszym projekcie Buildroot wykorzystuje osobny katalog wynikowy dla każdej kombinacji architektury i wariantu produktu. W Yocto łączymy konfigurację maszyny z definicją obrazu, korzystając z tej samej warstwy.

## Przebudowa i cache

Buildroot zachowuje informacje o ukończonych etapach budowania w katalogu wynikowym. Możemy przebudowywać pojedyncze pakiety, współdzielić pobrane źródła i korzystać z `ccache`. Zmiany konfiguracji nie są jednak automatycznie propagowane do wszystkich pakietów, na które mają wpływ. Niektóre zmiany wymagają pełnego przebudowania systemu.

Yocto oblicza sygnatury zadań i na ich podstawie określa, które wyniki można wykorzystać ponownie. Cache stanu współdzielonego (`sstate`) pozwala odtworzyć zgodne wyniki zadań w innym katalogu budowania lub na innym komputerze.

| Scenariusz | Buildroot | Yocto |
|---|---|---|
| Zmiana kodu aplikacji | Jawne przebudowanie pakietu | Unieważnienie zadań na podstawie sygnatur, jeśli wejścia są śledzone |
| Zmiana konfiguracji zależności | Może wymagać przebudowania całego systemu | Unieważnianie na podstawie sygnatur |
| Nowy wariant obrazu | Osobny katalog wynikowy | Ponowne wykorzystanie zgodnych zadań |
| Nowa architektura | Osobny katalog wynikowy | Częściowe wykorzystanie cache, szczególnie zadań natywnych |
| Współdzielony cache CI | Pobrane źródła i cache kompilatora | Pobrane źródła i cache stanu współdzielonego |

## Zarządzanie pakietami i aktualizacje

Buildroot traktuje obraz systemu jako jednostkę wdrożeniową. Typowa strategia aktualizacji polega na zbudowaniu nowego obrazu i zastąpieniu poprzedniego.

Yocto pozwala stosować tę samą strategię, ale może również generować niezależnie instalowane pakiety RPM, DEB lub IPK. Menedżer pakietów w systemie docelowym jest opcjonalny.

Lekcja M5.09 pokazuje aktualizację `udp-listener` bez wymiany całego obrazu. Takie podejście może być przydatne przy dystrybucji niewielkich aktualizacji aplikacji lub poprawek bezpieczeństwa. Wprowadza jednak dodatkowe obowiązki: kontrolę kompatybilności pakietów, zarządzanie zależnościami, zapewnienie integralności aktualizacji oraz odtwarzanie systemu po awarii.

Aktualizacja całego obrazu pozwala uniknąć części tych problemów. Przykładowo schemat partycji A/B umożliwia zachowanie poprzedniego obrazu na potrzeby rollbacku. Żaden z systemów budowania nie zapewnia kompletnej i bezpiecznej infrastruktury OTA przez samo wygenerowanie obrazu lub pakietu.

Długoterminowe utrzymanie wymaga również wiedzy o tym, co zostało dostarczone użytkownikowi. W lekcji M5.03 poznaliśmy manifesty pakietów, raporty licencji i SBOM w formacie SPDX. Buildroot udostępnia `legal-info` oraz metadane pakietów przez `show-info`.

## Koszt dostosowania i utrzymania

Dodanie prostej aplikacji do Buildroota zazwyczaj wymaga fragmentu Makefile, wpisu Kconfig oraz, jeśli to konieczne, instrukcji instalacji.

Yocto wymaga poznania dodatkowych mechanizmów: wykonywania zadań, rozwijania zmiennych, dziedziczenia receptur, warstw, nadpisywania konfiguracji i podziału oprogramowania na pakiety.

Obie implementacje integrują te same pięć komponentów (`udp-listener`, `quote-generator`, `quote-collector`, `quote-screen`, `trading-common`). Kod źródłowy aplikacji jest wspólny, różnią się natomiast metadane integracyjne.

Późniejsza migracja między systemami oznacza konieczność przepisania znacznej części tych metadanych. Kod aplikacji, pliki CMake, patche i unity systemd często można zachować.

## Kiedy wybrać które rozwiązanie

| Wymaganie | Preferowane rozwiązanie |
|---|---|
| Niewielkie urządzenie o ustalonej funkcjonalności | Buildroot |
| Szybkie uruchomienie płytki, dla której jest już pakiet wsparcia sprzętowego (BSP) | Buildroot |
| Mały zespół bez dużego doświadczenia z systemami budowania | Buildroot |
| Proste aktualizacje całego obrazu | Buildroot |
| Kilka powiązanych platform sprzętowych | Yocto |
| Własna polityka dystrybucji | Yocto |
| BSP producenta oparte na OpenEmbedded | Yocto |
| Współdzielenie artefaktów pomiędzy CI i deweloperami | Yocto |
| Niezależne aktualizacje pakietów | Yocto |
| Wieloletnie utrzymanie wielu wariantów produktu | Yocto |

Są to wskazówki, a nie sztywne wymagania. Buildroot może obsługiwać produkty utrzymywane przez wiele lat, a Yocto może generować niewielkie systemy o ustalonej funkcjonalności.

Na początku oceń dostępne BSP, przewidywaną liczbę wariantów, strategię aktualizacji, doświadczenie zespołu i planowany okres życia produktu.

---

[Poprzednia](22-production.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](24-reading.md)
