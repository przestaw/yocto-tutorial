# 0. Skąd się biorą notowania

**Cel:** Odczytasz ofertę i odrzucisz nieaktualne dane.

**Czas:** [próba parsera](../index.md#pomiar-czasu) · bez budowania

**Wymaga:** [Wymagania kursu](../index.md)

## Kroki

Kupujący oferuje 100,01. Sprzedający chce 100,03. Ile wynosi różnica i sprzed ilu sekund jest ta oferta? Zacznijmy od jednej linii na standardowym wejściu. Na razie wystarczą Linux i Python w wersji co najmniej 3.10.

```bash
git clone --branch kurs_pl https://github.com/przestaw/yocto-tutorial.git
cd yocto-tutorial
git switch --detach m1-first-image-pl
```

Polecenia wykonuj w głównym katalogu repozytorium. Pierwsza wersja zawiera już poniższy parser. Przeczytaj go i podaj mu dwa przykładowe wiersze.

Każde notowanie to jedna linia ASCII:

```text
v1,SYMBOL,BID,ASK,UNIX_MS
```

`v1` to wersja formatu. `UNIX_MS` to czas notowania w milisekundach od epoki Uniksa.

Nadawca podaje kolejno najlepszą cenę kupna i sprzedaży. Użyjemy trzech fikcyjnych instrumentów. W datagramie mieści się jeden rekord bez znaku końca linii. W pliku i potoku nazwanym każdy rekord kończy się znakiem LF.

`meta-przestaw/recipes-trading/quote-screen/files/quotes.py`:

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

```bash
printf 'v1,AAA,100.01,100.03,%s\nbad line\n' "$(date +%s%3N)" |
  python3 meta-przestaw/recipes-trading/quote-screen/files/quotes.py
```

<!-- OUTPUT: printf ... | python3 meta-przestaw/recipes-trading/quote-screen/files/quotes.py -->

Sprawdź odejmowanie: spread powinien wynieść 0,02. Parser ma odrzucić drugą linię. Wstaw `NaN` zamiast ceny kupna. Samo porównanie z zerem nie wystarczyłoby do wykrycia błędu. Liczb zmiennoprzecinkowych używamy do wyświetlania cen, nie do rozliczeń.

Zamykasz terminal. Czy odbiornik też powinien się zatrzymać? Gdyby odkładał każdą ofertę do twojego powrotu, po otwarciu ekranu oglądałbyś stare ceny. Gdy nikt nie czyta, pomijamy notowania. Wystarczy następna aktualizacja.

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

UDP to User Datagram Protocol.
FIFO (first in, first out) to nazwany potok w systemie plików.
HTTPS to HTTP przez TLS (Transport Layer Security).

Oba obrazy zbudujemy dla `qemux86-64` i `qemuarm64` za pomocą Yocto Project 6.0 Wrynose (LTS), BitBake 2.18 i kas. Oba źródła danych uruchomimy sami. W [lekcji 20](../05-release/20-buildroot.md) spakujemy te same źródła w Buildroocie.

### Jak korzystać z kodu

Zacznij od [m1-first-image-pl](https://github.com/przestaw/yocto-tutorial/tree/m1-first-image-pl). Możesz czytać gotowe pliki albo rozwiązywać ćwiczenia na własnej gałęzi. Przed zmianą taga zapisz zmiany na tej gałęzi i sprawdź, czy `git status --short` nic nie wypisuje. Nie nadpisuj swojej pracy, żeby przejść do kolejnej lekcji.

Polecenie `git log --reverse --oneline m1-first-image-pl..m2-service-pl` pokaże, jak powstała usługa. Zmiany między etapami porównasz przez `git diff m2-service-pl m3-product-pl -- meta-przestaw`.

Od M3 przed uruchomieniem BitBake wystaw własny certyfikat zgodnie z [lekcją 11](../03-product/11-https.md). Klucz prywatny trzymaj poza repozytorium.

### Konwencje

- Polecenia zaczynające się od `kas` uruchamiasz na hoście, w katalogu głównym repozytorium.
- Polecenia wewnątrz `kas shell ... -c "..."` działają w środowisku BitBake.
- Polecenia zaczynające się od `#` w bloku tekstowym uruchamiasz w gościu QEMU.

![Architektura Yocto: warstwy, receptury, BitBake i obraz](../img/yocto-architecture.svg)

## Sprawdzenie

```bash
printf 'v1,AAA,1,2,0\n' | python3 meta-przestaw/recipes-trading/quote-screen/files/quotes.py
```

Parser odrzuca przeterminowaną ofertę.

## Pułapki

Podaj milisekundy, nie sekundy. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](index.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](01-host.md)
