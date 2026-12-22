# M3. Wyświetl notowania z obu źródeł

Uruchomimy kolejno oba obrazy w QEMU i porównamy notowania na ekranie operatora. Jeśli korzystasz z gotowej wersji [m3-product](https://github.com/przestaw/yocto-tutorial/tree/m3-product), przygotuj `lab.pem` jak w [lekcji M3.02](../03-product/11-https.md), zanim BitBake zacznie czytać receptury.

Najpierw zbuduj i uruchom na hoście obraz z generatorem i odbiornikiem UDP:

```bash
kas build kas.yml:kas/trading-screen.yml
kas shell kas.yml:kas/trading-screen.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

W QEMU sprawdź architekturę, stan obu usług i trasę do grupy multicastowej. Jeśli potok istnieje, uruchom ekran jako operator. Ceny AAA, BBB i CCC powinny się zmieniać. Zamknij ekran przez Ctrl-C i wyłącz system:

```text
# uname -m
# systemctl is-active quote-generator udp-listener
# ip -4 route get 239.255.0.1
# test -p /run/trading/quotes.fifo && su - operator -c quote-screen
# poweroff
```

Na hoście włącz serwer z lekcji M3.02, jeśli jeszcze nie działa. Teraz zbuduj i uruchom obraz z kolektorem HTTPS:

```bash
kas build kas.yml:kas/trading-standalone.yml
kas shell kas.yml:kas/trading-standalone.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

W QEMU sprawdź, czy kolektor działa, i pobierz notowanie bezpośrednio z serwera. Porównaj je z tym, co widzi operator. Tym razem na ekranie powinno być tylko AAA. Ceny się nie zmieniają, ale dzięki nowym znacznikom czasu oferta pozostaje aktualna. Zamknij ekran przez Ctrl-C i wyłącz system:

```text
# uname -m
# systemctl is-active quote-collector
# curl -fsS --cacert /etc/quote-lab.pem https://10.0.2.2:8443/quotes
# test -p /run/trading/quotes.fifo && su - operator -c quote-screen
# poweroff
```

## Sprawdź się

??? question "Dlaczego tylko jeden czytnik?"

    Dwa czytniki podzieliłyby między siebie strumień z potoku, więc żaden nie miałby gwarancji, że dostanie wszystkie notowania.

??? question "Gdzie zostaje klucz prywatny?"

    Klucz prywatny zostaje na hoście, poza repozytorium. Potrzebuje go serwer, a do obrazu z kolektorem trafia tylko certyfikat publiczny.

??? question "Co widać po zatrzymaniu źródła?"

    Ekran nadal odświeża tabelę, choć nie dostaje nowych notowań. Wiek ofert rośnie, a gdy przekroczy 15 sekund, przy ofertach pojawia się oznaczenie STALE.

Oba warianty działają na x86-64. W następnym module dostosujemy system i uruchomimy te same aplikacje na ARM64.

---

[Poprzednia](12-images.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](../04-system/index.md)
