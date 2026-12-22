# M4.01. Option: read-only root file system

Losing power during a write can damage the root filesystem. We'll mount `/` read-only and check that the receiver can still pass quotes through the FIFO.

Save your work on your exercise branch and keep the certificate from lesson M3.02. Create a branch from `m4-arm64`, which already includes the system changes and ARM64 configuration:

```bash
git status --short
git switch -c lab-m4 m4-arm64
```

The `read-only-rootfs` image feature mounts `/` read-only. You may remember this example from `przestaw-image.bb`:

```bitbake
# Optional: uncomment to mount the root filesystem read-only at boot.
# IMAGE_FEATURES += "read-only-rootfs"
```

Nothing can write to `/` at first boot. That's why the Security Manual requires all post-install scripts to run when the image is built. Configure accounts before boot too.

The two product images use `trading-common.inc`, not `przestaw-image.bb`. Leave both files alone. For this exercise, use the existing kas overlay `kas/read-only.yml`:

```yaml
header:
  version: 14

local_conf_header:
  read-only: |
    EXTRA_IMAGE_FEATURES += "read-only-rootfs"
```

Add it to the kas configuration, build the image and boot it in QEMU:

```bash
kas build kas.yml:kas/trading-screen.yml:kas/read-only.yml
kas shell kas.yml:kas/trading-screen.yml:kas/read-only.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

On the guest's serial console, check the mount options, try creating a file and look for the pipe:

```text
# grep ' / ' /proc/mounts
# touch /test-file
# ls -l /run/trading/
```

<!-- OUTPUT: grep ' / ' /proc/mounts; touch /test-file; ls -l /run/trading/ (guest) -->

Look for `ro` in the mount options for `/`. The `touch` command should fail with a read-only filesystem error, yet the FIFO should still be there.

The system mounts `/run` and `/var/volatile` separately as writable `tmpfs` filesystems. Our programs write only to `/run/trading`. Start `quote-screen` via `su` as in M3. Quotes should appear as before.

Next we'll change the login banner at build time.

**Buildroot (not a Yocto step)**

Disable `BR2_TARGET_GENERIC_REMOUNT_ROOTFS_RW`. The root file system then stays read-only after boot.

---

[Previous](../03-product/milestone.md) · [Module](index.md) · [Course map](../index.md) · [Next](14-append.md)
