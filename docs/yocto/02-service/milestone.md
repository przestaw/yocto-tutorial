# M2. Start udp-listener at boot

Check that the receiver starts listening at boot without a manual start or root privileges. Build the image and boot it in QEMU:

```bash
kas build kas.yml
kas shell kas.yml -c "runqemu qemux86-64 przestaw-image nographic slirp"
```

In QEMU, check the service state, listening address and process privileges. The last command shuts down the guest:

```text
# systemctl is-enabled udp-listener
# systemctl is-active udp-listener
# journalctl -b -u udp-listener
# pid=$(systemctl show -p MainPID --value udp-listener) && test "$pid" -gt 0 && grep '^Uid:' "/proc/$pid/status" && id -u udp-listener
# poweroff
```

Expect `enabled` and `active` from the first two commands, respectively. Look for `239.255.0.1:5000` in the journal. The second number on the `Uid:` line should be nonzero and match the receiver account's UID.

Solution: [m2-service](https://github.com/przestaw/yocto-tutorial/tree/m2-service).

## Check yourself

??? question "What installs the receiver in the image?"

    The image recipe `przestaw-image.bb` lists the receiver package in `IMAGE_INSTALL`. Building the package alone doesn't put it in the image.

??? question "Who creates the service account?"

    The receiver recipe uses the `useradd` class to create the account at package installation. The unit only selects the account to run under.

??? question "Why read the journal?"

    With `Type=simple`, systemd can report a running service before the receiver joins the multicast group. The journal message confirms it started listening.

The receiver now starts under its own account at boot. In M3 we'll use a named pipe to connect either of two feeds to the same screen.

---

[Previous](09-users.md) · [Module](index.md) · [Course map](../index.md) · [Next](../03-product/index.md)
