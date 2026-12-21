# 8. Dependencies, `PACKAGECONFIG`, `-dev` and `-dbg` packages

**Goal:** Identify the package that supplies a file.

**Time:** [package inspection](../index.md#timing) · time the build separately

**Requires:** [7. systemd](07-systemd.md)

## Steps

A program needs libraries at build time and at run time.
In Yocto these are two different lists.

| Variable | Meaning | Example |
| --- | --- | --- |
| `DEPENDS` | Build time. The headers and libraries of these recipes are in the recipe sysroot. | `DEPENDS = "curl"` |
| `RDEPENDS:${PN}` | Run time. These packages are installed together with the package. | `RDEPENDS:${PN} = "ca-certificates"` |

During `do_package`, the shared library scanner reads ELF `NEEDED` entries and adds dependencies on their providers. It cannot infer which scripts you start, which modules Python imports or which CA bundle you open. Declare those separately.

### `PACKAGECONFIG`

`PACKAGECONFIG` turns optional features of a recipe on and off.
`udp-listener` has one feature:

```bitbake
PACKAGECONFIG ??= "${@bb.utils.filter('DISTRO_FEATURES', 'systemd', d)}"
PACKAGECONFIG[systemd] = "-DWITH_SYSTEMD=ON,-DWITH_SYSTEMD=OFF,systemd"
```

The fields of `PACKAGECONFIG[name]` are separated by commas:

1. the CMake option when the feature is on;
2. the CMake option when the feature is off;
3. the build dependency added when the feature is on (`DEPENDS`);
4. the run-time dependency added when the feature is on (`RDEPENDS`). It is empty here.

`??=` sets a weak default. The default enables `systemd` when the distribution has systemd.

Turn the feature off for one build and look at the effect:

```bash
kas shell kas.yml -c "bitbake-getvar -r udp-listener PACKAGECONFIG && bitbake-getvar -r udp-listener --value DEPENDS"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar -r udp-listener PACKAGECONFIG && bitbake-getvar -r udp-listener --value DEPENDS" -->

Add this block to `local_conf_header` in `kas.yml`, run the command again and compare:

```yaml
  no-sd-notify: |
    PACKAGECONFIG:remove:pn-udp-listener = "systemd"
```

`PACKAGECONFIG` no longer contains `systemd`, and `DEPENDS` no longer contains `systemd`.
`bitbake-getvar` also shows the file and line that set each value.
Remove the block after the exercise.

The same mechanism controls other recipes.
Check which features `curl` builds with:

```bash
kas shell kas.yml -c "bitbake-getvar -r curl PACKAGECONFIG"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar -r curl PACKAGECONFIG" -->

In OE-Core’s Wrynose `curl_8.19.0.bb`, `COMMON_PACKAGECONFIG` includes `openssl`. Check your resolved value too: a distribution can override it.

### `-dev` and `-dbg` packages

One recipe produces several packages. For a library recipe these are typically:

| Package | Content |
| --- | --- |
| `${PN}` | programs and shared libraries for run time |
| `${PN}-dev` | headers, `.so` links, `pkg-config` and CMake files |
| `${PN}-dbg` | debug symbols split from the binaries |
| `${PN}-staticdev` | static libraries |
| `${PN}-doc` | documentation |

`PACKAGES` gives the order in which `FILES` patterns claim files under `${D}`. The first match wins. Installing a shared library does not normally install its headers. Build `curl` before querying its package data.

```bash
kas shell kas.yml -c "bitbake curl"
kas shell kas.yml -c "oe-pkgdata-util list-pkgs -p curl"
kas shell kas.yml -c "oe-pkgdata-util find-path /usr/include/curl/curl.h"
```

<!-- OUTPUT: kas shell kas.yml -c "oe-pkgdata-util list-pkgs -p curl" -->

The list contains the library package and its `-dev` and `-dbg` packages.
The `-dev` package contains `curl/curl.h`.

Find which package installs a file:

```bash
kas shell kas.yml -c "oe-pkgdata-util find-path /usr/bin/udp-listener"
```

<!-- OUTPUT: kas shell kas.yml -c "oe-pkgdata-util find-path /usr/bin/udp-listener" -->

The `oe-pkgdata-util` commands read package data. Build the recipe first.

To put debug symbols or headers into a development image, use image features:

```bitbake
EXTRA_IMAGE_FEATURES += "dbg-pkgs dev-pkgs"
```

## Check

```bash
kas shell kas.yml -c "oe-pkgdata-util find-path /usr/bin/udp-listener"
```

The owner is udp-listener.

## Pitfalls

Build the recipe before querying package data. [Common errors](../05-release/21-errors.md).

---

[Previous](07-systemd.md) · [Module](index.md) · [Course map](../index.md) · [Next](09-users.md)
