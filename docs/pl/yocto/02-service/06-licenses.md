# 6. Licencje

**Cel:** Porównasz treść licencji z sumą w recepturze.

**Czas:** [kontrola licencji](../index.md#pomiar-czasu) · bez budowania

**Wymaga:** [5. Receptura odbiornika C++](05-receiver.md)

## Kroki

Każdy obraz zawiera kod na wielu licencjach.
System budowania zapisuje je i zatrzymuje build przy niezgodności.

`LICENSE` podaje licencję jako identyfikator SPDX (Software Package Data Exchange).
`LIC_FILES_CHKSUM` wskazuje tekst licencji i jego sumę MD5.
Zadanie `do_populate_lic` porównuje sumę z plikiem.
Jeśli tekst się zmieni, build kończy się błędem. Ktoś wtedy czyta nowy tekst i aktualizuje sumę.

`udp-listener` ma własny plik `LICENSE`:

```bitbake
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=453bc82b5f57c4beb94be303b01063cc"
```

Nowe receptury z rozdziałów 10 i 11 nie mają własnego pliku licencji.
Wskazują wspólny tekst MIT z OE-Core:

```bitbake
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
```

Policz sumę pliku licencji:

```bash
md5sum meta-przestaw/recipes-apps/udp-listener/files/LICENSE
```

<!-- OUTPUT: md5sum meta-przestaw/recipes-apps/udp-listener/files/LICENSE -->

Suma zgadza się z wartością w `LIC_FILES_CHKSUM`.

Dla kodu zamkniętego użyj `LICENSE = "CLOSED"`. Wtedy `LIC_FILES_CHKSUM` nie jest potrzebne.

## Sprawdzenie

```bash
md5sum meta-przestaw/recipes-apps/udp-listener/files/LICENSE
```

Suma musi odpowiadać LIC_FILES_CHKSUM.

## Pułapki

Przeczytaj zmiany przed podmianą sumy. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](05-receiver.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](07-systemd.md)
