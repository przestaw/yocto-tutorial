# 12. Exercise: two images and their kas files

**Goal:** Select a feed by building a different image.

**Time:** [two guest sessions](../index.md#timing) · time the build separately

**Requires:** [11. Exercise: HTTPS collector with libcurl](11-https.md)

## Steps

Start with what you can remove. If you inherit `przestaw-image.bb`, the standalone image gets a UDP receiver it will never use. Put only the shared packages and account in `meta-przestaw/recipes-core/images/trading-common.inc`:

```bitbake
LICENSE = "MIT"

inherit core-image extrausers features_check

REQUIRED_DISTRO_FEATURES = "systemd"

IMAGE_FEATURES += "ssh-server-dropbear"

IMAGE_INSTALL += " \
    quote-screen \
    iproute2 \
"

EXTRA_USERS_PARAMS = " \
    useradd -m -g users -s /bin/sh -G trading operator; \
"

# Optional: mount the root filesystem read-only (see below).
# IMAGE_FEATURES += "read-only-rootfs"
```

`meta-przestaw/recipes-core/images/trading-screen-image.bb`:

```bitbake
SUMMARY = "Trading screen fed by UDP multicast test quotes"

require trading-common.inc

IMAGE_INSTALL += " \
    quote-generator \
    udp-listener \
"
```

`meta-przestaw/recipes-core/images/trading-standalone-image.bb`:

```bitbake
SUMMARY = "Standalone trading screen fed by an HTTPS collector"

require trading-common.inc

IMAGE_INSTALL += "quote-collector curl"
```

An image recipe produces no package. It collects packages into a root filesystem and writes it out in the formats from `IMAGE_FSTYPES`. `IMAGE_INSTALL` names packages, not recipes, which is why the split from [lesson 8](../02-service/08-packages.md) pays off.

The `.inc` file is not found by `BBFILES` because it does not end in `.bb`. `require` looks for it next to the recipe that includes it, and stops the build if it is missing. `include` would silently skip a missing file.

### kas files

Use `kas.yml` for x86-64. The M3 snapshot sets `trading-screen-image` as the default target. These overlays select the target explicitly.
kas merges several files given with `:`. A later file overrides an earlier one.

```bash
mkdir -p kas
```

`kas/trading-screen.yml`:

```yaml
header:
  version: 14

target:
  - trading-screen-image
```

`kas/trading-standalone.yml`:

```yaml
header:
  version: 14

target:
  - trading-standalone-image
```

Build the x86 images now. Save the ARM commands for [lesson 16](../04-system/16-arm64.md), when the second machine file is available.

| Image | Machine | Command |
| --- | --- | --- |
| `trading-screen-image` | `qemux86-64` | `kas build kas.yml:kas/trading-screen.yml` |
| `trading-screen-image` | `qemuarm64` | `kas build kas-qemuarm64.yml:kas/trading-screen.yml` |
| `trading-standalone-image` | `qemux86-64` | `kas build kas.yml:kas/trading-standalone.yml` |
| `trading-standalone-image` | `qemuarm64` | `kas build kas-qemuarm64.yml:kas/trading-standalone.yml` |

Run `kas dump kas.yml:kas/trading-screen.yml` first. Check `machine` and `target`, then boot one guest at a time. Shut down with `poweroff` before changing machines.

Build and boot the offline image:

```bash
kas build kas.yml:kas/trading-screen.yml
kas shell kas.yml:kas/trading-screen.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

<!-- OUTPUT: kas build kas.yml:kas/trading-screen.yml (last lines) -->

Check the services and the FIFO in the guest as `root`:

```text
# ip -4 route get 239.255.0.1
# systemctl status quote-generator udp-listener
# ls -l /run/trading/
# id operator
```

<!-- OUTPUT: systemctl status quote-generator udp-listener; ls -l /run/trading/; id operator (guest) -->

Both services are `active (running)`.
`/run/trading/quotes.fifo` starts with `p` and belongs to the group `trading`.
`id operator` lists the group `trading`.

```text
# test ! -e /usr/bin/quote-collector
# python3 -c 'import argparse, math, random, socket'
# su - operator -c 'test -r /run/trading/quotes.fifo && quote-screen'
```

The screen shows rows for `AAA`, `BBB` and `CCC`, and the prices change.
Press `Ctrl-C` to leave the screen.

> Check the guest route as in [lesson 10](../03-product/10-fifo.md), not the host route. If DHCP finished after the services started, run `systemctl restart udp-listener quote-generator` once the route is ready. Look for `payload=` in `journalctl -u udp-listener -b`.

Build and boot the standalone image:

```bash
kas build kas.yml:kas/trading-standalone.yml
kas shell kas.yml:kas/trading-standalone.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

<!-- OUTPUT: kas build kas.yml:kas/trading-standalone.yml (last lines) -->

Start `feed.py` on the host as in [lesson 11](../03-product/11-https.md) if necessary. Compare clocks, check that neither offline binary is present and repeat the TLS pair. Stop the host server to watch the age increase, then restart it before the next guest.

```text
# date -u
# test ! -e /usr/bin/udp-listener && test ! -e /usr/bin/quote-generator
# curl -fsS https://10.0.2.2:8443/quotes
# curl -fsS --cacert /etc/quote-lab.pem https://10.0.2.2:8443/quotes
# systemctl status quote-collector
# journalctl -u quote-collector -b
# su - operator -c quote-screen
```

<!-- OUTPUT: journalctl -u quote-collector -b (guest) -->

The lab URL assumes SLIRP exposes the host at `10.0.2.2`. Check the QEMU arguments and test the URL from the guest. If the address differs, change the certificate SAN and URL, restart the server and rebuild. Never use `-k`.

## Check

In QEMU:

```bash
su - operator -c quote-screen
```

Expect three changing symbols offline and AAA over HTTPS.

## Pitfalls

Inside the guest localhost is not the host. [Common errors](../05-release/21-errors.md).

---

[Previous](11-https.md) · [Module](index.md) · [Course map](../index.md) · [Next](milestone.md)
