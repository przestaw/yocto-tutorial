# 15. Kernel configuration fragment `.cfg`

**Goal:** Verify the merged kernel options.

**Time:** [kernel configuration](../index.md#timing) · time the build separately

**Requires:** [14. Changing a recipe from another layer: `.bbappend`](14-append.md)

## Steps

In M4, `kas.yml` sets `OVERRIDES:append = ":przestaw"`. Without this override the append leaves other builds unchanged.

The receiver needs multicast support in the kernel.
You add kernel options without copying the whole kernel configuration.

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

First run `kas shell kas.yml -c "bitbake-getvar -r virtual/kernel --value PN"`. If the provider is not `linux-yocto`, this append does not target your kernel. Repeat with `kas-qemuarm64.yml` in [lesson 16](../04-system/16-arm64.md).

Check that the options reached the final configuration:

```bash
kas shell kas.yml -c "bitbake -c kernel_configcheck -f virtual/kernel"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake -c kernel_configcheck -f virtual/kernel" -->

Check the warnings against the final configuration. `CONFIG_IP_MULTICAST` supports membership. `CONFIG_IP_MROUTE` is for forwarding between interfaces and is not required by the listener.

Read the options from the final `.config`:

```bash
kas shell kas.yml -c 'grep -E "CONFIG_IP_(MULTICAST|MROUTE)=" "$(bitbake-getvar -r linux-yocto --value B)/.config"'
```

<!-- OUTPUT: grep -E "CONFIG_IP_(MULTICAST|MROUTE)=" .../.config -->

Both lines end with `=y`.

**Buildroot comparison (not a Yocto step).**
`BR2_LINUX_KERNEL_CONFIG_FRAGMENT_FILES` takes the same `multicast.cfg` file. See [lesson 20](../05-release/20-buildroot.md).

## Check

```bash
kas shell kas.yml -c 'grep "^CONFIG_IP_MULTICAST=y" "$(bitbake-getvar -r linux-yocto --value B)/.config"'
```

Multicast support is built in.

## Pitfalls

A fragment alone does not prove the option survived. [Common errors](../05-release/21-errors.md).

---

[Previous](14-append.md) · [Module](index.md) · [Course map](../index.md) · [Next](16-arm64.md)
