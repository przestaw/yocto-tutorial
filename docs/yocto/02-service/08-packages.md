# M2.05. Dependencies, `PACKAGECONFIG`, `-dev` and `-dbg` packages

To compile against a library you need its headers. To run the resulting program you usually need just the shared library. Yocto distinguishes the two cases:

| Variable | Meaning | Example |
| --- | --- | --- |
| `DEPENDS` | Names the recipes that supply headers and libraries to the directory used for the build (the recipe sysroot). | `DEPENDS = "curl"` |
| `RDEPENDS:${PN}` | Names the packages that must be installed alongside the program's package. | `RDEPENDS:${PN} = "ca-certificates"` |

During `do_package`, the shared library scanner reads ELF `NEEDED` entries and adds dependencies on their providers. It cannot infer which scripts you start, which modules Python imports or which CA bundle you open. Declare those separately.

## `PACKAGECONFIG`

When only one feature needs a library, `PACKAGECONFIG` lets us tie the dependency to that feature. For `udp-listener`, the optional feature is reporting readiness to systemd:

```bitbake
PACKAGECONFIG ??= "${@bb.utils.filter('DISTRO_FEATURES', 'systemd', d)}"
PACKAGECONFIG[systemd] = "-DWITH_SYSTEMD=ON,-DWITH_SYSTEMD=OFF,systemd"
```

The fields of `PACKAGECONFIG[name]` are separated by commas:

1. the CMake option when the feature is on;
2. the CMake option when the feature is off;
3. the build dependency added when the feature is on (`DEPENDS`);
4. the run-time dependency added when the feature is on (`RDEPENDS`). It is empty here.

`??=` sets a weak default. If `DISTRO_FEATURES` includes `systemd`, CMake builds the receiver with `sd_notify` support by default. Turning that support off doesn't disable the service at boot.

Before disabling the feature, inspect the receiver's enabled features and build dependencies:

```bash
kas shell kas.yml -c "bitbake-getvar -r udp-listener PACKAGECONFIG && bitbake-getvar -r udp-listener --value DEPENDS"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar -r udp-listener PACKAGECONFIG && bitbake-getvar -r udp-listener --value DEPENDS" -->

Look for `systemd` in both lists. Add this block to `local_conf_header` in `kas.yml`, run the command again and compare:

```yaml
  no-sd-notify: |
    PACKAGECONFIG:remove:pn-udp-listener = "systemd"
```

The `systemd` feature should disappear from `PACKAGECONFIG` and its dependency from `DEPENDS`. For `PACKAGECONFIG`, `bitbake-getvar` also shows the file and line that set the value. Remove the block after the exercise.

Use the same approach to check which features `curl` builds with:

```bash
kas shell kas.yml -c "bitbake-getvar -r curl PACKAGECONFIG"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar -r curl PACKAGECONFIG" -->

In OE-Core’s Wrynose `curl_8.19.0.bb`, `COMMON_PACKAGECONFIG` includes `openssl`. Check your resolved value too: a distribution can override it.

## `-dev` and `-dbg` packages

One recipe produces several packages. For a library recipe these are typically:

| Package | Content |
| --- | --- |
| `${PN}` | programs and shared libraries for run time |
| `${PN}-dev` | headers, `.so` links, `pkg-config` and CMake files |
| `${PN}-dbg` | debug symbols split from the binaries |
| `${PN}-staticdev` | static libraries |
| `${PN}-doc` | documentation |

BitBake considers packages in `PACKAGES` order. Each file under `${D}` goes to the first package whose `FILES` pattern matches its path. Since headers usually go into a separate package, installing a shared library doesn't normally install its headers.

Build `curl` first so its package data is available. Then list the packages and find the one that contains the header:

```bash
kas shell kas.yml -c "bitbake curl"
kas shell kas.yml -c "oe-pkgdata-util list-pkgs -p curl"
kas shell kas.yml -c "oe-pkgdata-util find-path /usr/include/curl/curl.h"
```

<!-- OUTPUT: kas shell kas.yml -c "oe-pkgdata-util list-pkgs -p curl" -->

Look for `-dev` and `-dbg` alongside the library package. The last command should show that `curl/curl.h` belongs to the `-dev` package.

Now find which package installs the receiver executable:

```bash
kas shell kas.yml -c "oe-pkgdata-util find-path /usr/bin/udp-listener"
```

<!-- OUTPUT: kas shell kas.yml -c "oe-pkgdata-util find-path /usr/bin/udp-listener" -->

The file belongs to `udp-listener`. We built that recipe in M2.02, so `oe-pkgdata-util` already has the data it needs.

To put debug symbols or headers into a development image, use image features:

```bitbake
EXTRA_IMAGE_FEATURES += "dbg-pkgs dev-pkgs"
```

The package is only part of it: the service also needs an account to run under. That's the next lesson.

---

[Previous](07-systemd.md) · [Module](index.md) · [Course map](../index.md) · [Next](09-users.md)
