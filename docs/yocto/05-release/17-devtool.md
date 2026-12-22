# M5.01. `devtool`: edit, build and test in QEMU

We'll change the receiver's startup message so we can tell from the journal which binary ran when we booted the image in QEMU.

Start with a clean M5 checkout but keep your lab certificate. The production settings apply only when you include `kas/prod.yml` in the configuration.

```bash
git status --short
git switch -c lab-m5 m5-release
```

![devtool and SDK workflow](../img/yocto-devtool-sdk.svg)

Choose the writable offline image. Stay in one kas shell for the rest of the exercise so kas doesn't regenerate `bblayers.conf` between workspace commands:

```bash
kas shell kas.yml:kas/trading-screen.yml
```

In that shell, prepare a working copy of the receiver sources and find the file containing `main()`:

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

## Verify the change in QEMU

Look for the edited greeting in this boot’s journal before shutting down.

```text
# journalctl -b -u udp-listener | grep 'lab build'
# poweroff
```

<!-- OUTPUT: journalctl -b -u udp-listener | grep 'lab build' -->

If the new message appears, the modified receiver ran. Back in the same kas shell, review the diff. To keep the change in your layer, commit it and run `finish`. If this was just an experiment, use `devtool reset udp-listener` instead of those two steps.

```bash
git -C workspace/sources/udp-listener diff
git -C workspace/sources/udp-listener commit -am "udp-listener: identify the lab build"
devtool finish udp-listener ../meta-przestaw
devtool status
git -C ../meta-przestaw status --short
exit
```

Check that `devtool status` no longer lists the receiver and see what changes Git reports in the layer. Next we'll build an application outside BitBake.

---

[Previous](../04-system/milestone.md) · [Module](index.md) · [Course map](../index.md) · [Next](18-sdk.md)
