# 20. Ten sam produkt w Buildroocie

**Cel:** Uruchomisz te same aplikacje w Buildroocie.

**Czas:** [cztery sesje QEMU](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [19. Manifesty, raporty licencji i SBOM](19-sbom.md)

## Kroki

Zacznij od czystej powłoki hosta poza środowiskiem SDK. W tym ćwiczeniu użyjemy konkretnego wydania Buildroota **2025.02.1**. To punkt odniesienia, nie rekomendacja wersji do wdrożenia. Weźmiemy z niego konfigurację płyty QEMU, a z repozytorium kursu drzewo zewnętrzne. Wszystkie polecenia wykonuj z katalogu głównego kursu.

```bash
git clone --depth 1 --branch 2025.02.1 https://gitlab.com/buildroot.org/buildroot.git buildroot
BR="$PWD/buildroot"
EXT="$PWD/buildroot-external"
mkdir -p "$EXT"/package/{trading-common,quote-generator,quote-screen,quote-collector} "$EXT/configs"
cat "$EXT/external.desc" "$EXT/external.mk"
```

Z nazwy `PRZESTAW` w `external.desc` bierze się `BR2_EXTERNAL_PRZESTAW_PATH`. `external.mk` już wczytuje makefile, ale Kconfig potrzebuje `source` dla każdego menu. Przy `SITE_METHOD = local` Buildroot kopiuje pliki z warstwy Yocto. Nie zakładaj drugiego drzewa źródeł programu w `buildroot-external`. Każdemu nowemu pakietowi daj tekst licencji z [lekcji 6](../02-service/06-licenses.md):

```bash
for pkg in trading-common quote-screen quote-generator quote-collector; do
  cp layers/openembedded-core/meta/files/common-licenses/MIT "meta-przestaw/recipes-trading/$pkg/files/LICENSE"
done
```

### Polecenia obok siebie

| Zadanie | Yocto z kas | Buildroot |
| --- | --- | --- |
| Start konfiguracji | `kas build kas.yml` | `make qemu_x86_64_defconfig` |
| Zmiana opcji | plik kas, `local.conf`, receptura | `make menuconfig`, fragment defconfigu |
| Build jednego pakietu | `bitbake udp-listener` | `make udp-listener` |
| Przebudowa jednego pakietu | `bitbake udp-listener` | `make udp-listener-dirclean udp-listener` |
| Druga architektura | `kas-qemuarm64.yml` | `make qemu_aarch64_virt_defconfig` w nowym katalogu wyjściowym |
| Lista pakietów | `*.manifest` | `make legal-info`, `make show-info` |
| SDK | `bitbake <image> -c populate_sdk` | `make sdk` |

### Jedno źródło na konfigurację

Zastąp `buildroot-external/Config.in`. Najpierw włącz systemd, C++ i Pythona. Potem `choice` w Kconfig pozwoli wybrać dokładnie jedno źródło. Opcje pakietów poniżej nie mają własnego menu, więc nie zostawisz przypadkiem drugiego odbiornika.

```kconfig
if BR2_INIT_SYSTEMD && BR2_PACKAGE_PYTHON3 && BR2_INSTALL_LIBSTDCPP && BR2_TOOLCHAIN_GCC_AT_LEAST_10

choice
	prompt "Trading feed"
	default BR2_TRADING_OFFLINE

config BR2_TRADING_OFFLINE
	bool "UDP with a local generator"

config BR2_TRADING_HTTPS
	bool "HTTPS collector"

endchoice

source "$BR2_EXTERNAL_PRZESTAW_PATH/package/trading-common/Config.in"
source "$BR2_EXTERNAL_PRZESTAW_PATH/package/quote-screen/Config.in"
source "$BR2_EXTERNAL_PRZESTAW_PATH/package/udp-listener/Config.in"
source "$BR2_EXTERNAL_PRZESTAW_PATH/package/quote-generator/Config.in"
source "$BR2_EXTERNAL_PRZESTAW_PATH/package/quote-collector/Config.in"

endif
```

Zastąp też istniejący `buildroot-external/package/udp-listener/Config.in`. Zachowaj `udp-listener.mk` z [lekcji 5](../02-service/05-receiver.md). Jego funkcja instalująca usługę skopiuje teraz unit zmieniony w [lekcji 10](../03-product/10-fifo.md).

```kconfig
config BR2_PACKAGE_UDP_LISTENER
	bool
	default y if BR2_TRADING_OFFLINE
```

### Pakiet `trading-common`

`buildroot-external/package/trading-common/Config.in`:

```kconfig
config BR2_PACKAGE_TRADING_COMMON
	bool
	default y
```

`buildroot-external/package/trading-common/trading-common.mk`:

```make
TRADING_COMMON_VERSION = 1.0
TRADING_COMMON_SITE = $(BR2_EXTERNAL_PRZESTAW_PATH)/../meta-przestaw/recipes-trading/trading-common/files
TRADING_COMMON_SITE_METHOD = local
TRADING_COMMON_LICENSE = MIT
TRADING_COMMON_LICENSE_FILES = LICENSE

define TRADING_COMMON_USERS
	- -1 trading -1 - - - - Trading screen group
endef

define TRADING_COMMON_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/trading.conf $(TARGET_DIR)/usr/lib/tmpfiles.d/trading.conf
endef

$(eval $(generic-package))
```

Myślnik w pierwszej kolumnie tworzy samą grupę. Zostaw konto `operator` zablokowane i dodaj grupę dodatkową w `buildroot-external/board/przestaw/users_table.txt`:

```text
operator -1 operator -1 * /home/operator /bin/sh trading Operator account
```

### Pakiet `quote-screen`

`buildroot-external/package/quote-screen/Config.in`:

```kconfig
config BR2_PACKAGE_QUOTE_SCREEN
	bool
	default y
```

`buildroot-external/package/quote-screen/quote-screen.mk`:

```make
QUOTE_SCREEN_VERSION = 1.0
QUOTE_SCREEN_SITE = $(BR2_EXTERNAL_PRZESTAW_PATH)/../meta-przestaw/recipes-trading/quote-screen/files
QUOTE_SCREEN_SITE_METHOD = local
QUOTE_SCREEN_LICENSE = MIT
QUOTE_SCREEN_LICENSE_FILES = LICENSE
QUOTE_SCREEN_DEPENDENCIES = python3 trading-common

define QUOTE_SCREEN_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/quotes.py $(TARGET_DIR)/usr/share/quote-screen/quotes.py
	$(INSTALL) -D -m 0644 $(@D)/quote-screen.py $(TARGET_DIR)/usr/share/quote-screen/quote-screen.py
	mkdir -p $(TARGET_DIR)/usr/bin
	printf '%s\n' '#!/bin/sh' 'exec /usr/bin/python3 /usr/share/quote-screen/quote-screen.py "$$@"' > $(TARGET_DIR)/usr/bin/quote-screen
	chmod 0755 $(TARGET_DIR)/usr/bin/quote-screen
endef

$(eval $(generic-package))
```

Make zamienia `$$@` na `$@`. W zainstalowanym skrypcie powłoki ma pozostać `"$@"`, żeby przekazać argumenty do Pythona.

### Pakiet `quote-generator`

`buildroot-external/package/quote-generator/Config.in`:

```kconfig
config BR2_PACKAGE_QUOTE_GENERATOR
	bool
	default y if BR2_TRADING_OFFLINE
```

`buildroot-external/package/quote-generator/quote-generator.mk`:

```make
QUOTE_GENERATOR_VERSION = 1.0
QUOTE_GENERATOR_SITE = $(BR2_EXTERNAL_PRZESTAW_PATH)/../meta-przestaw/recipes-trading/quote-generator/files
QUOTE_GENERATOR_SITE_METHOD = local
QUOTE_GENERATOR_LICENSE = MIT
QUOTE_GENERATOR_LICENSE_FILES = LICENSE
QUOTE_GENERATOR_DEPENDENCIES = python3

define QUOTE_GENERATOR_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/quote-generator.py $(TARGET_DIR)/usr/bin/quote-generator
endef

define QUOTE_GENERATOR_INSTALL_INIT_SYSTEMD
	$(INSTALL) -D -m 0644 $(@D)/quote-generator.service $(TARGET_DIR)/usr/lib/systemd/system/quote-generator.service
endef

$(eval $(generic-package))
```

### Pakiet `quote-collector`

`buildroot-external/package/quote-collector/Config.in`:

```kconfig
config BR2_PACKAGE_QUOTE_COLLECTOR
	bool
	default y if BR2_TRADING_HTTPS
	select BR2_PACKAGE_OPENSSL
	select BR2_PACKAGE_LIBCURL
	select BR2_PACKAGE_LIBCURL_FORCE_TLS
	select BR2_PACKAGE_LIBCURL_CURL
	select BR2_PACKAGE_CA_CERTIFICATES
```

`buildroot-external/package/quote-collector/quote-collector.mk`:

```make
QUOTE_COLLECTOR_VERSION = 1.0
QUOTE_COLLECTOR_SITE = $(BR2_EXTERNAL_PRZESTAW_PATH)/../meta-przestaw/recipes-trading/quote-collector/files
QUOTE_COLLECTOR_SITE_METHOD = local
QUOTE_COLLECTOR_LICENSE = MIT
QUOTE_COLLECTOR_LICENSE_FILES = LICENSE
QUOTE_COLLECTOR_DEPENDENCIES = libcurl trading-common

define QUOTE_COLLECTOR_INSTALL_INIT_SYSTEMD
	$(INSTALL) -D -m 0644 $(@D)/lab.pem $(TARGET_DIR)/etc/quote-lab.pem
	$(INSTALL) -D -m 0644 $(@D)/quote-collector.service \
		$(TARGET_DIR)/usr/lib/systemd/system/quote-collector.service
	$(INSTALL) -D -m 0644 $(@D)/quote-collector.default \
		$(TARGET_DIR)/etc/default/quote-collector
endef

$(eval $(cmake-package))
```

`select` włącza bibliotekę i obsługę TLS w konfiguracji. `QUOTE_COLLECTOR_DEPENDENCIES` mówi Make, kiedy można zacząć kompilację z tą biblioteką. Bez tej zależności przy budowaniu równoległym kompilator może wystartować przed instalacją nagłówków.

### Dwie architektury, cztery katalogi wynikowe

Użyj plików płyt z wydania **2025.02.1**: [defconfig x86-64](https://github.com/buildroot/buildroot/blob/2025.02.1/configs/qemu_x86_64_defconfig) i [polecenie QEMU](https://github.com/buildroot/buildroot/blob/2025.02.1/board/qemu/x86_64/readme.txt), [defconfig ARM64](https://github.com/buildroot/buildroot/blob/2025.02.1/configs/qemu_aarch64_virt_defconfig) i [polecenie QEMU](https://github.com/buildroot/buildroot/blob/2025.02.1/board/qemu/aarch64-virt/readme.txt). Obie konfiguracje budują QEMU dla hosta i włączają DHCP na `eth0`. Różnią się kernelem, formatem dysku i konsolą.

`buildroot-external/configs/common.fragment`:

```text
BR2_TOOLCHAIN_BUILDROOT_GLIBC=y
BR2_TOOLCHAIN_BUILDROOT_CXX=y
BR2_INIT_SYSTEMD=y
BR2_PACKAGE_PYTHON3=y
BR2_PACKAGE_SYSTEMD_NETWORKD=y
BR2_PACKAGE_IPROUTE2=y
BR2_TARGET_ROOTFS_EXT2_SIZE="512M"
BR2_ROOTFS_OVERLAY="$(BR2_EXTERNAL_PRZESTAW_PATH)/board/przestaw/rootfs-overlay"
BR2_ROOTFS_USERS_TABLES="$(BR2_EXTERNAL_PRZESTAW_PATH)/board/przestaw/users_table.txt"
BR2_LINUX_KERNEL_CONFIG_FRAGMENT_FILES="$(BR2_EXTERNAL_PRZESTAW_PATH)/../meta-przestaw/recipes-kernel/linux/files/multicast.cfg"
```

W tej samej powłoce Bash przygotuj osobny, nowy katalog `O=` dla każdej pary: płyta i źródło notowań. Zamiast dopisywać opcje do `.config`, połącz fragment z defconfigiem płyty przed uruchomieniem Kconfig. [Skrypt wykonywany po utworzeniu obrazu](https://github.com/buildroot/buildroot/blob/2025.02.1/board/qemu/post-image.sh) potrzebuje oryginalnej nazwy defconfigu, żeby znaleźć polecenie QEMU.

```bash
configure_board() (
  set -e
  arch=$1 board=$2
  for variant in screen standalone; do
    out="$PWD/br-$arch-$variant"
    mkdir "$out"
    sed "s|^BR2_ROOTFS_POST_SCRIPT_ARGS=.*|BR2_ROOTFS_POST_SCRIPT_ARGS=\"configs/$board\"|" \
      "$BR/configs/$board" > "$out/input.defconfig"
    cat "$EXT/configs/common.fragment" >> "$out/input.defconfig"
    case "$variant" in
      screen) echo BR2_TRADING_OFFLINE=y ;;
      standalone) echo BR2_TRADING_HTTPS=y ;;
    esac >> "$out/input.defconfig"
    make -C "$BR" O="$out" BR2_EXTERNAL="$EXT" BR2_DEFCONFIG="$out/input.defconfig" defconfig
    grep -E '^BR2_(x86_64|aarch64|INIT_SYSTEMD|INSTALL_LIBSTDCPP|TRADING_.*|PACKAGE_(PYTHON3|UDP_LISTENER|TRADING_COMMON|QUOTE_.*|LIBCURL_OPENSSL))=y' "$out/.config"
  done
)
configure_board x86_64 qemu_x86_64_defconfig
configure_board aarch64 qemu_aarch64_virt_defconfig
```

W każdym katalogu sprawdź `BR2_x86_64` albo `BR2_aarch64` i porównaj opcje z tabelą. Jeśli brakuje symbolu, zatrzymaj się i sprawdź jego zależności klawiszem `/` w `make -C br-aarch64-screen menuconfig` (podstaw swój katalog). Na początek przyjmujemy 512 MiB na system plików. Jeśli się zapełni, sprawdź `du -sh br-aarch64-screen/target` i uwzględnij miejsce na metadane.

| Katalog | Wymagane | Wykluczone |
| --- | --- | --- |
| `br-x86_64-screen`, `br-aarch64-screen` | `quote-screen`, `trading-common`, `udp-listener`, `quote-generator` | `quote-collector` |
| `br-x86_64-standalone`, `br-aarch64-standalone` | `quote-screen`, `trading-common`, `quote-collector`, `LIBCURL_OPENSSL` | `udp-listener`, `quote-generator` |

```bash
(
  set -e
  for out in br-{x86_64,aarch64}-{screen,standalone}; do
    make -C "$out" savedefconfig BR2_DEFCONFIG="$EXT/configs/${out}_defconfig"
    make -C "$out"
    ls "$out/images/"
    case "$out" in
      *-screen) file "$out/target/usr/bin/udp-listener" ;;
      *-standalone) file "$out/target/usr/bin/quote-collector" ;;
    esac
    ls "$out/target/usr/bin/" | grep -E '^(udp-listener|quote-)'
    make -C "$out" legal-info
    grep -E 'quote-|udp-listener|trading-common' "$out/legal-info/manifest.csv"
  done
)
```

<!-- OUTPUT: ls br-{x86_64,aarch64}-{screen,standalone}/images/; legal-info manifests -->

### Uruchamianie każdego obrazu

Uruchom gotowy system plików, nie `target/`. Buildroot ustawia konta i właścicieli podczas tworzenia obrazu. Skrypty płyt generują `images/start-qemu.sh` ze ścieżkami do własnych narzędzi hosta. Na x86-64 wybierz [konsolę szeregową](https://github.com/buildroot/buildroot/blob/2025.02.1/board/qemu/start-qemu.sh.in) (`bzImage`, `rootfs.ext2`, `ttyS0`). ARM64 już używa `-M virt -cpu cortex-a53 -nographic` (`Image`, `rootfs.ext4`, `ttyAMA0`). Obie płyty montują `/dev/vda`.

Wykonuj po jednym poleceniu. Przed każdym startem standalone uruchom na hoście serwer z [lekcji 11](../03-product/11-https.md). Sprawdź gościa według instrukcji poniżej i zakończ pracę przez `poweroff`, zanim przejdziesz do kolejnego obrazu.

```bash
br-x86_64-screen/images/start-qemu.sh --serial-only -- -m 1024
br-x86_64-standalone/images/start-qemu.sh --serial-only -- -m 1024
br-aarch64-screen/images/start-qemu.sh -- -m 1024
br-aarch64-standalone/images/start-qemu.sh -- -m 1024
```

Na konsoli testowej zaloguj się jako root. Po `uname -m` oczekuj `x86_64` albo `aarch64`. Sprawdź, czy usługi wybranego wariantu są włączone, a potem powtórz próby w gościu z [lekcji 12](../03-product/12-images.md): zmieniające się notowania trzech symboli przez UDP albo nieudane i poprawnie zweryfikowane żądanie HTTPS, a następnie świeżą ofertę `AAA`. Nie uruchamiaj dwóch czytelników FIFO.

```text
# uname -m
# cat /etc/issue
# id operator
# ls -ld /run/trading /run/trading/quotes.fifo
# systemctl list-unit-files | grep -E 'udp-listener|quote-'
```

<!-- OUTPUT: uname -m; systemctl list-unit-files | grep -E 'udp-listener|quote-' (Buildroot, both feeds on both boards) -->

Sprawdź DHCP, multicast, TLS i reguły preset na obu architekturach. Jeśli usługa jest wyłączona, porównaj `[Install]` z regułami preset. Buildroot nie usuwa plików poprzedniej konfiguracji. Po lokalnej zmianie wykonaj na przykład `make -C br-x86_64-screen udp-listener-dirclean`, a potem `make -C br-x86_64-screen`. Po odnowieniu `lab.pem` zaktualizuj oba obrazy standalone przed ponownym uruchomieniem:

```bash
for out in br-{x86_64,aarch64}-standalone; do
  make -C "$out" quote-collector-dirclean && make -C "$out" || break
done
```

## Sprawdzenie

W QEMU:

```bash
systemctl list-unit-files | grep -E 'udp-listener|quote-'
```

Oczekuj tylko usług wybranego źródła i części wspólnych.

## Pułapki

Uruchom obraz, nie katalog target/. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](19-sbom.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](21-errors.md)
