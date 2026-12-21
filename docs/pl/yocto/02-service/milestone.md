# M2. Uruchom udp-listener przy starcie systemu

## Co powinno działać

Po rozruchu włączona usługa ma działać bez ręcznego startu. Sprawdź adres nasłuchu i niezerowy UID procesu.

## Sprawdzenie

```bash
kas build kas.yml
kas shell kas.yml -c "runqemu qemux86-64 przestaw-image nographic slirp"
```

W QEMU:

```bash
systemctl is-enabled udp-listener
systemctl is-active udp-listener
journalctl -b -u udp-listener
pid=$(systemctl show -p MainPID --value udp-listener) && test "$pid" -gt 0 && grep '^Uid:' "/proc/$pid/status" && id -u udp-listener
poweroff
```

## Kod

Rozwiązanie: [m2-service-pl](https://github.com/przestaw/yocto-tutorial/tree/m2-service-pl).

## Sprawdź się

??? question "Co dodaje odbiornik do obrazu?"

    IMAGE_INSTALL w przestaw-image.bb.

??? question "Kto tworzy konto usługi?"

    Receptura przez useradd. Unit tylko wybiera konto.

??? question "Po co czytać dziennik?"

    Przy Type=simple usługa może zgłosić start przed dołączeniem do grupy multicast.

---

[Poprzednia](09-users.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](../03-product/index.md)
