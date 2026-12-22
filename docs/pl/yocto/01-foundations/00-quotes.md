# M1.01. Skąd się biorą notowania

Kupujący oferuje 100,01, a sprzedający chce 100,03. Różnica między ceną sprzedaży a ceną kupna to spread. Tutaj wynosi 0,02. Zanim pokażemy go na ekranie, sprawdzimy, czy ceny są poprawne i czy notowanie jest jeszcze aktualne.

Na razie wystarczą Linux i Python 3.10 lub nowszy. Pobierz repozytorium i przejdź do wersji kodu z pierwszego modułu:

```bash
git clone --branch master https://github.com/przestaw/yocto-tutorial.git
cd yocto-tutorial
git switch --detach m1-first-image
```

Tag `m1-first-image` wskazuje commit, w którym jest już nasz parser. Opcja `--detach` pozwala obejrzeć tę wersję bez przełączania się na gałąź. Kolejne polecenia wykonuj w głównym katalogu repozytorium.

Każde notowanie to jedna linia ASCII:

```text
v1,SYMBOL,BID,ASK,UNIX_MS
```

Po wersji formatu (`v1`) i symbolu instrumentu (`AAA`, `BBB` lub `CCC`) nadawca podaje najlepszą cenę kupna (`BID`) i sprzedaży (`ASK`). Wszystkie trzy instrumenty są fikcyjne. Ostatnie pole, `UNIX_MS`, zawiera czas notowania w milisekundach od epoki Uniksa.

Żeby obliczyć wiek notowania, parser odejmuje ten czas od bieżącego (`now - stamp`). Odrzuca notowania z przyszłości i te starsze niż 15 sekund, czyli 15 000 milisekund.

Zobacz, jak parser sprawdza te warunki w pliku `meta-przestaw/recipes-trading/quote-screen/files/quotes.py`:

```python
import math
import sys
import time

def now_ms():
    # Po obu stronach potoku czas podajemy w milisekundach.
    return time.time_ns() // 1_000_000

def parse(line, now):
    fields = line.removesuffix("\n").split(",")
    if not line.isascii() or len(fields) != 5 or fields[0] != "v1":
        return None
    _, symbol, bid, ask, stamp = fields
    if symbol not in ("AAA", "BBB", "CCC") or not stamp.isdigit():
        return None
    try:
        bid, ask, stamp = float(bid), float(ask), int(stamp)
    except ValueError:
        return None
    if not (math.isfinite(bid) and math.isfinite(ask) and 0 < bid <= ask):
        return None
    if not 0 <= now - stamp <= 15_000:
        return None
    return symbol, bid, ask, stamp

if __name__ == "__main__":
    for line in sys.stdin:
        q = parse(line, now_ms())
        if q is None:
            print("rejected")
        else:
            symbol, bid, ask, stamp = q
            print(f"{symbol} spread={ask - bid:.2f}")
```

Podaj na standardowe wejście programu dwa wiersze: notowanie z bieżącym czasem i tekst, który nie pasuje do formatu:

```bash
printf 'v1,AAA,100.01,100.03,%s\nbad line\n' "$(date +%s%3N)" |
  python3 meta-przestaw/recipes-trading/quote-screen/files/quotes.py
```

<!-- OUTPUT: printf ... | python3 meta-przestaw/recipes-trading/quote-screen/files/quotes.py -->

Dla pierwszego wiersza sprawdź, czy spread wynosi 0,02. Drugi wiersz parser powinien odrzucić. Liczb zmiennoprzecinkowych używamy tu do wyświetlania cen, nie do rozliczeń.

Wstaw `NaN` zamiast ceny kupna. Parser odrzuci notowanie, ale w tym przypadku wystarczyłby już warunek `0 < bid`, bo dla `NaN` zwraca `False`. Przywróć cenę kupna i wstaw `inf` zamiast ceny sprzedaży. Teraz `0 < bid <= ask` jest prawdą, choć cena sprzedaży jest nieskończona. Właśnie dlatego parser sprawdza obie ceny za pomocą `math.isfinite`.

Na koniec zostaw poprawne ceny, ale podaj znacznik czasu równy zero:

```bash
printf 'v1,AAA,1,2,0\n' | python3 meta-przestaw/recipes-trading/quote-screen/files/quotes.py
```

Parser znów odrzuci notowanie, bo od początku epoki Uniksa upłynęło znacznie więcej niż 15 sekund.

W gotowym terminalu dane do parsera dostarczy jeden z dwóch programów w C++. Pierwszy odbierze notowania rozsyłane do grupy przez UDP (User Datagram Protocol). Każdy datagram zawiera jedno notowanie bez znaku końca linii. Drugi program pobierze notowania przez HTTPS, czyli HTTP z połączeniem zabezpieczonym przez TLS (Transport Layer Security).

Oba programy przekazują notowania do ekranu przez nazwany potok FIFO (first in, first out). W potoku, tak jak w pliku, koniec rekordu oznaczamy znakiem LF.

```text
trading-screen-image (offline)

  quote-generator --UDP multicast 239.255.0.1:5000--> udp-listener (C++20, systemd)
                                                           |
                                                           v
                                          /run/trading/quotes.fifo
                                                           |
                                                           v
                                          quote-screen (Python parser + terminal screen)

trading-standalone-image (online)

  HTTPS source --libcurl--> quote-collector (C++20, systemd)
                                   |
                                   v
                     /run/trading/quotes.fifo --> quote-screen (same parser)
```

Odbiornik próbuje otworzyć FIFO do zapisu w trybie nieblokującym. Jeśli zamkniesz ekran i nikt nie czyta z potoku, próba otwarcia od razu kończy się błędem. Odbiornik pomija wtedy bieżące notowanie i działa dalej. Po ponownym uruchomieniu ekranu zobaczysz następną aktualizację, a nie kolejkę starych cen.

Oba źródła notowań uruchomimy sami. Obrazy dla `qemux86-64` i `qemuarm64` zbudujemy za pomocą Yocto Project 6.0 Wrynose (LTS), BitBake 2.18 i kas. W [lekcji M5.04](../05-release/20-buildroot.md) użyjemy tych samych źródeł programu w Buildroocie.

## Jak korzystać z kodu

Każdy moduł ma swój tag, począwszy od [m1-first-image](https://github.com/przestaw/yocto-tutorial/tree/m1-first-image). Jeśli chcesz samodzielnie rozwiązywać ćwiczenia, utwórz własną gałąź przed edycją plików. Zanim przejdziesz do kolejnego tagu, zapisz zmiany w commicie na swojej gałęzi i sprawdź, czy `git status --short` nic nie wypisuje.

Polecenie `git log --reverse --oneline m1-first-image..m2-service` pokaże, jak powstała usługa. Zmiany między etapami porównasz przez `git diff m2-service m3-product -- meta-przestaw`.

Od M3 przed uruchomieniem BitBake wystaw własny certyfikat zgodnie z [lekcją M3.02](../03-product/11-https.md). Klucz prywatny trzymaj poza repozytorium.

## Konwencje

- Polecenia zaczynające się od `kas` uruchamiasz na hoście, w katalogu głównym repozytorium.
- Polecenia wewnątrz `kas shell ... -c "..."` działają w środowisku BitBake.
- Polecenia zaczynające się od `#` w bloku tekstowym wykonuj w systemie gościa w QEMU.

![Architektura Yocto: warstwy, receptury, BitBake i obraz](../img/yocto-architecture-pl.svg)

Parser działa już na hoście. Teraz przygotujemy ten sam komputer do zbudowania systemu, w którym uruchomimy terminal.

---

[Poprzednia](index.md) · [Mapa kursu](../index.md) · [Następna](01-host.md)
