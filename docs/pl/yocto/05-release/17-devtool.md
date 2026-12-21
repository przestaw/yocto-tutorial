# 17. `devtool`: edycja, build i wdrożenie

**Cel:** Rozpoznasz wersję z katalogu roboczego w dzienniku gościa.

**Czas:** [zmiany w katalogu roboczym](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [M4](../04-system/milestone.md)

## Kroki

Zacznij od czystej wersji M5. Zachowaj certyfikat z laboratorium. Ustawienia produkcyjne obowiązują dopiero po dodaniu `kas/prod.yml`.

```bash
git status --short
git switch -c lab-m5 m5-release-pl
```

![Przepływ pracy z devtool i SDK](../img/yocto-devtool-sdk.svg)

Zmień tylko komunikat startowy. Jak rozpoznać, który program się uruchomił? Pracuj w jednej powłoce kas, żeby kas nie odtworzył `bblayers.conf` między poleceniami. Zacznij od zapisywalnego obrazu offline.

```bash
kas shell kas.yml:kas/trading-screen.yml
```

```bash
devtool modify udp-listener
devtool status
find workspace/sources/udp-listener -name main.cpp
```

Jeśli katalog roboczy jest inny, użyj ścieżki z `devtool status`. Przed edycją znajdź tam `main.cpp`.

W kopii `main.cpp` w workspace zamień `udp-listener: listening on ` na `udp-listener: lab build listening on `. Zostaw adres i port. Zbuduj zmieniony pakiet, a następnie obraz z tym pakietem.

```bash
devtool build udp-listener
bitbake trading-screen-image
runqemu qemux86-64 trading-screen-image nographic slirp
```

## Sprawdzenie

Przed wyłączeniem maszyny odszukaj zmieniony komunikat w dzienniku bieżącego rozruchu.

```text
# journalctl -b -u udp-listener | grep 'lab build'
# poweroff
```

<!-- OUTPUT: journalctl -b -u udp-listener | grep 'lab build' -->

Po powrocie do tej samej powłoki sprawdź różnice przed przeniesieniem zmiany. Jeśli to tylko próba, zamiast commita i `finish` wykonaj `devtool reset udp-listener`.

```bash
git -C workspace/sources/udp-listener diff
git -C workspace/sources/udp-listener commit -am "udp-listener: identify the lab build"
devtool finish udp-listener ../meta-przestaw
devtool status
git -C ../meta-przestaw status --short
exit
```

## Pułapki

Ponowne uruchomienie kas może odtworzyć bblayers.conf. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](../04-system/milestone.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](18-sdk.md)
