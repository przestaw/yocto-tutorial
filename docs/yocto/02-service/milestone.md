# M2. Start udp-listener at boot

## Acceptance criteria

After a fresh boot, the enabled unit must be active without a manual start. Check the listening address and nonzero process UID.

## Verification

```bash
kas build kas.yml
kas shell kas.yml -c "runqemu qemux86-64 przestaw-image nographic slirp"
```

In QEMU:

```bash
systemctl is-enabled udp-listener
systemctl is-active udp-listener
journalctl -b -u udp-listener
pid=$(systemctl show -p MainPID --value udp-listener) && test "$pid" -gt 0 && grep '^Uid:' "/proc/$pid/status" && id -u udp-listener
poweroff
```

## Code

Solution: [m2-service-en](https://github.com/przestaw/yocto-tutorial/tree/m2-service-en).

## Check yourself

??? question "What installs the receiver in the image?"

    IMAGE_INSTALL in przestaw-image.bb.

??? question "Who creates the service account?"

    The recipe uses useradd. The unit only selects the account.

??? question "Why read the journal?"

    Type=simple can report a start before the socket joins the group.

---

[Previous](09-users.md) · [Module](index.md) · [Course map](../index.md) · [Next](../03-product/index.md)
