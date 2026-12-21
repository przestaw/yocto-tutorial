# M2.03. Licenses

Every image contains code under many licenses.
The build system records them and stops on a mismatch.

`LICENSE` names the license with an SPDX (Software Package Data Exchange) identifier.
`LIC_FILES_CHKSUM` points to the license text and its MD5 checksum.
The `do_populate_lic` task compares the checksum with the file.
If the text changes, the build stops with an error. Review the revised license before updating the checksum.

`udp-listener` ships its own `LICENSE` file:

```bitbake
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=453bc82b5f57c4beb94be303b01063cc"
```

The new recipes in chapters M3.01 and M3.02 have no license file of their own.
They point to the common MIT text in OE-Core:

```bitbake
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
```

Compute the checksum of a license file:

```bash
md5sum meta-przestaw/recipes-apps/udp-listener/files/LICENSE
```

<!-- OUTPUT: md5sum meta-przestaw/recipes-apps/udp-listener/files/LICENSE -->

If the checksum differs, [review the license change](../05-release/21-errors.md) before updating `LIC_FILES_CHKSUM`.

For closed code, use `LICENSE = "CLOSED"`. Then `LIC_FILES_CHKSUM` is not needed.

---

[Previous](05-receiver.md) · [Module](index.md) · [Course map](../index.md) · [Next](07-systemd.md)
