# 13. Option: read-only root file system

**Goal:** Keep the FIFO writable with a read-only root.

**Time:** [mount checks](../index.md#timing) · time the build separately

**Requires:** [M3](../03-product/milestone.md)

## Steps

Save your work on your exercise branch first. The M4 snapshot includes the system changes and ARM64 configuration. Keep the certificate from lesson 11.

```bash
git status --short
git switch -c lab-m4 m4-arm64-en
```

A device that loses power during a write can damage its root file system.
A read-only root file system removes that risk for `/`.

The `read-only-rootfs` image feature mounts `/` read-only.
`przestaw-image.bb` contains the line as a comment:

```bitbake
# Optional: uncomment to mount the root filesystem read-only at boot.
# IMAGE_FEATURES += "read-only-rootfs"
```

The Security Manual states that every post-install script then has to run at build time, not at first boot.
Run-time data has to go to `tmpfs` mounts such as `/run` and `/var/volatile`.
The product writes only to `/run/trading`, which is a `tmpfs`.

Enable the feature for one build with a separate kas file, `kas/read-only.yml`:

```yaml
header:
  version: 14

local_conf_header:
  read-only: |
    EXTRA_IMAGE_FEATURES += "read-only-rootfs"
```

```bash
kas build kas.yml:kas/trading-screen.yml:kas/read-only.yml
kas shell kas.yml:kas/trading-screen.yml:kas/read-only.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

In the guest:

```text
# grep ' / ' /proc/mounts
# touch /test-file
# ls -l /run/trading/
```

<!-- OUTPUT: grep ' / ' /proc/mounts; touch /test-file; ls -l /run/trading/ (guest) -->

Look for `ro` in the mount options for `/`.
`touch` fails with a read-only file system error.
The FIFO exists, and `quote-screen` works as before.

Use the serial console and `su`. On a read-only root filesystem, configure accounts before boot.

**Buildroot comparison (not a Yocto step).**
Disable `BR2_TARGET_GENERIC_REMOUNT_ROOTFS_RW`. The root file system then stays read-only after boot.

## Check

In QEMU:

```bash
grep ' / ' /proc/mounts && test -p /run/trading/quotes.fifo
```

Root mounts read-only and the FIFO exists.

## Pitfalls

Post-install scripts cannot assume a writable first boot. [Common errors](../05-release/21-errors.md).

---

[Previous](../03-product/milestone.md) · [Module](index.md) · [Course map](../index.md) · [Next](14-append.md)
