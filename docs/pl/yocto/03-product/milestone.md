# M3. Wyświetl notowania z obu źródeł

## Co powinno działać

Przez multicast mają się zmieniać ceny AAA, BBB i CCC. Przez HTTPS przychodzi tylko AAA ze stałą ceną i nowym czasem. Przed drugim rozruchem włącz serwer z lekcji 11. Ekran zamykaj przez Ctrl-C.

## Sprawdzenie

```bash
kas build kas.yml:kas/trading-screen.yml
kas shell kas.yml:kas/trading-screen.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

W QEMU:

```bash
uname -m
systemctl is-active quote-generator udp-listener
ip -4 route get 239.255.0.1
test -p /run/trading/quotes.fifo && su - operator -c quote-screen
poweroff
```

```bash
kas build kas.yml:kas/trading-standalone.yml
kas shell kas.yml:kas/trading-standalone.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

W QEMU:

```bash
uname -m
systemctl is-active quote-collector
curl -fsS --cacert /etc/quote-lab.pem https://10.0.2.2:8443/quotes
test -p /run/trading/quotes.fifo && su - operator -c quote-screen
poweroff
```

## Kod

Rozwiązanie: [m3-product-pl](https://github.com/przestaw/yocto-tutorial/tree/m3-product-pl). Przed parsowaniem przygotuj `lab.pem` jak w [lekcji 11](../03-product/11-https.md).

## Sprawdź się

??? question "Dlaczego tylko jeden czytnik?"

    Dwa czytniki dostają różne części tego samego strumienia.

??? question "Gdzie zostaje klucz prywatny?"

    Na hoście, poza repozytorium.

??? question "Co widać po zatrzymaniu źródła?"

    Wiek ofert rośnie, a stare oferty dostają oznaczenie STALE.

---

[Poprzednia](12-images.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](../04-system/index.md)
