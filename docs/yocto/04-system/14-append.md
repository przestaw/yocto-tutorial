# M4.02. Changing a recipe from another layer: `.bbappend`

The login banner comes from `/etc/issue`. To change it without editing OE-Core, extend `base-files` with a `.bbappend`. The `%` matches any version.

Only builds with `OVERRIDES:append = ":przestaw"` in `kas.yml` apply these changes.

`meta-przestaw/recipes-core/base-files/base-files_%.bbappend` in the repository:

```bitbake
FILESEXTRAPATHS:prepend:przestaw := "${THISDIR}/files:"

SRC_URI:append:przestaw = " file://issue"

do_install:append:przestaw() {
    install -m 0644 ${UNPACKDIR}/issue ${D}${sysconfdir}/issue
}
```

`meta-przestaw/recipes-core/base-files/files/issue`:

```text
przestaw-image (Yocto 6.0 Wrynose) \n \l
```

`FILESEXTRAPATHS:prepend` makes BitBake search `files/` of this layer first.
`:=` expands `${THISDIR}` at parse time, so it points to the layer, not to OE-Core. Keep the trailing colon to separate search paths.

Check which appends apply to a recipe:

```bash
kas shell kas.yml -c "bitbake-layers show-appends base-files"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-layers show-appends base-files" -->

The output lists `meta-przestaw/recipes-core/base-files/base-files_%.bbappend`.
After boot, the login prompt starts with `przestaw-image (Yocto 6.0 Wrynose)`.

`base-files` is one recipe for all images, so both product images show the same text.
On your exercise branch, replace the banner in `issue` with `Lightweight Trading Information Screen \n \l`. Rebuild and boot the image:

```bash
kas build kas.yml:kas/trading-screen.yml
kas shell kas.yml:kas/trading-screen.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

In QEMU:

```bash
cat /etc/issue
```

Look for `Lightweight Trading Information Screen` instead of `przestaw-image`.

**Buildroot (not a Yocto step)**

Buildroot changes target files with a root file system overlay.
`buildroot-external/board/przestaw/rootfs-overlay/etc/issue` replaces `/etc/issue`.
`BR2_ROOTFS_OVERLAY` points to that directory.

---

[Previous](13-read-only.md) · [Module](index.md) · [Course map](../index.md) · [Next](15-kernel.md)
