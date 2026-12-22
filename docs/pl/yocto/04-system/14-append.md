# M4.02. Zmiana receptury z innej warstwy: `.bbappend`

Komunikat przed logowaniem pochodzi z pliku `/etc/issue`. Podmienimy ten plik w obu obrazach bez modyfikowania OE-Core. W tym celu rozszerzymy recepturę `base-files` we własnej warstwie za pomocą pliku `.bbappend`.

Otwórz `meta-przestaw/recipes-core/base-files/base-files_%.bbappend`. Znak `%` w nazwie pasuje do każdej wersji receptury:

```bitbake
FILESEXTRAPATHS:prepend:przestaw := "${THISDIR}/files:"

SRC_URI:append:przestaw = " file://issue"

do_install:append:przestaw() {
    install -m 0644 ${UNPACKDIR}/issue ${D}${sysconfdir}/issue
}
```

Przyrostek `:przestaw` ogranicza zmiany do konfiguracji z `OVERRIDES:append = ":przestaw"` w `kas.yml`. W takiej konfiguracji `SRC_URI` wskazuje dodatkowy plik `issue`, a na końcu zadania `do_install` nasza wersja zastępuje oryginał.

Tak wygląda plik `meta-przestaw/recipes-core/base-files/files/issue`:

```text
przestaw-image (Yocto 6.0 Wrynose) \n \l
```

Dzięki `FILESEXTRAPATHS:prepend` BitBake szuka pliku najpierw w katalogu `files/` naszej warstwy. Operator `:=` rozwija `${THISDIR}` już przy odczycie pliku `.bbappend`, więc ścieżka prowadzi do naszej warstwy, a nie do OE-Core. Końcowy dwukropek oddziela ją od następnej ścieżki.

Sprawdź, które pliki `.bbappend` rozszerzają recepturę:

```bash
kas shell kas.yml -c "bitbake-layers show-appends base-files"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-layers show-appends base-files" -->

Na liście powinien się znaleźć `meta-przestaw/recipes-core/base-files/base-files_%.bbappend`. Na razie oba obrazy wyświetlają przed logowaniem `przestaw-image (Yocto 6.0 Wrynose)`, bo korzystają z tej samej receptury `base-files`.

Na gałęzi ćwiczeniowej zastąp zawartość `issue` tekstem `Lightweight Trading Information Screen \n \l`. Zbuduj ponownie jeden z obrazów i uruchom go:

```bash
kas build kas.yml:kas/trading-screen.yml
kas shell kas.yml:kas/trading-screen.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

W QEMU odczytaj zainstalowany plik:

```text
# cat /etc/issue
```

Zamiast `przestaw-image` powinien pojawić się napis `Lightweight Trading Information Screen`. W następnej lekcji użyjemy pliku `.bbappend`, żeby dołączyć fragment konfiguracji kernela.

**Buildroot (pomiń w Yocto)**

W Buildroot zmienna `BR2_ROOTFS_OVERLAY` wskazuje katalog z nakładką na główny system plików (rootfs overlay). Plik `buildroot-external/board/przestaw/rootfs-overlay/etc/issue` z tej nakładki zastępuje `/etc/issue`.

---

[Poprzednia](13-read-only.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](15-kernel.md)
