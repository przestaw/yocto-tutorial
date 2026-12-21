# 21. Common errors

**Goal:** Distinguish an inactive layer from a missing recipe.

**Time:** [log analysis](../index.md#timing) · no build

**Requires:** [20. The same product in Buildroot](20-buildroot.md)

## Steps

| Symptom | Cause | Fix |
| --- | --- | --- |
| `Layer ... is not compatible with the core layer` | `LAYERSERIES_COMPAT` does not name the current release series. | Set `LAYERSERIES_COMPAT_przestaw = "wrynose"`. |
| `Nothing PROVIDES 'quote-screen'` | The recipe is outside the `BBFILES` pattern or the layer is not active. | Check the path `recipes-*/*/*.bb` and `bitbake-layers show-layers`. |
| `Unable to get checksum for quote-collector SRC_URI entry lab.pem: file could not be found` | A `file://` entry points to a missing file. BitBake checks it while parsing, so every build stops, not only this recipe. | Issue `lab.pem` as in [lesson 11](../03-product/11-https.md). Do not commit it. |
| `LIC_FILES_CHKSUM points to an invalid file` or a checksum mismatch | Wrong path or MD5 in `LIC_FILES_CHKSUM`. | Compute `md5sum` of the file again. Read the license text before you update the value. |
| `QA Issue: ... installed but not shipped` | `do_install` writes a file that no package lists in `FILES`. | Add the path to `FILES:${PN}`, for example `tmpfiles.d` in [lesson 10](../03-product/10-fifo.md). |
| `QA Issue: ... dev-so` or `-dev` content in `${PN}` | A `.so` link lands in the main package. | Install only the versioned library in `${PN}`. Leave the `.so` link to `${PN}-dev`. |
| CMake cannot find `libsystemd` or `libcurl` | The library is missing from `DEPENDS`, or `pkg-config` is missing. | Add the recipe to `DEPENDS` and `inherit pkgconfig`. |
| The service does not start, `status=217/USER` | The user from `User=` does not exist. | Check `USERADD_PARAM` and `USERADD_PACKAGES`. |
| `quote-screen`: `Permission denied` on the FIFO | The user is not in the `trading` group. | Check `id operator` and `EXTRA_USERS_PARAMS`. |
| The screen shows no rows | No datagrams arrive, or no writer opened the FIFO. | Read `journalctl -u udp-listener -b`. Check `ip route` for multicast. |
| `forwarded` rises but the screen rejects lines | Wrong clock, repeated timestamp or invalid bid/ask. | Compare `date -u` on both machines and pass one record through `quotes.py`. |
| HTTPS fails before any quote arrives | Wrong trust file, address or date. | Repeat the two `curl` checks and compare the certificate SAN with the URL. |
| `ModuleNotFoundError` in Python on the target | The module is in a separate `python3-*` package. | Find the package with `oe-pkgdata-util find-path`. Add it to `RDEPENDS`. |
| The kernel option is missing despite the `.cfg` | A dependency of the option is off. | Read the output of `bitbake -c kernel_configcheck -f virtual/kernel`. |
| A task runs again without a visible change | A signature input changed. | Run `bitbake-diffsigs -t <recipe> <task>`. |
| Disk full during the build | The build directory and caches outgrow the disk. | Add `INHERIT += "rm_work"`. Clean old objects in `SSTATE_DIR`. |

## Check

```bash
kas shell kas.yml -c "bitbake-layers show-recipes quote-screen"
```

Find quote-screen in the product layer.

## Pitfalls

Resolve parse errors before checking package contents. [Common errors](#steps).

---

[Previous](20-buildroot.md) · [Module](index.md) · [Course map](../index.md) · [Next](22-production.md)
