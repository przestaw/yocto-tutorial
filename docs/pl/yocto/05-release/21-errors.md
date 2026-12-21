# 21. Typowe błędy

**Cel:** Odróżnisz nieaktywną warstwę od brakującej receptury.

**Czas:** [analiza logów](../index.md#pomiar-czasu) · bez budowania

**Wymaga:** [20. Ten sam produkt w Buildroocie](20-buildroot.md)

## Kroki

| Objaw | Przyczyna | Naprawa |
| --- | --- | --- |
| `Layer ... is not compatible with the core layer` | `LAYERSERIES_COMPAT` nie wymienia bieżącej serii wydań. | Ustaw `LAYERSERIES_COMPAT_przestaw = "wrynose"`. |
| `Nothing PROVIDES 'quote-screen'` | Receptura leży poza wzorcem `BBFILES` albo warstwa nie jest aktywna. | Sprawdź ścieżkę `recipes-*/*/*.bb` i `bitbake-layers show-layers`. |
| `Unable to get checksum for quote-collector SRC_URI entry lab.pem: file could not be found` | Wpis `file://` wskazuje brakujący plik. BitBake sprawdza go już przy parsowaniu, więc staje każdy build, nie tylko ta receptura. | Wystaw `lab.pem` jak w [lekcji 11](../03-product/11-https.md). Nie commituj go. |
| `LIC_FILES_CHKSUM points to an invalid file` albo niezgodna suma | Błędna ścieżka albo MD5 w `LIC_FILES_CHKSUM`. | Policz ponownie `md5sum` pliku. Przeczytaj tekst licencji przed zmianą wartości. |
| `QA Issue: ... installed but not shipped` | `do_install` zapisuje plik, którego nie wymienia `FILES` żadnego pakietu. | Dopisz ścieżkę do `FILES:${PN}`, na przykład `tmpfiles.d` w [lekcji 10](../03-product/10-fifo.md). |
| `QA Issue: ... dev-so` albo zawartość `-dev` w `${PN}` | Dowiązanie `.so` trafia do głównego pakietu. | W `${PN}` instaluj tylko bibliotekę z numerem wersji. Dowiązanie `.so` zostaw dla `${PN}-dev`. |
| CMake nie znajduje `libsystemd` albo `libcurl` | Brak biblioteki w `DEPENDS` albo brak `pkg-config`. | Dodaj recepturę do `DEPENDS` i `inherit pkgconfig`. |
| Usługa nie startuje, `status=217/USER` | Użytkownik z `User=` nie istnieje. | Sprawdź `USERADD_PARAM` i `USERADD_PACKAGES`. |
| `quote-screen`: `Permission denied` dla FIFO | Użytkownik nie należy do grupy `trading`. | Sprawdź `id operator` i `EXTRA_USERS_PARAMS`. |
| Ekran nie pokazuje wierszy | Nie docierają datagramy albo żaden piszący nie otworzył FIFO. | Przeczytaj `journalctl -u udp-listener -b`. Sprawdź `ip route` dla multicastu. |
| `forwarded` rośnie, a ekran odrzuca rekordy | Rozbieżne zegary, powtórzony czas lub zła cena. | Porównaj `date -u` na obu maszynach i przekaż jeden rekord do `quotes.py`. |
| HTTPS nie zwraca pierwszego notowania | Niewłaściwy plik CA, adres lub data. | Powtórz obie próby `curl` i porównaj SAN certyfikatu z URL. |
| `ModuleNotFoundError` w Pythonie na urządzeniu | Moduł jest w osobnym pakiecie `python3-*`. | Znajdź pakiet przez `oe-pkgdata-util find-path`. Dopisz go do `RDEPENDS`. |
| Brak opcji kernela mimo `.cfg` | Zależność opcji jest wyłączona. | Przeczytaj wynik `bitbake -c kernel_configcheck -f virtual/kernel`. |
| Zadanie uruchamia się ponownie bez widocznej zmiany | Zmieniło się wejście sygnatury. | Uruchom `bitbake-diffsigs -t <recipe> <task>`. |
| Brak miejsca na dysku w trakcie buildu | Katalog budowania i cache przerastają dysk. | Dodaj `INHERIT += "rm_work"`. Usuń stare obiekty z `SSTATE_DIR`. |

## Sprawdzenie

```bash
kas shell kas.yml -c "bitbake-layers show-recipes quote-screen"
```

Znajdź quote-screen w warstwie produktu.

## Pułapki

Usuń błędy parsowania przed sprawdzaniem pakietów. [Typowe błędy](#kroki).

---

[Poprzednia](20-buildroot.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](22-production.md)
