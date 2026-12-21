# 22. Development and production configuration

**Goal:** Remove lab login settings from the release.

**Time:** [login check](../index.md#timing) · time the build separately

**Requires:** [21. Common errors](21-errors.md)

## Steps

The lab allows a passwordless root login. For the release, remove the development features after expansion and lock the root password. Use a separate file, `kas/prod.yml`. This exercise does not provision remote administration.

```yaml
header:
  version: 14

local_conf_header:
  production: |
    IMAGE_FEATURES:remove = "allow-empty-password empty-root-password allow-root-login serial-autologin-root ssh-server-dropbear"
    EXTRA_USERS_PARAMS:append:pn-trading-standalone-image = " usermod -L root; "
```

```bash
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c "bitbake-getvar -r trading-standalone-image --value IMAGE_FEATURES"
kas build kas.yml:kas/trading-standalone.yml:kas/prod.yml
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

Check the effective features before building. At the serial console try `root` with an empty password. Reject the image if a shell opens. Exit QEMU with Ctrl-A, X.

## Check

```bash
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c "bitbake-getvar -r trading-standalone-image --value IMAGE_FEATURES"
```

None of the five removed features should remain.

## Pitfalls

Check the final image, not just the YAML. [Common errors](../05-release/21-errors.md).

---

[Previous](21-errors.md) · [Module](index.md) · [Course map](../index.md) · [Next](23-comparison.md)
