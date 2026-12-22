# M4. Uruchom oba obrazy na ARM64

Sprawdź, czy na ARM64 oba warianty ekranu działają tak jak w M3. Sam stan usług nie wystarczy, bo nie mówi, czy docierają nowe notowania.

Zachowaj ścieżki cache z lekcji M1.03 i zapisz podsumowanie sstate dla każdego obrazu. Zacznij od wersji z odbiornikiem UDP:

```bash
kas build kas-qemuarm64.yml:kas/trading-screen.yml
kas shell kas-qemuarm64.yml:kas/trading-screen.yml -c "runqemu qemuarm64 trading-screen-image nographic slirp"
```

W QEMU sprawdź, czy `uname -m` zwraca `aarch64`, obie usługi są aktywne, a system ma trasę do grupy multicastowej. Na ekranie powinny się zmieniać ceny AAA, BBB i CCC. Wyjdź z ekranu klawiszami Ctrl-C i wyłącz system:

```text
# uname -m
# systemctl is-active quote-generator udp-listener
# ip -4 route get 239.255.0.1
# test -p /run/trading/quotes.fifo && su - operator -c quote-screen
# poweroff
```

Upewnij się, że na hoście działa ten sam serwer HTTPS co w M3. Zbuduj i uruchom drugi obraz:

```bash
kas build kas-qemuarm64.yml:kas/trading-standalone.yml
kas shell kas-qemuarm64.yml:kas/trading-standalone.yml -c "runqemu qemuarm64 trading-standalone-image nographic slirp"
```

W QEMU ponownie potwierdź `aarch64`. Sprawdź, czy usługa jest aktywna i czy `curl` pobiera notowania. Tym razem cena AAA pozostaje stała, ale znacznik czasu powinien się zmieniać. Przed wyłączeniem systemu wyjdź z ekranu klawiszami Ctrl-C:

```text
# uname -m
# systemctl is-active quote-collector
# curl -fsS --cacert /etc/quote-lab.pem https://10.0.2.2:8443/quotes
# test -p /run/trading/quotes.fifo && su - operator -c quote-screen
# poweroff
```

Rozwiązanie: [m4-arm64](https://github.com/przestaw/yocto-tutorial/tree/m4-arm64). Przed parsowaniem przygotuj `lab.pem` jak w [lekcji M3.02](../03-product/11-https.md).

## Sprawdź się

??? question "Który cache pozwala pominąć kompilację narzędzi hosta?"

    Jeśli sygnatury zadań się zgadzają, BitBake może pobrać gotowe narzędzia z cache stanu współdzielonego w SSTATE_DIR zamiast kompilować je ponownie.

??? question "Dlaczego potok działa mimo blokady zapisu do głównego systemu plików?"

    Potok znajduje się w /run. System montuje ten katalog osobno jako tmpfs, więc nadal można w nim zapisywać dane.

??? question "Która opcja kernela pozwala dołączyć do grupy multicastowej?"

    Opcja CONFIG_IP_MULTICAST pozwala odbiornikowi dołączyć do grupy. Nie musi on przekazywać pakietów między interfejsami, więc nie potrzebuje do tego trasowania multicastu.

Oba warianty ekranu działają już na ARM64. W M5 sprawdzimy, jak przetestować zmianę w aplikacji i co trafia do wydania.

---

[Poprzednia](16-arm64.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](../05-release/index.md)
