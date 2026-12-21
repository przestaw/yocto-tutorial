# M5.2. Test rozruchu w `testimage` i parsera w `ptest`

**Cel:** Sprawdzisz, czy usługi wariantu `screen` startują samoczynnie, czy operator dostaje notowania i czy parser z obrazu działa poprawnie.

**Czas:** [testy w gościu](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [Ekran z lekcji 10](../03-product/10-fifo.md) i własny `lab.pem` z [lekcji 11](../03-product/11-https.md). To ćwiczenie następuje po [M5.1](25-updates.md), ale nie korzysta z konfiguracji aktualizacji.

## Kroki

Z manifestu dowiesz się, czy w obrazie jest `udp-listener`. Czy po starcie systemu `operator` może odczytać notowanie? Czy ekran odrzuci notowanie przeterminowane o jedną milisekundę? W pierwszym teście użyjesz danych z generatora, w drugim podasz parserowi stałą wartość czasu.

### 1. Wybierz obraz do testów

Zacznij w katalogu głównym repozytorium kursu, na tagu [m5-2-tests-pl](https://github.com/przestaw/yocto-tutorial/tree/m5-2-tests-pl) z gałęzi `kurs_pl`. Wszystkie opisane niżej pliki już tam są. Użyj ważnego `lab.pem` z lekcji 11. Choć `screen` korzysta z multicastu, BitBake parsuje też recepturę kolektora.

Użyj obrazu deweloperskiego dla `qemux86-64` z zapisywalnym systemem plików. Uruchamiaj go tylko w odizolowanym laboratorium. Testy QEMU w Wrynose wymagają `allow-empty-password`, `empty-root-password` i `allow-root-login`. Te ustawienia są już w konfiguracji bazowej, a obraz zawiera Dropbear. Nie dołączaj konfiguracji produkcyjnej ani wariantu tylko do odczytu.

```bash
git status --short
git switch --detach m5-2-tests-pl
unset KAS_BUILD_DIR
cfg=kas.yml:kas/trading-screen.yml:kas/tests.yml
cat kas/tests.yml
kas build "$cfg"
```

`IMAGE_CLASSES` dodaje zadanie `testimage`. `TEST_RUNQEMUPARAMS` wybiera sieć w trybie użytkownika (`slirp`). `TEST_SUITES` wybiera `ping ssh trading_screen ptest`. Przy `slirp` test `ping` rozpoznaje adres lokalny i kończy się bez sprawdzania gościa. Dopiero test SSH wykonuje polecenie w gościu.

### 2. Sprawdź rozruch bez ręcznego uruchamiania usług

```bash
cat meta-przestaw/lib/oeqa/runtime/cases/trading_screen.py
```

Po sprawdzeniu SSH host uruchamia `TradingScreenTest.test_screen_boot`. Metoda `self.target.run()` zwraca kod zakończenia i wynik polecenia wykonanego w gościu. Test ponawia `systemctl is-active` osobno dla `quote-generator.service` i `udp-listener.service`. Gdy podasz obie nazwy w jednym wywołaniu, do sukcesu wystarczy aktywność **jednej** usługi.

Aktywny proces może wciąż czekać na dane. Test przełącza się na konto `operator`, sprawdza, czy `/run/trading/quotes.fifo` jest potokiem nazwanym, i czeka na wiersz zaczynający się od `v1` i znanego symbolu. Przekroczenie limitu czasu oznacza błąd. Sprawdzasz multicast, odbiornik i uprawnienia FIFO, ale nie wyświetlanie notowań.

### 3. Sprawdź zainstalowany parser

```bash
app=meta-przestaw/recipes-trading/quote-screen
cat "$app/quote-screen_1.0.bbappend" "$app/files/run-ptest"
```

Plik `.bbappend` dziedziczy klasę `ptest` i dodaje `run-ptest` do `SRC_URI`. Gdy `DISTRO_FEATURES` zawiera `ptest`, Wrynose instaluje skrypt w `PTEST_PATH`. Konfiguracja dodaje do obrazu `quote-screen-ptest` i `ptest-runner`, a nie testy wszystkich pakietów.

`run-ptest` importuje `quotes.py` z `/usr/share/quote-screen` w gościu. Jako bieżący czas podaje `20000` milisekund. Zgodnie z [regułą z lekcji 0](../01-foundations/00-quotes.md) notowanie ze znacznikiem `5000` jest jeszcze ważne, a ze znacznikiem `4999` już nie. Parser musi też odrzucić świeże notowanie z ceną kupna wyższą od ceny sprzedaży. Każdy przypadek wypisuje `PASS:` albo `FAIL:`. Jeśli wynik różni się od oczekiwanego, skrypt zwraca niezerowy kod.

### 4. Uruchom oba testy

```bash
kas shell "$cfg" -c 'bitbake -c testimage trading-screen-image'
```

`testimage` uruchamia QEMU, wykonuje wybrane testy i zatrzymuje gościa. Zestaw `ptest` wywołuje `ptest-runner` przez SSH. Nie uruchamiaj drugiej instancji QEMU ani nie otwieraj FIFO do odczytu w drugim procesie.

## Sprawdzenie

```bash
kas shell "$cfg" -c '
  logs=$(bitbake-getvar -r trading-screen-image --value TEST_LOG_DIR) &&
  cat "$logs/ptest_log/ptest-runner.log"
'
```

Sprawdź, czy zadanie i `test_screen_boot` zakończyły się sukcesem w bieżącym przebiegu. W sekcji `quote-screen` w logu znajdź potwierdzenie, że przeszły `age-limit`, `too-old` i `crossed`. Brak sekcji albo pominięcie testu nie potwierdza działania parsera.

Żeby sprawdzić, który test wykryje regresję, w `files/quotes.py` w katalogu `quote-screen` zmień `<= 15_000` na `< 15_000`. Powtórz build i `testimage` z tą samą konfiguracją. Z trzech przypadków parsera powinien nie przejść tylko `age-limit`. Przywróć porównanie z `<=` i powtórz oba polecenia.

## Pułapki

Jeśli SSH nie nawiąże połączenia, zanim zajrzysz do parsera, sprawdź bieżący `qemu_boot_log.*` w `TEST_LOG_DIR` i ustawienia logowania w obrazie. Jeśli usługa nie przechodzi w stan aktywny, przeczytaj fragment dziennika w komunikacie błędu testu. Po nieudanym rozruchu nie oceniaj wyników na podstawie starego `ptest_log`.

Źródła Wrynose: [testimage](https://github.com/openembedded/openembedded-core/blob/wrynose/meta/classes-recipe/testimage.bbclass), [ptest](https://github.com/openembedded/openembedded-core/blob/wrynose/meta/classes-recipe/ptest.bbclass), [uruchamianie testów w OEQA](https://github.com/openembedded/openembedded-core/blob/wrynose/meta/lib/oeqa/runtime/cases/ptest.py).

[Typowe błędy](21-errors.md)

## Sprawdź się

??? question "Dlaczego przed sprawdzeniem usług nie wywołujemy systemctl start?"

    Ręczny start mógłby ukryć brak zależności przy rozruchu albo wyłączony autostart.

??? question "Dlaczego FIFO odczytuje operator, a nie root?"

    Root mógłby odczytać potok nawet wtedy, gdy uprawnienia blokują dostęp użytkownikowi ekranu.

??? question "Po co podawać stały czas zamiast czekać 15 sekund?"

    Stały czas pozwala sprawdzić dokładnie granicę ważności i następną milisekundę niezależnie od tego, kiedy system przydzieli procesowi czas procesora.

---

[Poprzednia](25-updates.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](../index.md)
