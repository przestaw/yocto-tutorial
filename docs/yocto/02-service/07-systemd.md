# M2.04. systemd

We'll build an image in which systemd starts the receiver at boot and restarts it after a crash. We'll also check that the running process is actually listening.

In `kas.yml` we select systemd as the init system:

```yaml
local_conf_header:
  systemd: |
    INIT_MANAGER = "systemd"
```

The `udp-listener.service` unit tells systemd how to start the program and what to do if it fails:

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

After a failure, systemd waits two seconds before restarting the receiver. To start it at boot as well, the recipe associates the unit with the package and enables automatic startup:

```bitbake
SYSTEMD_SERVICE:${PN} = "udp-listener.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"
```

The `systemd` class enables the unit during image assembly, but we still need to include the package in the image.

Open `meta-przestaw/recipes-core/images/przestaw-image.bb` and look for the receiver in `IMAGE_INSTALL`:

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

With `Type=simple`, systemd doesn't wait for the receiver to signal readiness via `sd_notify`. But in `main.cpp` the receiver logs its startup message only after it binds the socket to the port (`bind`) and joins the multicast group (`IP_ADD_MEMBERSHIP`).

That's why you need both the service status and the journal for this boot. In QEMU, run:

```text
# systemctl status udp-listener
# journalctl -u udp-listener -b
```

<!-- OUTPUT: systemctl status udp-listener; journalctl -u udp-listener -b (guest) -->

`active (running)` tells you the process is running. The journal entry `udp-listener: listening on 239.255.0.1:5000` confirms it started listening.

Still in QEMU, check whether the service is set to start on every boot:

```text
# systemctl is-enabled udp-listener
```

`enabled` confirms automatic startup. If the service failed to bind the socket, [check its journal](../05-release/21-errors.md).

systemd can manage the receiver even if the program doesn't link against its library. Next we'll see how using libsystemd affects build dependencies.

---

[Previous](06-licenses.md) · [Module](index.md) · [Course map](../index.md) · [Next](08-packages.md)
