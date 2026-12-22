# M5.04. Ten sam produkt w Buildroocie

Zbudujemy w Buildroocie oba warianty terminala na x86-64 i ARM64. Żeby porównać wynik z Yocto, użyjemy tych samych źródeł i powtórzymy próby w QEMU.

Konfiguracje płytek QEMU weźmiemy z Buildroota **2025.02.1**. To wydanie służy nam jako punkt odniesienia, nie jako rekomendacja do wdrożenia. W repozytorium kursu na tagu `m5-release` jest już całe drzewo zewnętrzne `buildroot-external`: pięć pakietów, wspólny fragment konfiguracji, tablica użytkowników i nakładka na system plików. Nie trzeba niczego tworzyć. Przeczytamy te pliki i zbudujemy z nich obrazy.

Otwórz na hoście czystą powłokę poza środowiskiem SDK. Polecenia wykonuj z katalogu głównego kursu.

```bash
git clone --depth 1 --branch 2025.02.1 https://gitlab.com/buildroot.org/buildroot.git buildroot
BR="$PWD/buildroot"
EXT="$PWD/buildroot-external"
cat "$EXT/external.desc" "$EXT/external.mk"
```

Na podstawie nazwy `PRZESTAW` w `external.desc` Buildroot tworzy zmienną `BR2_EXTERNAL_PRZESTAW_PATH`, która wskazuje katalog drzewa zewnętrznego. Plik `external.mk` wczytuje pliki Make wszystkich pakietów, a `Config.in` dołącza menu każdego z nich przez `source`.

Przy `SITE_METHOD = local` Buildroot kopiuje pliki z warstwy Yocto, więc w `buildroot-external` nie ma drugiej kopii źródeł. Tekst licencji każdego pakietu (`LICENSE_FILES`) też pochodzi z katalogu `files/` receptury, zob. [lekcję M2.03](../02-service/06-licenses.md).

## Polecenia obok siebie

| Zadanie | Yocto z kas | Buildroot |
| --- | --- | --- |
| Start konfiguracji | `kas checkout kas.yml` | `make qemu_x86_64_defconfig` |
| Zmiana opcji | plik kas, `local.conf`, receptura | `make menuconfig`, fragment defconfigu |
| Budowanie jednego pakietu | `bitbake udp-listener` | `make udp-listener` |
| Przebudowa jednego pakietu | `bitbake -C compile udp-listener` | `make udp-listener-dirclean udp-listener` |
| Druga architektura | `kas-qemuarm64.yml` | `make qemu_aarch64_virt_defconfig` w nowym katalogu wyjściowym |
| Lista pakietów | `*.manifest` | `make legal-info`, `make show-info` |
| SDK | `bitbake <image> -c populate_sdk` | `make sdk` |

## Jedno źródło na konfigurację

Plik `buildroot-external/Config.in` pozwala wybrać źródło notowań. Menu pojawia się, gdy włączone są systemd, C++ i Python, a kompilator GCC jest w wersji co najmniej 10. Sekcja `choice` w Kconfig pozwala wybrać dokładnie jedno źródło. Poszczególne pakiety nie mają własnych pozycji w menu, więc nie włączysz przypadkiem drugiego odbiornika.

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

`buildroot-external/package/udp-listener/Config.in` włącza odbiornik tylko w wariancie UDP. Plik `udp-listener.mk` znasz z [lekcji M2.02](../02-service/05-receiver.md). Jego funkcja instalująca usługę kopiuje unit zmieniony w [lekcji M3.01](../03-product/10-fifo.md).

```kconfig
config BR2_PACKAGE_UDP_LISTENER
	bool
	default y if BR2_TRADING_OFFLINE
```

## Pakiet `trading-common`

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

Myślnik w pierwszej kolumnie oznacza, że Buildroot utworzy tylko grupę, bez użytkownika. Konto `operator` jest zablokowane, a tablica `buildroot-external/board/przestaw/users_table.txt` dodaje je do tej grupy:

```text
operator -1 operator -1 * /home/operator /bin/sh trading Operator account
```

## Pakiet `quote-screen`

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

Zwróć uwagę na podwójny znak dolara. Make zamienia `$$@` na `$@`, dzięki czemu w zainstalowanym skrypcie zostaje `"$@"` i powłoka przekazuje wszystkie argumenty do Pythona.

## Pakiet `quote-generator`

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

## Pakiet `quote-collector`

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

Samo `select` włącza bibliotekę i obsługę TLS w konfiguracji, ale nie ustala kolejności budowania. Dopiero `QUOTE_COLLECTOR_DEPENDENCIES` mówi Make, że z kompilacją kolektora trzeba poczekać na bibliotekę. Bez tej zależności przy budowaniu równoległym kompilacja może się zacząć przed instalacją nagłówków.

## Dwie architektury, cztery katalogi wynikowe

Użyj plików dla obu płytek z wydania **2025.02.1**:

- [defconfig x86-64](https://github.com/buildroot/buildroot/blob/2025.02.1/configs/qemu_x86_64_defconfig) i [polecenie QEMU](https://github.com/buildroot/buildroot/blob/2025.02.1/board/qemu/x86_64/readme.txt),
- [defconfig ARM64](https://github.com/buildroot/buildroot/blob/2025.02.1/configs/qemu_aarch64_virt_defconfig) i [polecenie QEMU](https://github.com/buildroot/buildroot/blob/2025.02.1/board/qemu/aarch64-virt/readme.txt).

Konfiguracje różnią się kernelem, formatem dysku i konsolą. W obu przypadkach Buildroot buduje QEMU dla hosta i włącza DHCP na `eth0`. Pozostałe wspólne ustawienia są w pliku `buildroot-external/configs/common.fragment`:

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

W tej samej powłoce Bash uruchom poniższą funkcję dla obu płytek. Dla każdego źródła notowań funkcja tworzy osobny katalog wynikowy i przekazuje go do Make przez `O=`.

Zamiast dopisywać opcje do `.config`, łączymy wspólny fragment z defconfigiem płytki przed uruchomieniem Kconfig. [Skrypt wykonywany po utworzeniu obrazu](https://github.com/buildroot/buildroot/blob/2025.02.1/board/qemu/post-image.sh) potrzebuje oryginalnej nazwy defconfigu, żeby znaleźć polecenie QEMU.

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

W każdym katalogu sprawdź, czy wybrana jest właściwa architektura (`BR2_x86_64` albo `BR2_aarch64`), i porównaj opcje z tabelą. Jeśli brakuje symbolu, najpierw sprawdź jego zależności. Naciśnij `/` w menu otwartym poleceniem `make -C br-aarch64-screen menuconfig` (podstaw swój katalog).

Na system plików przeznaczamy na początek 512 MiB. Jeśli zabraknie miejsca, sprawdź rozmiar plików poleceniem `du -sh br-aarch64-screen/target` i uwzględnij jeszcze miejsce na metadane.

| Katalog | Wymagane | Wykluczone |
| --- | --- | --- |
| `br-x86_64-screen`, `br-aarch64-screen` | `quote-screen`, `trading-common`, `udp-listener`, `quote-generator` | `quote-collector` |
| `br-x86_64-standalone`, `br-aarch64-standalone` | `quote-screen`, `trading-common`, `quote-collector`, `LIBCURL_OPENSSL` | `udp-listener`, `quote-generator` |

Zapisz cztery konfiguracje i zbuduj obrazy. Dla każdego z nich porównaj architekturę programu z nazwą katalogu, a pakiety w manifeście z tabelą.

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

## Uruchamianie każdego obrazu

Uruchom system z gotowego obrazu, a nie z katalogu `target/`, bo dopiero podczas tworzenia obrazu Buildroot konfiguruje konta i ustawia właścicieli plików.

Skrypty dla obu płytek generują `images/start-qemu.sh` ze ścieżkami do narzędzi hosta. Na x86-64 wybierz [konsolę szeregową](https://github.com/buildroot/buildroot/blob/2025.02.1/board/qemu/start-qemu.sh.in) (`bzImage`, `rootfs.ext2`, `ttyS0`). Na ARM64 skrypt już używa `-M virt -cpu cortex-a53 -nographic` (`Image`, `rootfs.ext4`, `ttyAMA0`). W obu przypadkach system montuje `/dev/vda`.

Wykonuj po jednym poleceniu. Przed każdym uruchomieniem wariantu samodzielnego włącz na hoście serwer z [lekcji M3.02](../03-product/11-https.md). Zanim przejdziesz do kolejnego obrazu, sprawdź system gościa według instrukcji poniżej i wyłącz go poleceniem `poweroff`.

```bash
br-x86_64-screen/images/start-qemu.sh --serial-only -- -m 1024
br-x86_64-standalone/images/start-qemu.sh --serial-only -- -m 1024
br-aarch64-screen/images/start-qemu.sh -- -m 1024
br-aarch64-standalone/images/start-qemu.sh -- -m 1024
```

Na konsoli testowej zaloguj się jako root. Sprawdź, czy `uname -m` zwraca `x86_64` albo `aarch64` zgodnie z wybraną architekturą i czy usługi danego wariantu są włączone.

Po wykonaniu poniższych poleceń powtórz próby z [lekcji M3.03](../03-product/12-images.md). W wariancie UDP powinny się zmieniać notowania trzech symboli. W wariancie HTTPS pierwsze żądanie powinno się nie udać, a po poprawnej weryfikacji drugiego na ekranie powinna się pojawić świeża oferta `AAA`. Nie uruchamiaj jednocześnie dwóch programów czytających z FIFO.

```text
# uname -m
# cat /etc/issue
# id operator
# ls -ld /run/trading /run/trading/quotes.fifo
# systemctl list-unit-files | grep -E 'udp-listener|quote-'
```

<!-- OUTPUT: uname -m; systemctl list-unit-files | grep -E 'udp-listener|quote-' (Buildroot, both feeds on both boards) -->

Na obu architekturach sprawdź, czy system dostał adres przez DHCP, czy odbiera multicast i czy poprawnie weryfikuje certyfikat TLS. Jeśli usługa jest wyłączona, porównaj sekcję `[Install]` jej unitu z regułami systemd (preset). Określają one, które usługi mają być domyślnie włączone.

Buildroot nie usuwa plików poprzedniej konfiguracji. Dlatego po lokalnej zmianie odbiornika wykonaj na przykład `make -C br-x86_64-screen udp-listener-dirclean`, a potem `make -C br-x86_64-screen`. Po odnowieniu `lab.pem` zaktualizuj oba obrazy samodzielne przed ponownym uruchomieniem:

```bash
for out in br-{x86_64,aarch64}-standalone; do
  make -C "$out" quote-collector-dirclean && make -C "$out" || break
done
```

Na obu architekturach ekran powinien działać tak samo jak w Yocto. Jeśli brakuje notowań, w następnej lekcji znajdziesz wskazówki, od czego zacząć diagnostykę.

---

[Poprzednia](19-sbom.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](21-errors.md)
