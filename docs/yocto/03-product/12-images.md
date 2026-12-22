# M3.03. Exercise: two images and their kas files

We'll build separate images for UDP and HTTPS. Basing both on `przestaw-image.bb` would give the standalone image a UDP receiver it never uses.

Both images still need the same screen and operator account. Put the shared settings in `meta-przestaw/recipes-core/images/trading-common.inc`:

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

In `meta-przestaw/recipes-core/images/trading-screen-image.bb`, pull in those settings and add the generator and UDP receiver:

```bitbake
SUMMARY = "Trading screen fed by UDP multicast test quotes"

require trading-common.inc

IMAGE_INSTALL += " \
    quote-generator \
    udp-listener \
"
```

In `meta-przestaw/recipes-core/images/trading-standalone-image.bb`, install the collector and curl instead:

```bitbake
SUMMARY = "Standalone trading screen fed by an HTTPS collector"

require trading-common.inc

IMAGE_INSTALL += "quote-collector curl"
```

An image recipe doesn't produce another package. It assembles existing packages into a root filesystem and writes it in the formats specified by `IMAGE_FSTYPES`. Since `IMAGE_INSTALL` names packages, not recipes, the split from [lesson M2.05](../02-service/08-packages.md) lets us select just the packages we need from a recipe.

The `.inc` file is not found by `BBFILES` because it does not end in `.bb`. `require` looks for it next to the recipe that includes it, and stops the build if it is missing. `include` would silently skip a missing file.

## kas files

Both x86-64 images use `kas.yml`. The M3 snapshot defaults to `trading-screen-image`, but we'd like to choose the image explicitly for each build. We'll put each target in a small file of its own.

When you separate filenames with `:`, kas merges their settings. If both specify a target, the second wins. Create a directory for the two files:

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

Build the x86 images now. Save the ARM commands for [lesson M4.04](../04-system/16-arm64.md), when the second machine file is available.

| Image | Machine | Command |
| --- | --- | --- |
| `trading-screen-image` | `qemux86-64` | `kas build kas.yml:kas/trading-screen.yml` |
| `trading-screen-image` | `qemuarm64` | `kas build kas-qemuarm64.yml:kas/trading-screen.yml` |
| `trading-standalone-image` | `qemux86-64` | `kas build kas.yml:kas/trading-standalone.yml` |
| `trading-standalone-image` | `qemuarm64` | `kas build kas-qemuarm64.yml:kas/trading-standalone.yml` |

Before building, run `kas dump kas.yml:kas/trading-screen.yml`. In the merged configuration, `machine` should be `qemux86-64` and `target` should include `trading-screen-image`. Boot one guest at a time and shut it down with `poweroff` before starting the next.

## UDP in QEMU

Build and boot the image with the generator:

```bash
kas build kas.yml:kas/trading-screen.yml
kas shell kas.yml:kas/trading-screen.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

<!-- OUTPUT: kas build kas.yml:kas/trading-screen.yml (last lines) -->

Log in as `root` in QEMU. Check the multicast route, service states and FIFO permissions:

```text
# ip -4 route get 239.255.0.1
# systemctl status quote-generator udp-listener
# ls -l /run/trading/
# id operator
```

<!-- OUTPUT: systemctl status quote-generator udp-listener; ls -l /run/trading/; id operator (guest) -->

Both services should be `active (running)`. Look for a leading `p` in the listing for `/run/trading/quotes.fifo`. The pipe should belong to `trading`, and `id operator` should list that group. That's what lets the operator read quotes.

Confirm that the HTTPS collector is absent and Python can import the generator's modules. Then start the screen as the operator:

```text
# test ! -e /usr/bin/quote-collector
# python3 -c 'import argparse, math, random, socket'
# su - operator -c 'test -r /run/trading/quotes.fifo && quote-screen'
```

The screen shows rows for `AAA`, `BBB` and `CCC`, and the prices change.
Press `Ctrl-C` to leave the screen.

> Check the guest route as in [lesson M3.01](../03-product/10-fifo.md), not the host route. If DHCP finished after the services started, run `systemctl restart udp-listener quote-generator` once the route is ready. Look for `payload=` in `journalctl -u udp-listener -b`.

## HTTPS in QEMU

After shutting down the first guest, build and boot the collector image:

```bash
kas build kas.yml:kas/trading-standalone.yml
kas shell kas.yml:kas/trading-standalone.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

<!-- OUTPUT: kas build kas.yml:kas/trading-standalone.yml (last lines) -->

If `feed.py` isn't running, start it on the host as in [lesson M3.02](../03-product/11-https.md). Compare the host and guest clocks and confirm that neither the generator nor the UDP receiver is installed. Repeat both TLS tests and inspect the collector's status and journal before starting the screen:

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

The first request should fail certificate verification and the second should return an `AAA` quote. The price stays the same, but each new timestamp brings the displayed age back down. Stop the host server and watch the age increase. Restart it before booting the next guest.

The lab URL assumes SLIRP exposes the host at `10.0.2.2`. Check the QEMU arguments and test the URL from the guest. If the address differs, change the certificate SAN and URL, restart the server and rebuild. Don't disable verification with `-k`.

Both images now use the same screen. In the lab you'll tell which feed is running from the quotes themselves.

---

[Previous](11-https.md) · [Module](index.md) · [Course map](../index.md) · [Next](milestone.md)
