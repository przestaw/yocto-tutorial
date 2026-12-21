# M5.1. Update `udp-listener` without rebuilding the image

**Goal:** Update the running guest with one IPK and verify that quotes still reach the screen.

**Time:** [package upgrade](../index.md#timing) · time the build separately

**Requires:** [M5](milestone.md), Yocto 6.0 Wrynose and your own `lab.pem` from [lesson 11](../03-product/11-https.md). BitBake parses the collector recipe even for the offline screen.

## Steps

Start with the [M5.1 files](https://github.com/przestaw/yocto-tutorial/tree/m5-1-updates-en) on `course_en`. Save any changes from lesson 17 on your own branch first. Work from the repository root.

```bash
git status --short
git switch --detach m5-1-updates-en
```

### 1. Prepare the guest once

M5 tested a locked-down standalone image. Here we need the writable **screen** image on `qemux86-64`, without `prod.yml` or `read-only.yml`. The original screen build did not request a package database. Build this baseline once, or reuse it if you already built it with these settings.

```bash
export KAS_BUILD_DIR="$PWD/build-m51"
base=kas.yml:kas/trading-screen.yml:kas/updates.yml
kas build "$base"
```

`kas/updates.yml` selects `package_ipk`. The `package-management` feature keeps `opkg` and the installed package database in the image. `curl` downloads the file. See [Runtime package management](https://docs.yoctoproject.org/6.0/dev-manual/packages.html#using-runtime-package-management).

### 2. Build the update, not the image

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

### 3. Check the baseline and install one file

Log in as `root` on the guest console. Check for `1.0-r0` and fresh packet logs without `listener-r1`. Save a checksum of the other installed package names and versions.

```bash
opkg status udp-listener
journalctl -b -u udp-listener -n 10 --no-pager
others() { opkg list-installed | grep -v '^udp-listener ' | sort | sha256sum; }
others > /run/others.before
```

In a second **host** terminal serve only the staged file, not the repository:

```bash
python3 -m http.server 8080 --bind 127.0.0.1 --directory build-m51/public-ipk
```

In the **guest**, SLIRP exposes the host loopback at `10.0.2.2`:

```bash
curl -fS http://10.0.2.2:8080/listener.ipk -o /run/listener.ipk &&
sha256sum /run/listener.ipk
```

Stop if the download failed or the checksum differs from the host's. All dependencies are already installed, so a local file is enough. No feed index or system-wide upgrade is needed.

```bash
opkg install /run/listener.ipk &&
systemctl restart udp-listener
```

## Check

Wait for new packets, then run in the same guest shell:

```bash
opkg status udp-listener
others
cat /run/others.before
systemctl is-active udp-listener
journalctl -b -u udp-listener -n 20 --no-pager | grep 'listener-r1 from='
su - operator -c quote-screen
```

Require `1.0-r1` with installed status, identical checksums for the other packages, an active listener, marked packets and changing prices for `AAA`, `BBB` and `CCC`. Exit the screen with Ctrl-C. Stop the HTTP server with Ctrl-C in its terminal and run `poweroff` in the guest. Boot again with the same `runqemu` command and check `opkg status udp-listener`: `snapshot` discarded the update, so the baseline must still have `1.0-r0`. Power off again.

## Pitfalls

- Missing `opkg` or no installed listener record? Check the baseline configuration. Building an IPK cannot add a database to a running guest.
- If `opkg` reports missing dependencies or a wrong architecture, check the build directory and machine. Do not force installation. If there are no packets, check the multicast route and generator as in [lesson 12](../03-product/12-images.md).

The image manifest and SBOM still describe the baseline. This lab uses unsigned HTTP transfers and a [QEMU snapshot](https://docs.yoctoproject.org/6.0/dev-manual/qemu.html), not authenticated distribution or a production rollback mechanism.

[Common errors](21-errors.md)

## Check yourself

??? question "Why build a baseline if updates need no new image?"

    This exercise needs a writable filesystem, `opkg` and its database. Once they are in place, the next listener revision needs only a package.

??? question "Why change PR when the C++ project version stays at 1.0?"

    The patch changes the packaged binary. A higher revision lets the package manager distinguish the update from the installed build.

??? question "What does the marked log prove that opkg status cannot?"

    The running listener has executed the patched code on a received packet. The screen separately checks that the FIFO still carries usable quotes.

---

[Previous](milestone.md) · [Module](index.md) · [Course map](../index.md) · [Next](26-tests.md)
