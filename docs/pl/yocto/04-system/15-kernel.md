# M4.03. Fragment konfiguracji kernela `.cfg`

W M3 odbiornik mógł dołączyć do grupy multicastowej, bo kernel już obsługiwał multicast. Teraz zapiszemy to wymaganie w naszej warstwie, żeby nie polegać na ustawieniach domyślnych ani nie kopiować całej konfiguracji kernela.

Najpierw sprawdź, którą recepturę kernela wybrał BitBake. Uruchom `kas shell kas.yml -c "bitbake-getvar -r virtual/kernel --value PN"`. Jeśli wynik jest inny niż `linux-yocto`, poniższy plik `.bbappend` nie dotyczy twojego kernela.

Otwórz `meta-przestaw/recipes-kernel/linux/linux-yocto_%.bbappend`. Tak jak w [M4.02](14-append.md), ograniczamy zmiany do naszej konfiguracji za pomocą `:przestaw`:

```bitbake
FILESEXTRAPATHS:prepend:przestaw := "${THISDIR}/files:"

SRC_URI:append:przestaw = " file://multicast.cfg"
```

Tym razem dołączamy fragment konfiguracji z pliku `meta-przestaw/recipes-kernel/linux/files/multicast.cfg`:

```text
CONFIG_IP_MULTICAST=y
CONFIG_IP_MROUTE=y
```

Opcja `CONFIG_IP_MULTICAST` pozwala odbiornikowi dołączyć do grupy. Druga opcja, `CONFIG_IP_MROUTE`, służy do przekazywania ruchu między interfejsami, więc sam odbiornik jej nie potrzebuje.

Sprawdź, czy opcje trafiły do końcowej konfiguracji:

```bash
kas shell kas.yml -c "bitbake -c kernel_configcheck -f virtual/kernel"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake -c kernel_configcheck -f virtual/kernel" -->

Odczytaj wartości obu opcji z pliku `.config` i porównaj je z ewentualnymi ostrzeżeniami:

```bash
kas shell kas.yml -c 'grep -E "CONFIG_IP_(MULTICAST|MROUTE)=" "$(bitbake-getvar -r linux-yocto --value B)/.config"'
```

<!-- OUTPUT: grep -E "CONFIG_IP_(MULTICAST|MROUTE)=" .../.config -->

Obie linie powinny kończyć się na `=y`. W [lekcji M4.04](../04-system/16-arm64.md) sprawdź ponownie, którą recepturę kernela wybiera BitBake, tym razem z konfiguracją `kas-qemuarm64.yml`.

**Buildroot (pomiń w Yocto)**

`BR2_LINUX_KERNEL_CONFIG_FRAGMENT_FILES` przyjmuje ten sam plik `multicast.cfg`. Zobacz [lekcję M5.04](../05-release/20-buildroot.md).

---

[Poprzednia](14-append.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](16-arm64.md)
