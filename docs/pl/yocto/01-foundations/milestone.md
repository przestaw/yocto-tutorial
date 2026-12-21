# M1. Uruchom core-image-minimal w QEMU

## Co powinno działać

Zaloguj się przez konsolę szeregową. Potwierdź x86_64 i odczytaj nazwę dystrybucji.

## Sprawdzenie

```bash
kas build --target core-image-minimal kas.yml
kas shell kas.yml -c "runqemu qemux86-64 core-image-minimal nographic slirp"
```

W QEMU:

```bash
uname -m
cat /etc/os-release
poweroff
```

## Kod

Rozwiązanie: [m1-first-image-pl](https://github.com/przestaw/yocto-tutorial/tree/m1-first-image-pl).

## Sprawdź się

??? question "Co wybiera płytę?"

    MACHINE, ustawiane przez pole machine w kas.

??? question "Gdzie trafiają pobrane archiwa?"

    Do DL_DIR. SSTATE_DIR przechowuje wyniki zadań.

??? question "Po co uruchamiać obraz referencyjny?"

    Pozwala oddzielić problemy hosta i QEMU od błędów aplikacji.

---

[Poprzednia](03-first-image.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](../02-service/index.md)
