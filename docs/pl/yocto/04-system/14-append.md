# M4.02. Zmiana receptury z innej warstwy: `.bbappend`

Tekst przed logowaniem pochodzi z `/etc/issue`. Żeby go zmienić bez edycji OE-Core, rozszerz recepturę `base-files` plikiem `.bbappend`. Znak `%` pasuje do każdej wersji.

Zmiany dotyczą tylko konfiguracji z `OVERRIDES:append = ":przestaw"` w `kas.yml`.

`meta-przestaw/recipes-core/base-files/base-files_%.bbappend` w repozytorium:

```bitbake
FILESEXTRAPATHS:prepend:przestaw := "${THISDIR}/files:"

SRC_URI:append:przestaw = " file://issue"

do_install:append:przestaw() {
    install -m 0644 ${UNPACKDIR}/issue ${D}${sysconfdir}/issue
}
```

`meta-przestaw/recipes-core/base-files/files/issue`:

```text
przestaw-image (Yocto 6.0 Wrynose) \n \l
```

`FILESEXTRAPATHS:prepend` każe BitBake szukać najpierw w `files/` tej warstwy.
`:=` rozwija `${THISDIR}` w czasie parsowania, więc ścieżka wskazuje warstwę, a nie OE-Core. Dwukropek na końcu oddziela ścieżkę od kolejnej.

Sprawdź, które pliki append dotyczą receptury:

```bash
kas shell kas.yml -c "bitbake-layers show-appends base-files"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-layers show-appends base-files" -->

Wynik wymienia `meta-przestaw/recipes-core/base-files/base-files_%.bbappend`.
Przed zmianą treści `issue` nad polem logowania zobaczysz `przestaw-image (Yocto 6.0 Wrynose)`.

`base-files` to jedna receptura dla wszystkich obrazów, więc oba obrazy produktu pokazują ten sam tekst.
Na gałęzi ćwiczeniowej wpisz do `issue` tekst `Lightweight Trading Information Screen \n \l`. Przebuduj i uruchom obraz:

```bash
kas build kas.yml:kas/trading-screen.yml
kas shell kas.yml:kas/trading-screen.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

W QEMU:

```bash
cat /etc/issue
```

Zamiast `przestaw-image` powinien pojawić się napis `Lightweight Trading Information Screen`.

**Buildroot (pomiń w Yocto)**

Buildroot zmienia pliki docelowe nakładką na główny system plików (rootfs overlay).
`buildroot-external/board/przestaw/rootfs-overlay/etc/issue` zastępuje `/etc/issue`.
`BR2_ROOTFS_OVERLAY` wskazuje ten katalog.

---

[Poprzednia](13-read-only.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](15-kernel.md)
