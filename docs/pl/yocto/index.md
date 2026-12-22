# Yocto dla programisty C++: terminal notowań

Za pomocą Yocto zbudujemy dwie wersje terminala notowań z Linuksem. W jednej program w C++ odbiera notowania przez multicast UDP, w drugiej pobiera je przez HTTPS. W obu wersjach ceny wyświetla ten sam program w Pythonie.

Zaczniemy od minimalnego systemu na x86-64, a kiedy terminal już zadziała, zbudujemy oba obrazy również na ARM64. Każdy moduł kończy się ćwiczeniem w QEMU.

## Wymagania

Zakładamy, że znasz C++20, powłokę Linuksa i Gita. Yocto poznamy od podstaw. Do budowania obrazów użyjemy Ubuntu 24.04 lub 26.04. Zanim zbudujesz pierwszy obraz, sprawdź [wymagania hosta](01-foundations/01-host.md).

[przestaw/yocto-tutorial](https://github.com/przestaw/yocto-tutorial/tree/master) · [Zacznij od lekcji M1.01](01-foundations/00-quotes.md)

## Mapa kursu

| Moduł | Ćwiczenie |
| --- | --- |
| [M1. Fundamenty](01-foundations/index.md)[](01-foundations/00-quotes.md){ #0-skad-sie-biora-notowania hidden="hidden" }[](01-foundations/01-host.md){ #1-wymagania-hosta hidden="hidden" }[](01-foundations/02-caches.md){ #2-cache-pobran-i-cache-stanu-wspodzielonego hidden="hidden" }[](01-foundations/03-first-image.md){ #3-pierwszy-obraz-core-image-minimal-i-runqemu hidden="hidden" } | [Uruchom core-image-minimal w QEMU](01-foundations/milestone.md) |
| [M2. Własna warstwa i aplikacja](02-service/index.md)[](02-service/04-layer.md){ #4-wasna-warstwa-create-layer-i-layerconf hidden="hidden" }[](02-service/05-receiver.md){ #5-receptura-odbiornika-c hidden="hidden" }[](02-service/06-licenses.md){ #6-licencje hidden="hidden" }[](02-service/07-systemd.md){ #7-systemd hidden="hidden" }[](02-service/08-packages.md){ #8-zaleznosci-packageconfig-pakiety-dev-i-dbg hidden="hidden" }[](02-service/09-users.md){ #9-usugi-bez-roota hidden="hidden" } | [Uruchom udp-listener przy starcie systemu](02-service/milestone.md) |
| [M3. Produkt](03-product/index.md)[](03-product/10-fifo.md){ #10-cwiczenie-generator-fifo-parser-i-ekran hidden="hidden" }[](03-product/11-https.md){ #11-cwiczenie-kolektor-https-z-libcurl hidden="hidden" }[](03-product/12-images.md){ #12-cwiczenie-dwa-obrazy-i-ich-pliki-kas hidden="hidden" } | [Wyświetl notowania z obu źródeł](03-product/milestone.md) |
| [M4. Dostosowanie systemu](04-system/index.md)[](04-system/13-read-only.md){ #13-opcja-system-plikow-root-tylko-do-odczytu hidden="hidden" }[](04-system/14-append.md){ #14-zmiana-receptury-z-innej-warstwy-bbappend hidden="hidden" }[](04-system/15-kernel.md){ #15-fragment-konfiguracji-kernela-cfg hidden="hidden" }[](04-system/16-arm64.md){ #16-druga-architektura-i-cache-stanu-wspodzielonego hidden="hidden" } | [Uruchom oba obrazy na ARM64](04-system/milestone.md) |
| [M5. Workflow i wydanie](05-release/index.md)[](05-release/17-devtool.md){ #17-devtool-edycja-build-i-wdrozenie hidden="hidden" }[](05-release/18-sdk.md){ #18-sdk-dla-programistow-aplikacji hidden="hidden" }[](05-release/19-sbom.md){ #19-manifesty-raporty-licencji-i-sbom hidden="hidden" }[](05-release/20-buildroot.md){ #20-ten-sam-produkt-w-buildroocie hidden="hidden" }[](05-release/21-errors.md){ #21-typowe-bedy hidden="hidden" }[](05-release/22-production.md){ #22-opcjonalnie-konfiguracja-deweloperska-i-produkcyjna hidden="hidden" }[](05-release/23-comparison.md){ #23-yocto-a-buildroot hidden="hidden" }[](05-release/24-reading.md){ #24-dalsza-lektura hidden="hidden" } | [Sprawdź wydanie, SBOM i wersję Buildroot](05-release/milestone.md) |

## Dodatkowe ćwiczenia po M5

- [M5.09. Aktualizacja `udp-listener` bez ponownego budowania obrazu](05-release/25-updates.md)
- [M5.10. Test rozruchu w `testimage` i parsera w `ptest`](05-release/26-tests.md)
