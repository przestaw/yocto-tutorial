# M1.04. First image: `core-image-minimal` and `runqemu`

We'll boot a base system with a shell in QEMU. That lets us check the host, repositories and caches before adding our own code.

Use `--target` to select `core-image-minimal`, a reference image from OpenEmbedded-Core (OE-Core). It's already the default in `kas.yml` at `m1-first-image`, but on `master` the default is `trading-screen-image`:

```bash
kas build --target core-image-minimal kas.yml
```

<!-- OUTPUT: kas build --target core-image-minimal kas.yml (last lines) -->

Check that the build exits with status 0, then look for the image files in `build/tmp/deploy/images/qemux86-64/`:

```bash
ls build/tmp/deploy/images/qemux86-64/ | grep core-image-minimal
```

<!-- OUTPUT: ls build/tmp/deploy/images/qemux86-64/ | grep core-image-minimal -->

You should see filenames containing `core-image-minimal`. Boot that image in QEMU without a graphics window:

```bash
kas shell kas.yml -c "runqemu qemux86-64 core-image-minimal nographic slirp"
```

- `nographic` sends the console to the current terminal.
- `slirp` enables user networking. It needs no root rights on the host.

At the `login:` prompt, log in as `root`. The `dev-login` block in `kas.yml` lets you leave the password blank in QEMU. Check the running system's architecture and distribution:

```text
# uname -a
# cat /etc/os-release
```

<!-- OUTPUT: uname -a; cat /etc/os-release (guest) -->

Look for `x86_64` in `uname -a` and the distribution name in `/etc/os-release`. If you see Poky on x86-64, your first system is running.

Press `Ctrl-A`, then `X`, to stop QEMU. In the lab you'll boot the image again and shut it down from the guest shell.

---

[Previous](02-caches.md) · [Module](index.md) · [Course map](../index.md) · [Next](milestone.md)
