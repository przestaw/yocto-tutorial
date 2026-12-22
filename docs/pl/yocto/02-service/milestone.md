# M2. Uruchom udp-listener przy starcie systemu

Sprawdź, czy odbiornik zaczyna nasłuchiwać po rozruchu bez ręcznego uruchamiania usługi i bez uprawnień roota. Zbuduj obraz i uruchom go w QEMU:

```bash
kas build kas.yml
kas shell kas.yml -c "runqemu qemux86-64 przestaw-image nographic slirp"
```

W QEMU sprawdź stan usługi, adres nasłuchu i uprawnienia procesu. Ostatnie polecenie wyłączy system:

```text
# systemctl is-enabled udp-listener
# systemctl is-active udp-listener
# journalctl -b -u udp-listener
# pid=$(systemctl show -p MainPID --value udp-listener) && test "$pid" -gt 0 && grep '^Uid:' "/proc/$pid/status" && id -u udp-listener
# poweroff
```

Pierwsze dwa polecenia powinny wypisać odpowiednio `enabled` i `active`. W dzienniku szukaj adresu `239.255.0.1:5000`. Druga liczba w wierszu `Uid:` powinna być różna od zera i równa UID konta odbiornika.

Rozwiązanie: [m2-service](https://github.com/przestaw/yocto-tutorial/tree/m2-service).

## Sprawdź się

??? question "Jak odbiornik trafia do obrazu?"

    W recepturze obrazu `przestaw-image.bb` wpisujemy pakiet odbiornika do `IMAGE_INSTALL`. Samo zbudowanie pakietu nie dodaje go do obrazu.

??? question "Kto tworzy konto usługi?"

    Receptura odbiornika korzysta z klasy `useradd`, żeby utworzyć konto przy instalacji pakietu. Unit tylko wskazuje, na którym koncie uruchomić program.

??? question "Po co czytać dziennik?"

    Przy `Type=simple` systemd może uznać usługę za uruchomioną, zanim odbiornik dołączy do grupy multicast. Dopiero komunikat w dzienniku potwierdza, że odbiornik zaczął nasłuchiwać.

Odbiornik uruchamia się razem z systemem na własnym koncie. W M3 połączymy usługi potokiem, żeby na tym samym ekranie wyświetlać notowania z jednego z dwóch źródeł.

---

[Poprzednia](09-users.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](../03-product/index.md)
