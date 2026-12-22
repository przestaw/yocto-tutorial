# M4.03. Kernel configuration fragment `.cfg`

The receiver could join a multicast group in M3 because the kernel already supported multicast. We'll record that requirement in our layer rather than rely on defaults or copy the entire kernel configuration.

First run `kas shell kas.yml -c "bitbake-getvar -r virtual/kernel --value PN"` to see which kernel recipe BitBake selected. If the result isn't `linux-yocto`, the append below won't apply to your kernel.

Open `meta-przestaw/recipes-kernel/linux/linux-yocto_%.bbappend`. As in [M4.02](14-append.md), `:przestaw` limits the change to our configuration:

```bitbake
FILESEXTRAPATHS:prepend:przestaw := "${THISDIR}/files:"

SRC_URI:append:przestaw = " file://multicast.cfg"
```

`meta-przestaw/recipes-kernel/linux/files/multicast.cfg`:

```text
CONFIG_IP_MULTICAST=y
CONFIG_IP_MROUTE=y
```

Only `CONFIG_IP_MULTICAST` is needed to join a multicast group. The fragment also includes `CONFIG_IP_MROUTE` for multicast routing between interfaces. Receiving quotes doesn't require routing them.

Check that the options reached the final configuration:

```bash
kas shell kas.yml -c "bitbake -c kernel_configcheck -f virtual/kernel"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake -c kernel_configcheck -f virtual/kernel" -->

Read both values from the final `.config` and compare them with any warnings:

```bash
kas shell kas.yml -c 'grep -E "CONFIG_IP_(MULTICAST|MROUTE)=" "$(bitbake-getvar -r linux-yocto --value B)/.config"'
```

<!-- OUTPUT: grep -E "CONFIG_IP_(MULTICAST|MROUTE)=" .../.config -->

Both lines should end with `=y`. In [lesson M4.04](../04-system/16-arm64.md), check the kernel provider again using `kas-qemuarm64.yml`.

**Buildroot (not a Yocto step)**

`BR2_LINUX_KERNEL_CONFIG_FRAGMENT_FILES` takes the same `multicast.cfg` file. See [lesson M5.04](../05-release/20-buildroot.md).

---

[Previous](14-append.md) · [Module](index.md) · [Course map](../index.md) · [Next](16-arm64.md)
