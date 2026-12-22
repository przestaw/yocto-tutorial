# M1. Uruchom core-image-minimal w QEMU

Sprawdź, czy w QEMU uruchamia się Poky na x86-64. Na hoście zbuduj obraz i uruchom go z konsolą szeregową w bieżącym terminalu:

```bash
kas build --target core-image-minimal kas.yml
kas shell kas.yml -c "runqemu qemux86-64 core-image-minimal nographic slirp"
```

Gdy zobaczysz `login:`, zaloguj się w QEMU jako `root`. Sprawdź architekturę i nazwę dystrybucji, a następnie wyłącz system:

```text
# uname -m
# cat /etc/os-release
# poweroff
```

Pierwsze polecenie powinno wypisać `x86_64`, a w wyniku drugiego odszukaj nazwę Poky. Po wyłączeniu systemu wrócisz do powłoki hosta.

Rozwiązanie: [m1-first-image](https://github.com/przestaw/yocto-tutorial/tree/m1-first-image).

## Sprawdź się

??? question "Jak wskazać płytkę docelową?"

    W pliku kas wpisz nazwę płytki w polu `machine`. Na tej podstawie kas ustawia zmienną `MACHINE`, która decyduje też o konfiguracji kernela.

??? question "Gdzie trafiają pobrane archiwa?"

    BitBake zapisuje archiwa w katalogu wskazanym przez `DL_DIR`, żeby nie pobierać ich ponownie. W `SSTATE_DIR` przechowuje natomiast wyniki zadań.

??? question "Po co uruchamiać obraz referencyjny?"

    Obraz referencyjny nie zawiera naszej aplikacji. Jeśli nie uda się go zbudować lub uruchomić, możemy wykluczyć jej kod i sprawdzić konfigurację hosta oraz QEMU.

Mamy już działający system bazowy. W następnym module dodamy do niego odbiornik UDP i skonfigurujemy jego uruchamianie przy starcie systemu.

---

[Poprzednia](03-first-image.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](../02-service/index.md)
