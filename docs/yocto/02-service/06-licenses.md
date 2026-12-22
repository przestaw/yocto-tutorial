# M2.03. Licenses

An image combines code under many licenses. Yocto records each one. We'll use the receiver to see how it detects a change in the license text.

`LICENSE` names the license with an SPDX (Software Package Data Exchange) identifier. The name alone won't reveal changes, so `LIC_FILES_CHKSUM` also specifies the file containing the text and its MD5 checksum. If `do_populate_lic` computes a different checksum from that file, the build fails.

`udp-listener` ships its own `LICENSE` file:

```bitbake
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=453bc82b5f57c4beb94be303b01063cc"
```

The components we add in M3.01 and M3.02 also use the MIT license. Each has a `files/LICENSE` file, but their recipes check the shared MIT text in OE-Core instead:

```bitbake
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
```

Compute the checksum of the receiver's license file and compare it with the first recipe above:

```bash
md5sum meta-przestaw/recipes-apps/udp-listener/files/LICENSE
```

<!-- OUTPUT: md5sum meta-przestaw/recipes-apps/udp-listener/files/LICENSE -->

If the checksum differs, [review the license change](../05-release/21-errors.md) before updating `LIC_FILES_CHKSUM`.

For closed code, use `LICENSE = "CLOSED"`. Then `LIC_FILES_CHKSUM` is not needed.

With the license checked, we'll build the full image and see how systemd starts the receiver.

---

[Previous](05-receiver.md) · [Module](index.md) · [Course map](../index.md) · [Next](07-systemd.md)
