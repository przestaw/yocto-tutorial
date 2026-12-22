# M5.05. Typowe błędy

Jeśli budowanie się zatrzymało albo po uruchomieniu systemu nie widzisz notowań, zacznij od komunikatu błędu lub objawu w pierwszej kolumnie. Obok znajdziesz możliwą przyczynę i sposób jej sprawdzenia.

| Objaw | Przyczyna | Naprawa |
| --- | --- | --- |
| `User namespaces are not usable by BitBake` | Ubuntu ogranicza user namespaces przez AppArmor. | Zobacz [lekcję M1.02](../01-foundations/01-host.md). |
| `TRADING_SSH_PUBKEY is empty` | Budujesz wydanie bez klucza operatora w powłoce. | Wyeksportuj klucz publiczny jak w [lekcji M5.06](22-production.md). |
| `Layer ... is not compatible with the core layer` | `LAYERSERIES_COMPAT` nie wymienia bieżącej serii wydań. | Ustaw `LAYERSERIES_COMPAT_przestaw = "wrynose"`. |
| `Nothing PROVIDES 'quote-screen'` | Ścieżka do receptury nie pasuje do wzorca `BBFILES` albo warstwa nie jest aktywna. | Porównaj ścieżkę ze wzorcem `recipes-*/*/*.bb` i sprawdź wynik `bitbake-layers show-layers`. |
| `Unable to get checksum for quote-collector SRC_URI entry lab.pem: file could not be found` | Wpis `file://` wskazuje na brakujący plik. BitBake sprawdza go już przy parsowaniu, więc brak pliku blokuje budowanie nawet wtedy, gdy nie budujesz kolektora. | Wystaw `lab.pem` jak w [lekcji M3.02](../03-product/11-https.md). Nie dodawaj go do commita. |
| `LIC_FILES_CHKSUM points to an invalid file` albo niezgodna suma | Błędna ścieżka albo suma MD5 w `LIC_FILES_CHKSUM`. | Oblicz sumę pliku ponownie poleceniem `md5sum`. Przed zmianą wartości przeczytaj tekst licencji. |
| `QA Issue: ... installed but not shipped` | `do_install` zapisuje plik, którego nie wymienia `FILES` żadnego pakietu. | Dopisz ścieżkę do `FILES:${PN}`, na przykład `tmpfiles.d` w [lekcji M3.01](../03-product/10-fifo.md). |
| `QA Issue: ... dev-so` albo zawartość `-dev` w `${PN}` | Dowiązanie `.so` trafia do głównego pakietu. | W `${PN}` instaluj tylko bibliotekę z numerem wersji. Dowiązanie `.so` zostaw dla `${PN}-dev`. |
| CMake nie znajduje `libsystemd` albo `libcurl` | Brak biblioteki w `DEPENDS` albo brak `pkg-config`. | Dodaj nazwę receptury biblioteki do `DEPENDS`, a w recepturze aplikacji wpisz `inherit pkgconfig`. |
| Usługa nie startuje, `status=217/USER` | Użytkownik z `User=` nie istnieje. | Sprawdź `USERADD_PARAM` i `USERADD_PACKAGES`. |
| `quote-screen`: `Permission denied` dla FIFO | Użytkownik nie należy do grupy `trading`. | Sprawdź `id operator` i `EXTRA_USERS_PARAMS`. |
| Ekran nie pokazuje wierszy | Nie docierają datagramy albo żaden proces nie otworzył FIFO do zapisu. | Przejrzyj wynik `journalctl -u udp-listener -b`. W wyniku `ip route` sprawdź trasę dla multicastu. |
| `forwarded` rośnie, a ekran odrzuca rekordy | Zegary nie są zsynchronizowane, znacznik czasu się powtarza albo cena jest nieprawidłowa. | Porównaj wyniki `date -u` na obu maszynach i przekaż jeden rekord do `quotes.py`. Jeśli parser go przyjmie, porównaj znaczniki czasu kolejnych notowań tego samego symbolu. |
| HTTPS nie zwraca pierwszego notowania | Niewłaściwy plik CA, adres lub data. | Powtórz obie próby `curl` i porównaj SAN certyfikatu z URL. |
| `ModuleNotFoundError` w Pythonie na urządzeniu | Moduł jest w osobnym pakiecie `python3-*`. | Znajdź pakiet przez `oe-pkgdata-util find-path`. Dopisz go do `RDEPENDS`. |
| Brak opcji kernela mimo `.cfg` | Zależność opcji jest wyłączona. | Przeczytaj wynik `bitbake -c kernel_configcheck -f virtual/kernel`. |
| Zadanie uruchamia się ponownie bez widocznej zmiany | Zmieniły się dane, z których BitBake oblicza sygnaturę zadania. | Uruchom `bitbake-diffsigs -t <recipe> <task>`. |
| Brak miejsca na dysku w trakcie budowania | Katalog budowania i cache zajęły całe dostępne miejsce. | Dodaj `INHERIT += "rm_work"`. Usuń stare obiekty z `SSTATE_DIR`. |

Po usunięciu błędów parsowania sprawdź, z której warstwy BitBake bierze recepturę ekranu.

```bash
kas shell kas.yml -c "bitbake-layers show-recipes quote-screen"
```

Na liście przy `quote-screen` powinna widnieć warstwa `meta-przestaw`. Gdy obraz działa już w laboratorium, możemy wyłączyć ułatwienia, które nie powinny trafić do wydania.

---

[Poprzednia](20-buildroot.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](22-production.md)
