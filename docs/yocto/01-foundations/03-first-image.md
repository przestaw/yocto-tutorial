# 3. First image: `core-image-minimal` and `runqemu`

**Goal:** Boot the reference image on x86-64.

**Time:** [first boot](../index.md#timing) · time the build separately

**Requires:** [2. Download cache and shared state cache](02-caches.md)

## Steps

Before you add your own code, confirm that the host, the repositories and the caches work.

`core-image-minimal` is a reference image from OpenEmbedded-Core (OE-Core).
It contains a shell and the base system.

Build it with the same kas file and a different target:

```bash
kas build --target core-image-minimal kas.yml
```

<!-- OUTPUT: kas build --target core-image-minimal kas.yml (last lines) -->

The build ends without `ERROR:` lines.
The image files are in `build/tmp/deploy/images/qemux86-64/`.

```bash
ls build/tmp/deploy/images/qemux86-64/ | grep core-image-minimal
```

<!-- OUTPUT: ls build/tmp/deploy/images/qemux86-64/ | grep core-image-minimal -->

Boot the image in QEMU without a graphics window:

```bash
kas shell kas.yml -c "runqemu qemux86-64 core-image-minimal nographic slirp"
```

- `nographic` sends the console to the current terminal.
- `slirp` enables user networking. It needs no root rights on the host.

The guest prints a `login:` prompt. Log in as `root`.
`kas.yml` enables an empty root password for QEMU in its `dev-login` block.

```text
# uname -a
# cat /etc/os-release
```

<!-- OUTPUT: uname -a; cat /etc/os-release (guest) -->

## Check

In QEMU:

```bash
uname -m
```

The guest architecture is x86_64.

Press `Ctrl-A`, then `X`, to stop QEMU.

## Pitfalls

Run the check in QEMU, not on the build host. [Common errors](../05-release/21-errors.md).

---

[Previous](02-caches.md) · [Module](index.md) · [Course map](../index.md) · [Next](milestone.md)
