# M5.06. Konfiguracja deweloperska i produkcyjna

W laboratorium logujesz się jako root bez hasła. W wydaniu usuń funkcje deweloperskie po rozwinięciu zmiennych i zablokuj hasło roota. Użyj osobnego pliku `kas/prod.yml`. W tym ćwiczeniu nie konfigurujesz zdalnej administracji.

```yaml
header:
  version: 14

local_conf_header:
  production: |
    IMAGE_FEATURES:remove = "allow-empty-password empty-root-password allow-root-login serial-autologin-root ssh-server-dropbear"
    EXTRA_USERS_PARAMS:append:pn-trading-standalone-image = " usermod -L root; "
```

```bash
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c "bitbake-getvar -r trading-standalone-image --value IMAGE_FEATURES"
kas build kas.yml:kas/trading-standalone.yml:kas/prod.yml
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

Przed budowaniem sprawdź, czy z `IMAGE_FEATURES` zniknęło wszystkich pięć funkcji. Na konsoli szeregowej wpisz `root` i podaj puste hasło. Jeśli otworzy się powłoka, odrzuć obraz. Zakończ QEMU przez Ctrl-A, X.

---

[Poprzednia](21-errors.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](23-comparison.md)
