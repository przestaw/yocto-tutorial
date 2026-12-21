# M1. Boot core-image-minimal in QEMU

## Acceptance criteria

Log in on the serial console. Confirm x86_64 and read the distribution name.

## Verification

```bash
kas build --target core-image-minimal kas.yml
kas shell kas.yml -c "runqemu qemux86-64 core-image-minimal nographic slirp"
```

In QEMU:

```bash
uname -m
cat /etc/os-release
poweroff
```

## Code

Solution: [m1-first-image-en](https://github.com/przestaw/yocto-tutorial/tree/m1-first-image-en).

## Check yourself

??? question "What selects the board?"

    MACHINE, set by the machine field in kas.

??? question "Where do downloaded archives go?"

    DL_DIR. SSTATE_DIR holds task outputs.

??? question "Why boot a reference image first?"

    It isolates host and QEMU problems from application faults.

---

[Previous](03-first-image.md) · [Module](index.md) · [Course map](../index.md) · [Next](../02-service/index.md)
