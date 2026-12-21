# 1. Host requirements

**Goal:** Prepare Ubuntu and validate the kas configuration.

**Time:** [host setup](../index.md#timing) · no build

**Requires:** [0. Where the quotes come from](00-quotes.md)

## Steps

Yocto builds the cross toolchain, host tools and the target system from source.
The host needs disk space, memory and a fixed set of packages.

This course assumes Ubuntu 24.04 LTS or 26.04 LTS on the build host. Both ship libcurl 7.85 or newer, as required by the HTTPS collector. Check the [memory and disk requirements](https://docs.yoctoproject.org/6.0/ref-manual/system-requirements.html), then install the build tools and the packages for the host exercises:

```bash
sudo apt-get update
sudo apt-get install -y \
  python3-venv cmake curl openssl libcurl4-openssl-dev build-essential chrpath cpio debianutils diffstat file gawk gcc git \
  iproute2 iputils-ping libacl1 libcrypt-dev locales python3 python3-git \
  python3-jinja2 python3-pexpect python3-pip python3-subunit socat \
  texinfo unzip wget xz-utils zstd
locale --all-locales | grep en_US.utf8
```

<!-- OUTPUT: locale --all-locales | grep en_US.utf8 -->

The last command prints `en_US.utf8`. If it prints nothing, enable that locale first.

Install kas in a Python virtual environment:

```bash
python3 -m venv ~/.venvs/kas
. ~/.venvs/kas/bin/activate
pip install kas
kas --version
```

<!-- OUTPUT: kas --version -->

The project uses kas configuration format 14. Check the merged configuration before fetching sources.

### Poky in 6.0

Poky is the reference distribution of the Yocto Project.
Since 6.0 it is not a single `poky` Git repository.
A build uses three repositories: `bitbake`, `openembedded-core` and `meta-yocto`.
The Quick Build guide sets them up with `bitbake-setup`. This course uses kas.

The `repos:` section of `kas.yml` lists the three repositories:

An empty `layers` mapping would add the repository root as a layer. Set `.: disabled` for BitBake and, until M2, for the course repository.

```yaml
repos:
  yocto-tutorial:
    layers:
      .: disabled

  bitbake:
    url: https://git.openembedded.org/bitbake
    branch: "2.18"
    path: layers/bitbake
    layers:
      .: disabled

  openembedded-core:
    url: https://git.openembedded.org/openembedded-core
    branch: wrynose
    path: layers/openembedded-core
    layers:
      meta:

  meta-yocto:
    url: https://git.yoctoproject.org/meta-yocto
    branch: wrynose
    path: layers/meta-yocto
    layers:
      meta-poky:
      meta-yocto-bsp:
```

kas clones these repositories into `layers/` and generates `build/conf/local.conf` and `build/conf/bblayers.conf`.

CMake knows how to build one executable. BitBake schedules work across recipes, including the cross compiler and the libraries that CMake will discover. `MACHINE` selects the board and kernel settings. `DISTRO` sets policy such as the init system. The image chooses what ships. The branches above move: save the resolved revisions with `kas dump --resolve-refs kas.yml` before comparing two builds.

## Check

```bash
kas dump kas.yml
```

Find qemux86-64 and all three upstream repositories.

## Pitfalls

Activate the virtual environment in each terminal. [Common errors](../05-release/21-errors.md).

---

[Previous](00-quotes.md) · [Module](index.md) · [Course map](../index.md) · [Next](02-caches.md)
