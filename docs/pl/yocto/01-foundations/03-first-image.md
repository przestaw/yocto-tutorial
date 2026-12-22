# M1.04. Pierwszy obraz: `core-image-minimal` i `runqemu`

Zbudujemy system bazowy z powłoką i uruchomimy go w QEMU. W ten sposób sprawdzimy konfigurację hosta, repozytoriów i cache, zanim do obrazu trafi nasz kod.

Zbuduj obraz referencyjny `core-image-minimal` z OpenEmbedded-Core (OE-Core). Opcja `--target` wskazuje, który obraz zbudować. Na tagu `m1-first-image` plik `kas.yml` już domyślnie wybiera ten obraz, ale na gałęzi `master` wskazuje `trading-screen-image`:

```bash
kas build --target core-image-minimal kas.yml
```

<!-- OUTPUT: kas build --target core-image-minimal kas.yml (last lines) -->

Sprawdź, czy polecenie zakończyło się kodem 0. Następnie odszukaj pliki obrazu w `build/tmp/deploy/images/qemux86-64/`:

```bash
ls build/tmp/deploy/images/qemux86-64/ | grep core-image-minimal
```

<!-- OUTPUT: ls build/tmp/deploy/images/qemux86-64/ | grep core-image-minimal -->

Na liście powinny pojawić się pliki z `core-image-minimal` w nazwie. Uruchom obraz w QEMU bez okna graficznego:

```bash
kas shell kas.yml -c "runqemu qemux86-64 core-image-minimal nographic slirp"
```

- `nographic` kieruje konsolę do bieżącego terminala.
- `slirp` włącza sieć w trybie użytkownika. Nie wymaga uprawnień roota na hoście.

Gdy w terminalu pojawi się `login:`, zaloguj się jako `root`. W QEMU możesz zostawić hasło puste dzięki ustawieniom w bloku `dev-login` w `kas.yml`. Sprawdź architekturę i dystrybucję uruchomionego systemu:

```text
# uname -a
# cat /etc/os-release
```

<!-- OUTPUT: uname -a; cat /etc/os-release (guest) -->

W wyniku `uname -a` odszukaj `x86_64`, a w `/etc/os-release` odczytaj nazwę dystrybucji. Jeśli widzisz Poky na x86-64, w QEMU działa już nasz pierwszy system.

Aby zatrzymać QEMU, naciśnij `Ctrl-A`, a potem `X`. W ćwiczeniu uruchomisz obraz ponownie i wyłączysz system z poziomu powłoki.

---

[Poprzednia](02-caches.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](milestone.md)
