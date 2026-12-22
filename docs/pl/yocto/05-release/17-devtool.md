# M5.01. `devtool`: edycja, budowanie i próba w QEMU

Zmienimy komunikat startowy odbiornika, żeby po uruchomieniu obrazu w QEMU rozpoznać w dzienniku nową wersję programu.

Zacznij od wersji M5 bez lokalnych zmian, ale zachowaj certyfikat z laboratorium. Ustawienia produkcyjne obowiązują dopiero po dołączeniu `kas/prod.yml` do konfiguracji.

```bash
git status --short
git switch -c lab-m5 m5-release
```

![Przepływ pracy z devtool i SDK](../img/yocto-devtool-sdk-pl.svg)

Wybierz wariant offline z zapisywalnym systemem plików. Do końca ćwiczenia pracuj w jednej powłoce kas, żeby kas nie odtworzył `bblayers.conf` między poleceniami.

```bash
kas shell kas.yml:kas/trading-screen.yml
```

W tej powłoce przygotuj roboczą kopię źródeł odbiornika i znajdź w niej plik z funkcją główną.

```bash
devtool modify udp-listener
devtool status
find workspace/sources/udp-listener -name main.cpp
```

Jeśli katalog roboczy jest inny, użyj ścieżki z `devtool status` i tam poszukaj `main.cpp`.

W roboczej kopii `main.cpp` zamień `udp-listener: listening on ` na `udp-listener: lab build listening on `. Adres i port zostaw bez zmian. Zbuduj najpierw pakiet, a potem obraz z tym pakietem i uruchom go w QEMU.

```bash
devtool build udp-listener
bitbake trading-screen-image
runqemu qemux86-64 trading-screen-image nographic slirp
```

## Zmiana w dzienniku QEMU

Przed wyłączeniem maszyny odszukaj zmieniony komunikat w dzienniku bieżącego rozruchu.

```text
# journalctl -b -u udp-listener | grep 'lab build'
# poweroff
```

<!-- OUTPUT: journalctl -b -u udp-listener | grep 'lab build' -->

Jeśli w dzienniku widzisz nowy komunikat, wiesz już, że uruchomił się zmieniony odbiornik. Po powrocie do powłoki kas sprawdź różnice. Żeby przenieść zmianę do warstwy, zrób commit i wykonaj `finish`. Jeśli to tylko próba, zamiast tych dwóch kroków wykonaj `devtool reset udp-listener`.

```bash
git -C workspace/sources/udp-listener diff
git -C workspace/sources/udp-listener commit -am "udp-listener: identify the lab build"
devtool finish udp-listener ../meta-przestaw
devtool status
git -C ../meta-przestaw status --short
exit
```

Na koniec sprawdź, czy odbiornik zniknął z listy projektów roboczych i jakie zmiany Git widzi w warstwie. W następnej lekcji zbudujemy aplikację poza BitBake.

---

[Poprzednia](../04-system/milestone.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](18-sdk.md)
