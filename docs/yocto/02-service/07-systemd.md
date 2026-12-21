# 7. systemd

**Goal:** Enable the receiver at boot.

**Time:** [boot and journal](../index.md#timing) · time the build separately

**Requires:** [6. Licenses](06-licenses.md)

## Steps

The receiver has to start at boot and restart after a crash.

Look at the explicit choice in `kas.yml`:

```yaml
local_conf_header:
  systemd: |
    INIT_MANAGER = "systemd"
```

The unit `udp-listener.service` in the repository:

```ini
[Unit]
Description=UDP multicast packet logger
After=network-online.target
Wants=network-online.target

[Service]
Type=simple
User=udp-listener
Group=udp-listener
ExecStart=/usr/bin/udp-listener --group 239.255.0.1 --port 5000
Restart=on-failure
RestartSec=2

[Install]
WantedBy=multi-user.target
```

The recipe connects the unit to the package:

```bitbake
SYSTEMD_SERVICE:${PN} = "udp-listener.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"
```

The `systemd` class enables the unit when the image is assembled.

`Type=simple` does not wait for `sd_notify`. In `main.cpp`, the listener prints its startup message only after `bind` and `IP_ADD_MEMBERSHIP` succeed. Check the journal as well as the service state. To see why the service is present in this particular image, open `meta-przestaw/recipes-core/images/przestaw-image.bb`:

```bitbake
SUMMARY = "Minimal systemd image with the udp-listener C++ service"
LICENSE = "MIT"

inherit core-image extrausers

IMAGE_FEATURES += "ssh-server-dropbear"

IMAGE_INSTALL += " \
    udp-listener \
    iproute2 \
"

# Non-root interactive user (password locked by default; set a hashed password
# with `usermod -p '<hash>' operator;` for real deployments).
EXTRA_USERS_PARAMS = " \
    useradd -m -g users -s /bin/sh operator; \
"

# Optional: uncomment to mount the root filesystem read-only at boot.
# IMAGE_FEATURES += "read-only-rootfs"
```

Build and boot `przestaw-image`:

```bash
kas build kas.yml
kas shell kas.yml -c "runqemu qemux86-64 przestaw-image nographic slirp"
```

<!-- OUTPUT: kas build kas.yml (last lines) -->

Check the service in the guest:

```text
# systemctl status udp-listener
# journalctl -u udp-listener -b
```

<!-- OUTPUT: systemctl status udp-listener; journalctl -u udp-listener -b (guest) -->

The status shows `active (running)`.
The journal contains the line `udp-listener: listening on 239.255.0.1:5000`.

## Check

In QEMU:

```bash
systemctl is-enabled udp-listener
```

The unit is enabled.

## Pitfalls

An enabled unit can still fail to bind. [Common errors](../05-release/21-errors.md).

---

[Previous](06-licenses.md) · [Module](index.md) · [Course map](../index.md) · [Next](08-packages.md)
