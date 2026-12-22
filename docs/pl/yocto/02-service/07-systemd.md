# M2.04. systemd

Zbudujemy obraz, w którym systemd uruchamia odbiornik przy rozruchu i ponownie po awarii. Sprawdzimy też, czy po uruchomieniu program rzeczywiście zaczął nasłuchiwać.

W `kas.yml` wybieramy systemd jako system inicjalizacji:

```yaml
local_conf_header:
  systemd: |
    INIT_MANAGER = "systemd"
```

W unicie `udp-listener.service` określamy, jak uruchomić program i co zrobić po awarii:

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

Po awarii systemd odczeka dwie sekundy, zanim ponownie uruchomi program. Żeby usługa startowała też przy rozruchu, w recepturze odbiornika przypisujemy unit do pakietu i włączamy automatyczne uruchamianie:

```bitbake
SYSTEMD_SERVICE:${PN} = "udp-listener.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"
```

Klasa `systemd` włącza unit podczas składania obrazu. Sam pakiet musimy jeszcze dodać do obrazu.

Zajrzyj do `meta-przestaw/recipes-core/images/przestaw-image.bb`. Odbiornik znajdziesz na liście pakietów w zmiennej `IMAGE_INSTALL`:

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

Przy `Type=simple` systemd nie czeka, aż program zgłosi gotowość przez `sd_notify`. Z kodu w `main.cpp` wiemy jednak, że odbiornik wypisuje komunikat o nasłuchiwaniu dopiero wtedy, gdy uda się powiązać gniazdo z portem (`bind`) i dołączyć do grupy multicast (`IP_ADD_MEMBERSHIP`).

Dlatego w QEMU sprawdź zarówno stan usługi, jak i dziennik z bieżącego rozruchu:

```text
# systemctl status udp-listener
# journalctl -u udp-listener -b
```

<!-- OUTPUT: systemctl status udp-listener; journalctl -u udp-listener -b (guest) -->

Stan `active (running)` oznacza, że proces działa. Nasłuchiwanie potwierdza dopiero wpis w dzienniku: `udp-listener: listening on 239.255.0.1:5000`.

Sprawdź jeszcze w QEMU, czy usługa ma się uruchamiać przy każdym rozruchu:

```text
# systemctl is-enabled udp-listener
```

Wynik `enabled` potwierdza, że automatyczne uruchamianie jest włączone. Jeśli usługa nie otworzyła gniazda, [sprawdź dziennik](../05-release/21-errors.md).

Odbiornik może działać pod kontrolą systemd nawet wtedy, gdy nie korzysta z jego biblioteki. Sprawdzimy, jak użycie libsystemd wpływa na zależności receptury.

---

[Poprzednia](06-licenses.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](08-packages.md)
