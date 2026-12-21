# M4.03. Fragment konfiguracji kernela `.cfg`

Odbiornik potrzebuje obsługi multicastu. Tak jak w [M4.02](14-append.md), użyj `:przestaw`. Dołącz tylko potrzebne opcje zamiast kopiować całą konfigurację kernela.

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

Najpierw wykonaj `kas shell kas.yml -c "bitbake-getvar -r virtual/kernel --value PN"`. Jeśli dostawcą nie jest `linux-yocto`, ten plik nie dotyczy twojego kernela. W [lekcji M4.04](../04-system/16-arm64.md) powtórz próbę z `kas-qemuarm64.yml`.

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

**Buildroot (pomiń w Yocto)**

`BR2_LINUX_KERNEL_CONFIG_FRAGMENT_FILES` przyjmuje ten sam plik `multicast.cfg`. Zobacz [lekcję M5.04](../05-release/20-buildroot.md).

---

[Poprzednia](14-append.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](16-arm64.md)
