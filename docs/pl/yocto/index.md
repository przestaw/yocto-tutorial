# Yocto dla programisty C++: terminal notowań

Zbudujesz terminal notowań z Linuksem na x86-64 i ARM64. Jeden obraz odbiera multicast UDP, drugi pobiera notowania przez HTTPS. Oba korzystają z tego samego ekranu w Pythonie. Każdy moduł kończy się ćwiczeniem w QEMU.

## Wymagania

Potrzebujesz znajomości C++20, powłoki Linuksa i Gita oraz Ubuntu 24.04 lub 26.04. Nie musisz znać Yocto. Przed pierwszym buildem sprawdź [wymagania hosta](01-foundations/01-host.md).

[przestaw/yocto-tutorial](https://github.com/przestaw/yocto-tutorial) · [Zacznij od lekcji 0](01-foundations/00-quotes.md)

## Mapa kursu

| Moduł | Lekcje | Milestone |
| --- | --- | --- |
| [1. Fundamenty](01-foundations/index.md) | [0](01-foundations/00-quotes.md "0. Skąd się biorą notowania"){ #0-skad-sie-biora-notowania } · [1](01-foundations/01-host.md "1. Wymagania hosta"){ #1-wymagania-hosta } · [2](01-foundations/02-caches.md "2. Cache pobrań i cache stanu współdzielonego"){ #2-cache-pobran-i-cache-stanu-wspodzielonego } · [3](01-foundations/03-first-image.md "3. Pierwszy obraz: core-image-minimal i runqemu"){ #3-pierwszy-obraz-core-image-minimal-i-runqemu } | [M1. Uruchom core-image-minimal w QEMU](01-foundations/milestone.md) |
| [2. Własna warstwa i aplikacja](02-service/index.md) | [4](02-service/04-layer.md "4. Własna warstwa: create-layer i layer.conf"){ #4-wasna-warstwa-create-layer-i-layerconf } · [5](02-service/05-receiver.md "5. Receptura odbiornika C++"){ #5-receptura-odbiornika-c } · [6](02-service/06-licenses.md "6. Licencje"){ #6-licencje } · [7](02-service/07-systemd.md "7. systemd"){ #7-systemd } · [8](02-service/08-packages.md "8. Zależności, PACKAGECONFIG, pakiety -dev i -dbg"){ #8-zaleznosci-packageconfig-pakiety-dev-i-dbg } · [9](02-service/09-users.md "9. Usługi bez roota"){ #9-usugi-bez-roota } | [M2. Uruchom udp-listener przy starcie systemu](02-service/milestone.md) |
| [3. Produkt](03-product/index.md) | [10](03-product/10-fifo.md "10. Ćwiczenie: generator, FIFO, parser i ekran"){ #10-cwiczenie-generator-fifo-parser-i-ekran } · [11](03-product/11-https.md "11. Ćwiczenie: kolektor HTTPS z libcurl"){ #11-cwiczenie-kolektor-https-z-libcurl } · [12](03-product/12-images.md "12. Ćwiczenie: dwa obrazy i ich pliki kas"){ #12-cwiczenie-dwa-obrazy-i-ich-pliki-kas } | [M3. Wyświetl notowania z obu źródeł](03-product/milestone.md) |
| [4. Dostosowanie systemu](04-system/index.md) | [13](04-system/13-read-only.md "13. Opcja: system plików root tylko do odczytu"){ #13-opcja-system-plikow-root-tylko-do-odczytu } · [14](04-system/14-append.md "14. Zmiana receptury z innej warstwy: .bbappend"){ #14-zmiana-receptury-z-innej-warstwy-bbappend } · [15](04-system/15-kernel.md "15. Fragment konfiguracji kernela .cfg"){ #15-fragment-konfiguracji-kernela-cfg } · [16](04-system/16-arm64.md "16. Druga architektura i cache stanu współdzielonego"){ #16-druga-architektura-i-cache-stanu-wspodzielonego } | [M4. Uruchom oba obrazy na ARM64](04-system/milestone.md) |
| [5. Workflow i wydanie](05-release/index.md) | [17](05-release/17-devtool.md "17. devtool: edycja, build i wdrożenie"){ #17-devtool-edycja-build-i-wdrozenie } · [18](05-release/18-sdk.md "18. SDK dla programistów aplikacji"){ #18-sdk-dla-programistow-aplikacji } · [19](05-release/19-sbom.md "19. Manifesty, raporty licencji i SBOM"){ #19-manifesty-raporty-licencji-i-sbom } · [20](05-release/20-buildroot.md "20. Ten sam produkt w Buildroocie"){ #20-ten-sam-produkt-w-buildroocie } · [21](05-release/21-errors.md "21. Typowe błędy"){ #21-typowe-bedy } · [22](05-release/22-production.md "22. Konfiguracja deweloperska i produkcyjna"){ #22-opcjonalnie-konfiguracja-deweloperska-i-produkcyjna } · [23](05-release/23-comparison.md "23. Yocto a Buildroot"){ #23-yocto-a-buildroot } · [24](05-release/24-reading.md "24. Dalsza lektura"){ #24-dalsza-lektura } | [M5. Sprawdź wydanie, SBOM i wersję Buildroot](05-release/milestone.md) |

## Po M5

- [M5.1. Aktualizacja `udp-listener` bez ponownego budowania obrazu](05-release/25-updates.md)
- [M5.2. Test rozruchu w `testimage` i parsera w `ptest`](05-release/26-tests.md)

## Pomiar czasu

Nie ma jeszcze pomiarów. Czas pracy licz osobno od czasu budowania. Przy każdym buildzie zapisz maszynę i stan cache na starcie.
