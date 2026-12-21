# 17. `devtool`: edit, build and deploy

**Goal:** Identify a workspace build in the guest journal.

**Time:** [workspace changes](../index.md#timing) · time the build separately

**Requires:** [M4](../04-system/milestone.md)

## Steps

Use a clean checkout of M5. Keep your lab certificate. The production settings apply only when you add `kas/prod.yml`.

```bash
git status --short
git switch -c lab-m5 m5-release-en
```

![devtool and SDK workflow](../img/yocto-devtool-sdk.svg)

Change just the startup message. Can you tell which binary booted? Stay in a single kas shell so kas does not regenerate `bblayers.conf` between workspace commands. Start from the writable offline image.

```bash
kas shell kas.yml:kas/trading-screen.yml
```

```bash
devtool modify udp-listener
devtool status
find workspace/sources/udp-listener -name main.cpp
```

Use the path from `devtool status` if the workspace differs. Find `main.cpp` there before editing.

In the workspace copy of `main.cpp` replace `udp-listener: listening on ` with `udp-listener: lab build listening on `. Keep the address and port. Build the changed package, then include it in a bootable image.

```bash
devtool build udp-listener
bitbake trading-screen-image
runqemu qemux86-64 trading-screen-image nographic slirp
```

## Check

Look for the edited greeting in this boot’s journal before shutting down.

```text
# journalctl -b -u udp-listener | grep 'lab build'
# poweroff
```

<!-- OUTPUT: journalctl -b -u udp-listener | grep 'lab build' -->

Back in the same shell, inspect what changed before writing it back. For a disposable change use `devtool reset udp-listener` instead of the commit and finish steps.

```bash
git -C workspace/sources/udp-listener diff
git -C workspace/sources/udp-listener commit -am "udp-listener: identify the lab build"
devtool finish udp-listener ../meta-przestaw
devtool status
git -C ../meta-przestaw status --short
exit
```

## Pitfalls

A new kas invocation may regenerate bblayers.conf. [Common errors](../05-release/21-errors.md).

---

[Previous](../04-system/milestone.md) · [Module](index.md) · [Course map](../index.md) · [Next](18-sdk.md)
