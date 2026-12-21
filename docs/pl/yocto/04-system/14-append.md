# 14. Zmiana receptury z innej warstwy: `.bbappend`

**Cel:** Zmienisz komunikat logowania bez edycji OE-Core.

**Czas:** [zmiana komunikatu](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [13. Opcja: system plików root tylko do odczytu](13-read-only.md)

## Kroki

W M4 plik `kas.yml` ustawia `OVERRIDES:append = ":przestaw"`. Bez tego ustawienia rozszerzenie nie zmienia innych buildów.

Chcesz zmienić plik z receptury OE-Core bez edycji OE-Core.

Plik `.bbappend` dopisuje linie do receptury z innej warstwy.
`%` w nazwie pasuje do dowolnej wersji.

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
`:=` rozwija `${THISDIR}` w czasie parsowania, więc ścieżka wskazuje warstwę, a nie OE-Core.

Sprawdź, które pliki append dotyczą receptury:

```bash
kas shell kas.yml -c "bitbake-layers show-appends base-files"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-layers show-appends base-files" -->

Wynik wymienia `meta-przestaw/recipes-core/base-files/base-files_%.bbappend`.
Po rozruchu znak zachęty logowania zaczyna się od `przestaw-image (Yocto 6.0 Wrynose)`.

`base-files` to jedna receptura dla wszystkich obrazów, więc oba obrazy produktu pokazują ten sam tekst.
Na gałęzi ćwiczeniowej wpisz do `issue` tekst `Lightweight Trading Information Screen \n \l`. Przebuduj i uruchom obraz:

```bash
kas build kas.yml:kas/trading-screen.yml
kas shell kas.yml:kas/trading-screen.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

**Dla porównania: Buildroot (pomiń w Yocto).**
Buildroot zmienia pliki docelowe nakładką na główny system plików (rootfs overlay).
`buildroot-external/board/przestaw/rootfs-overlay/etc/issue` zastępuje `/etc/issue`.
`BR2_ROOTFS_OVERLAY` wskazuje ten katalog.

## Sprawdzenie

W QEMU:

```bash
cat /etc/issue
```

Zamiast `przestaw-image` powinien pojawić się napis `Lightweight Trading Information Screen`.

## Pułapki

Sprawdź końcowy dwukropek w FILESEXTRAPATHS. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](13-read-only.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](15-kernel.md)
