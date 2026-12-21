# 22. Konfiguracja deweloperska i produkcyjna

**Cel:** Usuniesz ustawienia logowania z laboratorium przed wydaniem.

**Czas:** [próba logowania](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [21. Typowe błędy](21-errors.md)

## Kroki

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

Przed budowaniem sprawdź końcową listę funkcji. Na konsoli szeregowej wpisz `root` i podaj puste hasło. Jeśli otworzy się powłoka, odrzuć obraz. Zakończ QEMU przez Ctrl-A, X.

## Sprawdzenie

```bash
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c "bitbake-getvar -r trading-standalone-image --value IMAGE_FEATURES"
```

Na liście nie powinno być żadnej z pięciu usuniętych funkcji.

## Pułapki

Sprawdź gotowy obraz, nie tylko YAML. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](21-errors.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](23-comparison.md)
