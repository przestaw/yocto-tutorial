# M1. Boot core-image-minimal in QEMU

Verify that QEMU boots Poky on x86-64. On the host, build the image and start QEMU with the serial console in your terminal:

```bash
kas build --target core-image-minimal kas.yml
kas shell kas.yml -c "runqemu qemux86-64 core-image-minimal nographic slirp"
```

At the `login:` prompt, log in as `root`. Check the architecture and distribution, then shut down the guest:

```text
# uname -m
# cat /etc/os-release
# poweroff
```

The first command should print `x86_64`. Look for Poky in the second command's output. After shutdown you should be back at the host shell.

Solution: [m1-first-image](https://github.com/przestaw/yocto-tutorial/tree/m1-first-image).

## Check yourself

??? question "What selects the board?"

    Put the board name in the `machine` field. kas uses it to set `MACHINE`, which also determines the kernel configuration.

??? question "Where do downloaded archives go?"

    BitBake keeps archives in `DL_DIR` so it can reuse them without downloading them again. `SSTATE_DIR` holds task outputs instead.

??? question "Why boot a reference image first?"

    The reference image doesn't include our application. If it fails to build or boot, we can rule out our code and check the host and QEMU setup.

With the base system running, we can add the UDP receiver and arrange for it to start at boot.

---

[Previous](03-first-image.md) · [Module](index.md) · [Course map](../index.md) · [Next](../02-service/index.md)
