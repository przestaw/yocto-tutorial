# 7. systemd

**Cel:** Włączysz odbiornik przy starcie systemu.

**Czas:** [rozruch i dziennik](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [6. Licencje](06-licenses.md)

## Kroki

Odbiornik ma startować przy rozruchu i wracać po awarii.

W `kas.yml` wybieramy system inicjalizacji wprost:

```yaml
local_conf_header:
  systemd: |
    INIT_MANAGER = "systemd"
```

Unit `udp-listener.service` w repozytorium:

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

Receptura łączy unit z pakietem:

```bitbake
SYSTEMD_SERVICE:${PN} = "udp-listener.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"
```

Klasa `systemd` włącza unit podczas składania obrazu.

Przy `Type=simple` systemd nie czeka na `sd_notify`. W `main.cpp` odbiornik wypisuje komunikat startowy dopiero po udanych `bind` i `IP_ADD_MEMBERSHIP`. Oprócz stanu usługi sprawdź więc dziennik. Dlaczego usługa trafiła do tego obrazu? Zajrzyj do `meta-przestaw/recipes-core/images/przestaw-image.bb`:

```bitbake
SUMMARY = "Minimal systemd image with the udp-listener C++ service"
LICENSE = "MIT"

inherit core-image extrausers

IMAGE_FEATURES += "ssh-server-dropbear"

IMAGE_INSTALL += " \
    udp-listener \
    iproute2 \
"

# Konto operatora ma domyślnie zablokowane hasło. Aby ustawić jego skrót,
# użyj `usermod -p '<hash>' operator;`.
EXTRA_USERS_PARAMS = " \
    useradd -m -g users -s /bin/sh operator; \
"

# Odkomentuj, aby zamontować główny system plików tylko do odczytu.
# IMAGE_FEATURES += "read-only-rootfs"
```

Zbuduj i uruchom `przestaw-image`:

```bash
kas build kas.yml
kas shell kas.yml -c "runqemu qemux86-64 przestaw-image nographic slirp"
```

<!-- OUTPUT: kas build kas.yml (last lines) -->

Sprawdź usługę w gościu:

```text
# systemctl status udp-listener
# journalctl -u udp-listener -b
```

<!-- OUTPUT: systemctl status udp-listener; journalctl -u udp-listener -b (guest) -->

Status pokazuje `active (running)`.
Dziennik zawiera linię `udp-listener: listening on 239.255.0.1:5000`.

## Sprawdzenie

W QEMU:

```bash
systemctl is-enabled udp-listener
```

Unit jest włączony.

## Pułapki

Włączona usługa może nie otworzyć gniazda. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](06-licenses.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](08-packages.md)
