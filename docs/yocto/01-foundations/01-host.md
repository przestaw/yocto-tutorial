# M1.02. Host requirements

The host is the computer we'll use to build our images. Yocto builds the target system from source, along with the host tools and the cross toolchain needed to compile for the target. Start by checking the [memory and disk requirements](https://docs.yoctoproject.org/6.0/ref-manual/system-requirements.html).

We'll use Ubuntu 24.04 LTS or 26.04 LTS. Both ship libcurl 7.85 or newer, as required by the HTTPS collector. Install the build tools and the packages for the host exercises:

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

The last command should print `en_US.utf8`. If it prints nothing, run `sudo locale-gen en_US.UTF-8` as in `.github/workflows/ci.yml` on `master`, then repeat the check.

## Ubuntu and user namespaces

BitBake uses user namespaces to cut tasks off from the network. Since 24.04, Ubuntu restricts them through AppArmor by default, so on such a host the first build stops with:

```text
ERROR: User namespaces are not usable by BitBake, possibly due to AppArmor.
See https://discourse.ubuntu.com/t/ubuntu-24-04-lts-noble-numbat-release-notes/39890#unprivileged-user-namespace-restrictions for more information.
```

VS Code installed from the `.deb` package has its own AppArmor profile, so the error doesn't appear in its terminal even though the same build fails in a regular one.

Check the setting before you start:

```bash
sysctl kernel.apparmor_restrict_unprivileged_userns
```

A value of `1` means the restriction is on. It's best to let only BitBake use user namespaces instead of enabling them system-wide. An AppArmor profile does that. Create it from the checkout root:

```bash
sudo tee /etc/apparmor.d/yocto-bitbake >/dev/null <<EOF
abi <abi/4.0>,
include <tunables/global>

# Only BitBake, devtool and recipetool from this checkout may create user namespaces.
profile yocto-bitbake $PWD/layers/{bitbake/bin/bitbake{,-*},openembedded-core/scripts/{devtool,recipetool}} flags=(unconfined) {
  userns,
  include if exists <local/yocto-bitbake>
}
EOF
sudo apparmor_parser -r /etc/apparmor.d/yocto-bitbake
```

The profile works at once and after a reboot. It covers only this checkout's paths, so create it again if you move the repository. The path must not contain spaces. The [Ubuntu 24.04 release notes](https://discourse.ubuntu.com/t/ubuntu-24-04-lts-noble-numbat-release-notes/39890#unprivileged-user-namespace-restrictions) say more about such profiles.

!!! danger "The quick alternative weakens the whole system"

    This command turns the restriction off for every program, not only BitBake. It lasts until the next reboot. The course CI runs the same command.

    ```bash
    sudo sysctl -w kernel.apparmor_restrict_unprivileged_userns=0
    ```

We'll use kas to fetch the repositories and configure BitBake. Install it in a Python virtual environment:

```bash
python3 -m venv ~/.venvs/kas
. ~/.venvs/kas/bin/activate
pip install kas
kas --version
```

<!-- OUTPUT: kas --version -->

Once you see the kas version number, you're ready to use it in this terminal. In each new terminal, activate the environment with `. ~/.venvs/kas/bin/activate`.

## Poky in 6.0

We'll build Poky, the Yocto Project's reference distribution. As of 6.0, that takes three repositories instead of a single `poky` checkout: `bitbake`, `openembedded-core` and `meta-yocto`. The Quick Build guide sets them up with `bitbake-setup`. We'll describe them in `kas.yml` using kas configuration format 14.

Look at `repos:` to see which directories kas adds as layers. A layer is a collection of recipes and configuration files. An empty `layers` mapping would add the repository root as a layer. We disable that default with `.: disabled` for BitBake and, until M2, for the course repository:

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

CMake knows how to build our executable, but it needs a compiler and libraries. Separate recipes describe how to build those. BitBake schedules tasks across recipes so the cross compiler and libraries are ready when CMake runs.

`MACHINE` selects the board and kernel settings. `DISTRO` sets policy such as which init system to use. The image recipe selects the packages to install.

Before fetching the sources, inspect the merged configuration:

```bash
kas dump kas.yml
```

Look for `qemux86-64` and all three upstream repositories. A branch can point to a different commit over time. To compare builds, save the exact revisions with `kas dump --resolve-refs kas.yml` before each one.

Before the first build, we'll set up shared directories so BitBake doesn't download the same sources every time.

---

[Previous](00-quotes.md) · [Module](index.md) · [Course map](../index.md) · [Next](02-caches.md)
