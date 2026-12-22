# M4.02. Changing a recipe from another layer: `.bbappend`

The login banner comes from `/etc/issue`. To replace it in both images, we'll leave OE-Core alone and extend the `base-files` recipe with a `.bbappend` in our own layer.

Open `meta-przestaw/recipes-core/base-files/base-files_%.bbappend`. The `%` matches any recipe version:

```bitbake
FILESEXTRAPATHS:prepend:przestaw := "${THISDIR}/files:"

SRC_URI:append:przestaw = " file://issue"

do_install:append:przestaw() {
    install -m 0644 ${UNPACKDIR}/issue ${D}${sysconfdir}/issue
}
```

The `:przestaw` suffix limits the change to builds with `OVERRIDES:append = ":przestaw"` in `kas.yml`. In those builds, `SRC_URI` includes an extra file, `issue`, and our copy replaces the original at the end of `do_install`.

Here's `meta-przestaw/recipes-core/base-files/files/issue`:

```text
przestaw-image (Yocto 6.0 Wrynose) \n \l
```

`FILESEXTRAPATHS:prepend` makes BitBake search this layer's `files/` first.
`:=` expands `${THISDIR}` at parse time, so it points to the layer, not to OE-Core. Keep the trailing colon to separate search paths.

Check which appends apply to a recipe:

```bash
kas shell kas.yml -c "bitbake-layers show-appends base-files"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-layers show-appends base-files" -->

Look for `meta-przestaw/recipes-core/base-files/base-files_%.bbappend`. Both product images use the same `base-files` recipe, so both currently display `przestaw-image (Yocto 6.0 Wrynose)` before the login prompt.

On your exercise branch, replace the banner in `issue` with `Lightweight Trading Information Screen \n \l`. Rebuild and boot the image:

```bash
kas build kas.yml:kas/trading-screen.yml
kas shell kas.yml:kas/trading-screen.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

In QEMU, read the installed file:

```text
# cat /etc/issue
```

Look for `Lightweight Trading Information Screen` instead of `przestaw-image`. Next we'll use another `.bbappend` to add a kernel configuration fragment.

**Buildroot (not a Yocto step)**

In Buildroot, `BR2_ROOTFS_OVERLAY` points to a directory of files to copy over the root filesystem. Here `buildroot-external/board/przestaw/rootfs-overlay/etc/issue` replaces `/etc/issue`.

---

[Previous](13-read-only.md) · [Module](index.md) · [Course map](../index.md) · [Next](15-kernel.md)
