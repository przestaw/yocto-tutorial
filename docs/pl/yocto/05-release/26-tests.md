# M5.10. Test rozruchu w `testimage` i parsera w `ptest`

Pierwszy test automatycznie sprawdzi, czy po rozruchu `operator` może odczytać notowanie z generatora. W drugim ustawimy stały czas, żeby sprawdzić, czy parser odrzuci ofertę przeterminowaną o jedną milisekundę.

## 1. Wybierz obraz do testów

Na tagu [m5-2-tests](https://github.com/przestaw/yocto-tutorial/tree/m5-2-tests) znajdziesz testy [ekranu z M3.01](../03-product/10-fifo.md). Pomiń ustawienia aktualizacji z M5.09. Zachowaj ważny `lab.pem` z [M3.02](../03-product/11-https.md), bo BitBake parsuje też recepturę kolektora HTTPS.

Użyj obrazu deweloperskiego dla `qemux86-64` z zapisywalnym systemem plików. Uruchamiaj go tylko w odizolowanym laboratorium. Testy QEMU w Wrynose wymagają `allow-empty-password`, `empty-root-password` i `allow-root-login`. Te ustawienia są już w konfiguracji bazowej, a obraz zawiera Dropbear. Nie dołączaj konfiguracji produkcyjnej ani wariantu tylko do odczytu.

```bash
git status --short
git switch --detach m5-2-tests
unset KAS_BUILD_DIR
cfg=kas.yml:kas/trading-screen.yml:kas/tests.yml
cat kas/tests.yml
kas build "$cfg"
```

W konfiguracji `IMAGE_CLASSES` dodaje zadanie `testimage`, a `TEST_RUNQEMUPARAMS` włącza sieć w trybie użytkownika (`slirp`). Zmienna `TEST_SUITES` określa, które testy uruchomimy: `ping ssh trading_screen ptest`.

Przy `slirp` test `ping` rozpoznaje adres lokalny i kończy się bez sprawdzania systemu gościa. Dopiero test SSH wykonuje w nim polecenie.

## 2. Sprawdź rozruch bez ręcznego uruchamiania usług

Otwórz kod testu i sprawdź, jak ustala, czy po rozruchu działają obie usługi.

```bash
cat meta-przestaw/lib/oeqa/runtime/cases/trading_screen.py
```

Po sprawdzeniu połączenia SSH host uruchamia `TradingScreenTest.test_screen_boot`. Metoda `self.target.run()` zwraca kod zakończenia i wynik polecenia wykonanego w systemie gościa. Test ponawia `systemctl is-active` osobno dla `quote-generator.service` i `udp-listener.service`. Gdybyśmy podali obie nazwy naraz, `systemctl is-active` zwróciłoby kod 0, nawet gdyby działała tylko **jedna** usługa.

Aktywny proces może jednak wciąż czekać na dane. Dlatego test przełącza się na konto `operator`, sprawdza, czy `/run/trading/quotes.fifo` jest potokiem nazwanym, i czyta z niego jeden wiersz. Test kończy się błędem, jeśli odczyt przekroczy limit czasu albo ten wiersz nie zaczyna się od `v1,AAA,`, `v1,BBB,` lub `v1,CCC,`. W ten sposób sprawdzamy multicast, odbiornik i uprawnienia FIFO, ale nie samo wyświetlanie notowań.

## 3. Sprawdź zainstalowany parser

Zobacz, jak dołączamy test parsera do obrazu i skąd skrypt pobiera kod do sprawdzenia.

```bash
app=meta-przestaw/recipes-trading/quote-screen
cat "$app/quote-screen_1.0.bbappend" "$app/files/run-ptest"
```

Plik `.bbappend` dziedziczy klasę `ptest` i dodaje `run-ptest` do `SRC_URI`. Gdy `DISTRO_FEATURES` zawiera `ptest`, Wrynose instaluje skrypt w `PTEST_PATH`. Konfiguracja dodaje do obrazu `quote-screen-ptest` i `ptest-runner`, a nie testy wszystkich pakietów.

Skrypt `run-ptest` importuje `quotes.py` z katalogu `/usr/share/quote-screen` w systemie gościa. Jako bieżący czas podaje `20000` milisekund. Zgodnie z [regułą z lekcji M1.01](../01-foundations/00-quotes.md) notowanie ze znacznikiem `5000` ma dokładnie 15 sekund, więc jest jeszcze ważne. Notowanie ze znacznikiem `4999` jest już o milisekundę za stare.

Parser musi też odrzucić świeże notowanie z ceną kupna wyższą od ceny sprzedaży. Dla każdego przypadku skrypt wypisuje `PASS:` albo `FAIL:`. Jeśli choć jeden wynik różni się od oczekiwanego, skrypt zwraca niezerowy kod.

## 4. Uruchom oba testy

Nie uruchamiaj drugiej instancji QEMU ani nie otwieraj FIFO do odczytu w drugim procesie. Wystarczy jedno polecenie:

```bash
kas shell "$cfg" -c 'bitbake -c testimage trading-screen-image'
```

Zadanie `testimage` uruchamia QEMU, wykonuje wybrane testy i zatrzymuje maszynę. W ramach zestawu `ptest` przez SSH uruchamia się `ptest-runner`. Odczytaj jego dziennik:

```bash
kas shell "$cfg" -c '
  logs=$(bitbake-getvar -r trading-screen-image --value TEST_LOG_DIR) &&
  cat "$logs/ptest_log/ptest-runner.log"
'
```

Sprawdź w wynikach bieżącego przebiegu, czy całe zadanie i `test_screen_boot` zakończyły się powodzeniem. W sekcji `quote-screen` odszukaj wyniki `age-limit`, `too-old` i `crossed`. Wszystkie trzy testy powinny przejść. Jeśli brakuje sekcji albo któryś test pominięto, nie masz potwierdzenia, że parser działa poprawnie.

Teraz celowo wprowadź błąd. W pliku `files/quotes.py` w katalogu `quote-screen` zmień `<= 15_000` na `< 15_000`. Zbuduj obraz ponownie i uruchom `testimage` z tą samą konfiguracją. Tylko `age-limit` powinien zgłosić błąd, bo parser odrzuca teraz także notowanie mające dokładnie 15 sekund. Przywróć porównanie z `<=`, powtórz oba polecenia i sprawdź, czy znów przechodzą wszystkie trzy testy.

Jeśli nie udało się połączyć przez SSH, zacznij od bieżącego pliku `qemu_boot_log.*` w `TEST_LOG_DIR` i ustawień logowania w obrazie, nie od kodu parsera. Jeśli usługa nie przechodzi w stan aktywny, przeczytaj fragment dziennika w komunikacie błędu testu. Po nieudanym rozruchu nie oceniaj wyników na podstawie starego `ptest_log`.

Źródła Wrynose: [testimage](https://github.com/openembedded/openembedded-core/blob/wrynose/meta/classes-recipe/testimage.bbclass), [ptest](https://github.com/openembedded/openembedded-core/blob/wrynose/meta/classes-recipe/ptest.bbclass), [uruchamianie testów w OEQA](https://github.com/openembedded/openembedded-core/blob/wrynose/meta/lib/oeqa/runtime/cases/ptest.py).

[Typowe błędy](21-errors.md)

## Sprawdź się

??? question "Dlaczego przed sprawdzeniem usług nie wywołujemy systemctl start?"

    Ręczny start mógłby ukryć brak zależności przy rozruchu albo wyłączony autostart.

??? question "Dlaczego FIFO odczytuje operator, a nie root?"

    Root mógłby odczytać potok nawet wtedy, gdy uprawnienia blokują dostęp użytkownikowi ekranu.

??? question "Po co podawać stały czas zamiast czekać 15 sekund?"

    Przy stałym czasie możemy sprawdzić ofertę dokładnie na granicy ważności i milisekundę później. Wynik nie zależy wtedy od tego, kiedy system wznowi wykonywanie testu.

---

[Poprzednia](25-updates.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](../index.md)
