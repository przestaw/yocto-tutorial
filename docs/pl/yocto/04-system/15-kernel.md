# 15. Fragment konfiguracji kernela `.cfg`

**Cel:** Sprawdzisz opcje w końcowej konfiguracji kernela.

**Czas:** [konfiguracja kernela](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [14. Zmiana receptury z innej warstwy: `.bbappend`](14-append.md)

## Kroki

W M4 plik `kas.yml` ustawia `OVERRIDES:append = ":przestaw"`. Bez tego ustawienia rozszerzenie nie zmienia innych buildów.

Odbiornik wymaga obsługi multicastu w kernelu.
Dodajesz opcje kernela bez kopiowania całej jego konfiguracji.

`meta-przestaw/recipes-kernel/linux/linux-yocto_%.bbappend`:

```bitbake
FILESEXTRAPATHS:prepend:przestaw := "${THISDIR}/files:"

SRC_URI:append:przestaw = " file://multicast.cfg"
```

`meta-przestaw/recipes-kernel/linux/files/multicast.cfg`:

```text
CONFIG_IP_MULTICAST=y
CONFIG_IP_MROUTE=y
```

Najpierw wykonaj `kas shell kas.yml -c "bitbake-getvar -r virtual/kernel --value PN"`. Jeśli dostawcą nie jest `linux-yocto`, ten plik nie dotyczy twojego kernela. W [lekcji 16](../04-system/16-arm64.md) powtórz próbę z `kas-qemuarm64.yml`.

Sprawdź, czy opcje trafiły do końcowej konfiguracji:

```bash
kas shell kas.yml -c "bitbake -c kernel_configcheck -f virtual/kernel"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake -c kernel_configcheck -f virtual/kernel" -->

Porównaj ostrzeżenia z końcową konfiguracją. `CONFIG_IP_MULTICAST` pozwala dołączyć do grupy. `CONFIG_IP_MROUTE` służy do przekazywania ruchu między interfejsami. Sam odbiornik go nie wymaga.

Odczytaj opcje z końcowego `.config`:

```bash
kas shell kas.yml -c 'grep -E "CONFIG_IP_(MULTICAST|MROUTE)=" "$(bitbake-getvar -r linux-yocto --value B)/.config"'
```

<!-- OUTPUT: grep -E "CONFIG_IP_(MULTICAST|MROUTE)=" .../.config -->

Obie linie kończą się na `=y`.

**Dla porównania: Buildroot (pomiń w Yocto).**
`BR2_LINUX_KERNEL_CONFIG_FRAGMENT_FILES` przyjmuje ten sam plik `multicast.cfg`. Zobacz [lekcję 20](../05-release/20-buildroot.md).

## Sprawdzenie

```bash
kas shell kas.yml -c 'grep "^CONFIG_IP_MULTICAST=y" "$(bitbake-getvar -r linux-yocto --value B)/.config"'
```

Obsługa multicastu jest wbudowana.

## Pułapki

Sam fragment nie dowodzi, że opcja trafiła do kernela. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](14-append.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](16-arm64.md)
