# M4. Uruchom oba obrazy na ARM64

## Co powinno działać

Zachowaj ścieżki cache z lekcji 2. Zapisz oba podsumowania sstate, potwierdź aarch64 i powtórz M3 z tym samym serwerem. Sprawdź ceny, nie tylko stan usług.

## Sprawdzenie

```bash
kas build kas-qemuarm64.yml:kas/trading-screen.yml
kas shell kas-qemuarm64.yml:kas/trading-screen.yml -c "runqemu qemuarm64 trading-screen-image nographic slirp"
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
kas build kas-qemuarm64.yml:kas/trading-standalone.yml
kas shell kas-qemuarm64.yml:kas/trading-standalone.yml -c "runqemu qemuarm64 trading-standalone-image nographic slirp"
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

Rozwiązanie: [m4-arm64-pl](https://github.com/przestaw/yocto-tutorial/tree/m4-arm64-pl). Przed parsowaniem przygotuj `lab.pem` jak w [lekcji 11](../03-product/11-https.md).

## Sprawdź się

??? question "Który cache pozwala pominąć kompilację narzędzi hosta?"

    SSTATE_DIR, jeśli sygnatury zadań są zgodne.

??? question "Dlaczego potok działa mimo blokady zapisu do głównego systemu plików?"

    Znajduje się na zapisywalnym montowaniu /run.

??? question "Która opcja pozwala dołączyć do grupy?"

    CONFIG_IP_MULTICAST. Trasowanie to odrębna operacja.

---

[Poprzednia](16-arm64.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](../05-release/index.md)
