# M4.03. Kernel configuration fragment `.cfg`

The receiver needs multicast support. Use the same `:przestaw` override as in [M4.02](14-append.md) to add a kernel fragment instead of copying the entire configuration.

`meta-przestaw/recipes-kernel/linux/linux-yocto_%.bbappend`:

```bitbake
FILESEXTRAPATHS:prepend:przestaw := "${THISDIR}/files:"

SRC_URI:append:przestaw = " file://multicast.cfg"
```

`meta-przestaw/recipes-kernel/linux/files/multicast.cfg`:

```text
CONFIG_IP_MULTICAST=y
CONFIG_IP_MROUTE=y
```

First run `kas shell kas.yml -c "bitbake-getvar -r virtual/kernel --value PN"`. If the provider is not `linux-yocto`, this append does not target your kernel. Repeat with `kas-qemuarm64.yml` in [lesson M4.04](../04-system/16-arm64.md).

Check that the options reached the final configuration:

```bash
kas shell kas.yml -c "bitbake -c kernel_configcheck -f virtual/kernel"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake -c kernel_configcheck -f virtual/kernel" -->

Check the warnings against the final configuration. `CONFIG_IP_MULTICAST` lets applications join multicast groups. `CONFIG_IP_MROUTE` is for forwarding between interfaces and is not required by the listener.

Read the options from the final `.config`:

```bash
kas shell kas.yml -c 'grep -E "CONFIG_IP_(MULTICAST|MROUTE)=" "$(bitbake-getvar -r linux-yocto --value B)/.config"'
```

<!-- OUTPUT: grep -E "CONFIG_IP_(MULTICAST|MROUTE)=" .../.config -->

Both lines end with `=y`.

**Buildroot (not a Yocto step)**

`BR2_LINUX_KERNEL_CONFIG_FRAGMENT_FILES` takes the same `multicast.cfg` file. See [lesson M5.04](../05-release/20-buildroot.md).

---

[Previous](14-append.md) · [Module](index.md) · [Course map](../index.md) · [Next](16-arm64.md)
