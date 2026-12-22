# M5.09. Update `udp-listener` without rebuilding the image

We'll update the receiver in a running system by installing just one package. The journal will tell us whether the new code ran, and the screen will show whether quotes still get through.

Keep `lab.pem` from [M3.02](../03-product/11-https.md) because BitBake parses the collector recipe even for the offline image.

Commit any changes from lesson M5.01 on your own branch. Once the working tree is clean, check out the tag with the [M5.09 files](https://github.com/przestaw/yocto-tutorial/tree/m5-1-updates) from the repository root:

```bash
git status --short
git switch --detach m5-1-updates
```

## 1. Prepare the guest once

In M5 we tested a standalone image with the root password locked. Here we need the writable **screen** image on `qemux86-64`, without `prod.yml` or `read-only.yml`. Our original screen image didn't include a package database, so we need a new baseline. Build it once, or reuse an image you already built with these settings.

```bash
export KAS_BUILD_DIR="$PWD/build-m51"
base=kas.yml:kas/trading-screen.yml:kas/updates.yml
kas build "$base"
```

`kas/updates.yml` selects `package_ipk`. The `package-management` feature keeps `opkg` and the installed package database in the image. We'll use `curl` in the guest to download the package. See [Runtime package management](https://docs.yoctoproject.org/6.0/dev-manual/packages.html#using-runtime-package-management).

## 2. Build the update, not the image

In the same host terminal, add `kas/updates-r1.yml`. It keeps the software version (`PV`) at `1.0` and raises the recipe revision (`PR`) from `r0` to `r1` only for `udp-listener`. The patch in `meta-przestaw/recipes-apps/udp-listener/files/` adds `listener-r1` to each packet log line. It leaves the bytes sent to the FIFO alone.

```bash
update="$base:kas/updates-r1.yml"
kas build --target udp-listener "$update"
```

BitBake can build prerequisites and produce subpackages. It does not need to assemble another root filesystem. Select only the runtime IPK for this build's architecture and copy it into a fresh directory:

```bash
kas shell "$update" -c '
  set -e
  dir=$(bitbake-getvar -r udp-listener --value DEPLOY_DIR_IPK)
  arch=$(bitbake-getvar -r udp-listener --value PACKAGE_ARCH)
  mkdir public-ipk
  cp "$dir/$arch/udp-listener_1.0-r1_$arch.ipk" public-ipk/listener.ipk
  sha256sum public-ipk/listener.ipk
'
```

Note the checksum. If `public-ipk` already exists, move the old directory aside before repeating the copy. Boot the **original** image in this terminal:

```bash
kas shell "$base" -c "runqemu qemux86-64 trading-screen-image nographic slirp snapshot"
```

## 3. Check the baseline and install one file

Log in as `root` on the guest console. Check that `1.0-r0` is installed and recent datagram entries don't yet contain `listener-r1`. To detect changes to other packages after the update, save a checksum of their names and versions.

```text
# opkg status udp-listener
# journalctl -b -u udp-listener -n 10 --no-pager
# others() { opkg list-installed | grep -v '^udp-listener ' | sort | sha256sum; }
# others > /run/others.before
```

Open a second **host** terminal at the repository root. Serve only the directory containing the staged package:

```bash
python3 -m http.server 8080 --bind 127.0.0.1 --directory build-m51/public-ipk
```

Back in the **guest**, SLIRP makes the host's loopback interface available at `10.0.2.2`. Download the package and compute its checksum:

```text
# curl -fS http://10.0.2.2:8080/listener.ipk -o /run/listener.ipk && sha256sum /run/listener.ipk
```

Stop if the download failed or the checksum differs from the host's. If the checksums match, install the package and restart the receiver. All dependencies are already installed, so there's no need for a feed index or a system-wide upgrade.

```text
# opkg install /run/listener.ipk && systemctl restart udp-listener
```

## 4. Verify the update and reboot

Wait for new datagrams. In the same guest shell, check the installed version, compare checksums and inspect the quotes:

```text
# opkg status udp-listener
# others
# cat /run/others.before
# systemctl is-active udp-listener
# journalctl -b -u udp-listener -n 20 --no-pager | grep 'listener-r1 from='
# su - operator -c quote-screen
```

You should see `1.0-r1` installed and matching checksums for the other packages. Check that the receiver is active and the new marker appears in its journal. Prices for `AAA`, `BBB` and `CCC` should keep changing.

Exit the screen with Ctrl-C. Stop the HTTP server with Ctrl-C in its terminal and run `poweroff` in the guest. Boot again with the same `runqemu` command and check `opkg status udp-listener`. In `snapshot` mode QEMU discards changes at shutdown, so you should see `1.0-r0` again. Power off the guest.

- Missing `opkg` or no installed listener record? Check the baseline configuration. Building an IPK cannot add a database to a running guest.
- If `opkg` reports missing dependencies or a wrong architecture, check the build directory and machine. Do not force installation.
- If there are no packets, check the multicast route and generator as in [lesson M3.03](../03-product/12-images.md).

The image manifest and SBOM still describe the baseline. In this lab we transfer an unsigned package over HTTP and use a [QEMU snapshot](https://docs.yoctoproject.org/6.0/dev-manual/qemu.html). Matching checksums don't establish who supplied the package, and a snapshot is no substitute for a production rollback mechanism.

[Common errors](21-errors.md)

## Check yourself

??? question "Why build a baseline if updates need no new image?"

    This exercise needs a writable filesystem, `opkg` and its database. Once they are in place, the next listener revision needs only a package.

??? question "Why change PR when the C++ project version stays at 1.0?"

    The patch changes the packaged binary. A higher revision lets the package manager distinguish the update from the installed build.

??? question "What does the marked log prove that opkg status cannot?"

    `opkg status` tells you which version is installed. The marker proves the running listener executed the patched code when it received a datagram. The screen separately checks that the FIFO still carries usable quotes.

---

[Previous](milestone.md) · [Module](index.md) · [Course map](../index.md) · [Next](26-tests.md)
