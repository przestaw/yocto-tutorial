# M2.03. Licencje

W jednym obrazie łączymy kod na różnych licencjach. Yocto zapisuje informacje o każdej z nich. Na przykładzie odbiornika sprawdzimy, jak wykrywa zmianę tekstu licencji.

W zmiennej `LICENSE` podajemy identyfikator licencji zgodny ze standardem SPDX (Software Package Data Exchange). Sama nazwa nie wystarczy do wykrycia zmian, dlatego w `LIC_FILES_CHKSUM` wskazujemy też plik z tekstem licencji i jego sumę MD5. Zadanie `do_populate_lic` porównuje sumę obliczoną z pliku z wartością w recepturze. Jeśli się różnią, budowanie kończy się błędem.

`udp-listener` ma własny plik `LICENSE`:

```bitbake
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=453bc82b5f57c4beb94be303b01063cc"
```

Komponenty z M3.01 i M3.02 też są na licencji MIT. Każdy ma własny plik `files/LICENSE`, ale ich receptury sprawdzają wspólny tekst MIT z OE-Core:

```bitbake
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
```

Oblicz sumę pliku licencji odbiornika i porównaj ją z wartością w pierwszej recepturze:

```bash
md5sum meta-przestaw/recipes-apps/udp-listener/files/LICENSE
```

<!-- OUTPUT: md5sum meta-przestaw/recipes-apps/udp-listener/files/LICENSE -->

Jeśli suma się nie zgadza, [sprawdź zmiany w licencji](../05-release/21-errors.md), zanim poprawisz `LIC_FILES_CHKSUM`.

Dla kodu zamkniętego użyj `LICENSE = "CLOSED"`. Nie musisz wtedy podawać `LIC_FILES_CHKSUM`.

Po sprawdzeniu licencji odbiornika zbudujemy cały obraz i zobaczymy, jak systemd uruchamia nasz program.

---

[Poprzednia](05-receiver.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](07-systemd.md)
