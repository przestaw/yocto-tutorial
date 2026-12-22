# M5.04. The same product in Buildroot

We'll build both terminal variants for x86-64 and ARM64 with Buildroot. To compare them with Yocto, we'll use the same application sources and repeat the checks in QEMU.

We'll take the QEMU board files from Buildroot **2025.02.1**. That's a fixed reference for the exercise, not a deployment recommendation. At `m5-release` the course repository already includes the whole `buildroot-external` tree: five packages, a shared configuration fragment, a users table and a root filesystem overlay. There's nothing to create. We'll read these files and build the images from them.

Open a clean host shell outside the SDK environment. Run all commands from the tutorial root.

```bash
git clone --depth 1 --branch 2025.02.1 https://gitlab.com/buildroot.org/buildroot.git buildroot
BR="$PWD/buildroot"
EXT="$PWD/buildroot-external"
cat "$EXT/external.desc" "$EXT/external.mk"
```

Buildroot takes the name `PRZESTAW` from `external.desc` and sets `BR2_EXTERNAL_PRZESTAW_PATH` to the external tree's directory. `external.mk` picks up every package's makefile, and `Config.in` pulls in each package's menu with `source`.

With `SITE_METHOD = local`, Buildroot copies files from the Yocto layer, so `buildroot-external` holds no second copy of the sources. Each package's license text (`LICENSE_FILES`) also comes from the recipe's `files/` directory, as in [lesson M2.03](../02-service/06-licenses.md).

## Commands side by side

| Task | Yocto with kas | Buildroot |
| --- | --- | --- |
| Start a configuration | `kas checkout kas.yml` | `make qemu_x86_64_defconfig` |
| Change options | kas file, `local.conf`, recipe | `make menuconfig`, defconfig fragment |
| Build one package | `bitbake udp-listener` | `make udp-listener` |
| Rebuild one package | `bitbake -C compile udp-listener` | `make udp-listener-dirclean udp-listener` |
| Second architecture | `kas-qemuarm64.yml` | `make qemu_aarch64_virt_defconfig` in a new output directory |
| Package list | `*.manifest` | `make legal-info`, `make show-info` |
| SDK | `bitbake <image> -c populate_sdk` | `make sdk` |

## One feed per configuration

`buildroot-external/Config.in` selects the feed. The menu appears when systemd, C++ and Python are enabled and GCC is version 10 or newer. Kconfig's `choice` allows exactly one feed. The individual packages have no menu entries, so you can't accidentally leave the other receiver enabled.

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

`buildroot-external/package/udp-listener/Config.in` enables the receiver only in the UDP variant. You know `udp-listener.mk` from [lesson M2.02](../02-service/05-receiver.md). Its install hook copies the unit edited in [lesson M3.01](../03-product/10-fifo.md).

```kconfig
config BR2_PACKAGE_UDP_LISTENER
	bool
	default y if BR2_TRADING_OFFLINE
```

## Package `trading-common`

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

The dash in the first column creates just the group. The `operator` account is locked, and `buildroot-external/board/przestaw/users_table.txt` adds it to that group:

```text
operator -1 operator -1 * /home/operator /bin/sh trading Operator account
```

## Package `quote-screen`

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

Make turns `$$@` into `$@`. That leaves `"$@"` in the installed script so the shell passes all arguments through to Python.

## Package `quote-generator`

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

## Package `quote-collector`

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

`select` enables the library and its TLS backend but doesn't set the build order. `QUOTE_COLLECTOR_DEPENDENCIES` tells Make to wait for the library before compiling the collector. Without that dependency, a parallel build could start compilation before the headers are installed.

## Two architectures, four output directories

Use the board files from **2025.02.1**: [x86-64 defconfig](https://github.com/buildroot/buildroot/blob/2025.02.1/configs/qemu_x86_64_defconfig) and [QEMU command](https://github.com/buildroot/buildroot/blob/2025.02.1/board/qemu/x86_64/readme.txt), [ARM64 defconfig](https://github.com/buildroot/buildroot/blob/2025.02.1/configs/qemu_aarch64_virt_defconfig) and [QEMU command](https://github.com/buildroot/buildroot/blob/2025.02.1/board/qemu/aarch64-virt/readme.txt). Both boards build host QEMU and request DHCP on `eth0`. They differ in the kernel, disk format and console.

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

In the same Bash shell, run the function below for both boards. It creates a separate output directory for each board and feed combination and passes that directory to Make with `O=`.

We combine the common fragment with the board defconfig before Kconfig runs rather than appending to `.config`. The [post-image script](https://github.com/buildroot/buildroot/blob/2025.02.1/board/qemu/post-image.sh) needs the original defconfig name to find its QEMU command.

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

In each directory, check the architecture (`BR2_x86_64` or `BR2_aarch64`) and compare the selected options with the table. If a symbol is missing, run `make -C br-aarch64-screen menuconfig` (substitute your directory) and press `/` to inspect its dependencies.

The 512 MiB filesystem is a starting point. If it fills up, check `du -sh br-aarch64-screen/target` and allow room for metadata.

| Output | Required | Must be absent |
| --- | --- | --- |
| `br-x86_64-screen`, `br-aarch64-screen` | `quote-screen`, `trading-common`, `udp-listener`, `quote-generator` | `quote-collector` |
| `br-x86_64-standalone`, `br-aarch64-standalone` | `quote-screen`, `trading-common`, `quote-collector`, `LIBCURL_OPENSSL` | `udp-listener`, `quote-generator` |

Save all four configurations and build the images. For each one, compare the executable's architecture with the directory name and the packages in the manifest with the table.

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

## Boot each image

Boot the final filesystem, not `target/`: Buildroot applies account and ownership changes while producing the image. The board scripts generate `images/start-qemu.sh` with the paths to their own host tools. On x86-64 use [serial-only mode](https://github.com/buildroot/buildroot/blob/2025.02.1/board/qemu/start-qemu.sh.in) (`bzImage`, `rootfs.ext2`, `ttyS0`). ARM64 already uses `-M virt -cpu cortex-a53 -nographic` (`Image`, `rootfs.ext4`, `ttyAMA0`). Both mount `/dev/vda`.

Run one command at a time. Before each standalone boot start the host server from [lesson M3.02](../03-product/11-https.md). Run the checks below in the guest, then `poweroff` before moving on.

```bash
br-x86_64-screen/images/start-qemu.sh --serial-only -- -m 1024
br-x86_64-standalone/images/start-qemu.sh --serial-only -- -m 1024
br-aarch64-screen/images/start-qemu.sh -- -m 1024
br-aarch64-standalone/images/start-qemu.sh -- -m 1024
```

Log in as root on the lab console. Check that `uname -m` reports `x86_64` or `aarch64` as appropriate and that the units for your variant are enabled.

After the commands below, repeat the guest checks in [lesson M3.03](../03-product/12-images.md). Over UDP, prices should change for all three symbols. Over HTTPS, the first request should fail verification and the second should succeed. Look for a fresh `AAA` quote on the screen. Don't run two FIFO readers at once.

```text
# uname -m
# cat /etc/issue
# id operator
# ls -ld /run/trading /run/trading/quotes.fifo
# systemctl list-unit-files | grep -E 'udp-listener|quote-'
```

<!-- OUTPUT: uname -m; systemctl list-unit-files | grep -E 'udp-listener|quote-' (Buildroot, both feeds on both boards) -->

On both architectures, check that the guest gets an address via DHCP, receives multicast traffic and verifies the TLS certificate. If a service is disabled, compare its `[Install]` section with the systemd preset rules, which determine which services are enabled by default.

Buildroot doesn't remove files left by a previous configuration. After a local receiver edit, for example, run `make -C br-x86_64-screen udp-listener-dirclean` and then `make -C br-x86_64-screen`. After renewing `lab.pem`, update both standalone images before booting them again:

```bash
for out in br-{x86_64,aarch64}-standalone; do
  make -C "$out" quote-collector-dirclean && make -C "$out" || break
done
```

On both architectures the screen should behave just as it did under Yocto. If quotes are missing, the next lesson shows where to start looking.

---

[Previous](19-sbom.md) · [Module](index.md) · [Course map](../index.md) · [Next](21-errors.md)
