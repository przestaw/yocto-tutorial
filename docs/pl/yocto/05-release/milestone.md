# M5. Sprawdź wydanie, SBOM i wersję Buildroot

Na koniec sprawdzimy, czy wydanie z Yocto ma własny dokument SPDX i czy nie przyjmuje żadnego hasła. W obrazach z Buildroota sprawdzimy, czy na ekran docierają nowe notowania.

Zbuduj obraz produkcyjny, mając w powłoce `TRADING_SSH_PUBKEY` z [lekcji M5.06](22-production.md). Drugie polecenie odczytuje z metadanych ścieżkę do dokumentu SPDX dla tego obrazu i sprawdza, czy plik zawiera poprawny JSON. Jeśli plik jest pusty lub polecenie zgłasza błąd, wyjaśnij przyczynę przed uruchomieniem QEMU.

```bash
kas build kas.yml:kas/trading-standalone.yml:kas/prod.yml
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c '
  dir=$(bitbake-getvar -r trading-standalone-image --value DEPLOY_DIR_IMAGE) &&
  name=$(bitbake-getvar -r trading-standalone-image --value IMAGE_LINK_NAME) &&
  python3 -m json.tool "$dir/$name.spdx.json" >/dev/null
'
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

Powtórz próby z [lekcji M5.06](22-production.md): `operator` loguje się przez SSH kluczem, a żadne hasło nie działa ani na konsoli, ani przez SSH. Jeśli któraś próba z hasłem się uda, obraz nie nadaje się do wydania. Wyjdź z QEMU przez Ctrl-A, X i uruchom pierwszy z czterech obrazów Buildroota z lekcji M5.04.

```bash
br-x86_64-screen/images/start-qemu.sh --serial-only -- -m 1024
```

W QEMU sprawdź stan obu usług i uruchom ekran z konta operatora:

```text
# systemctl is-active quote-generator udp-listener
# su - operator -c quote-screen
```

Sprawdź oba wiersze wyniku `systemctl is-active`. W każdym powinno być `active`, bo do zwrócenia kodu 0 wystarczy jedna aktywna usługa. Na ekranie powinny się zmieniać ceny. Uruchom też pozostałe trzy obrazy i powtórz próby odpowiednie dla każdego wariantu z lekcji M5.04.

Rozwiązanie: [m5-release](https://github.com/przestaw/yocto-tutorial/tree/m5-release). Jeśli korzystasz z tej wersji, przed parsowaniem przygotuj `lab.pem` jak w [lekcji M3.02](../03-product/11-https.md).

## Sprawdź się

??? question "Który raport opisuje komponenty w formacie SPDX?"

    To SBOM obrazu. Manifest pakietów podaje ich nazwy, architektury i wersje, ale nie jest dokumentem SPDX.

??? question "Po co sprawdzać konsolę po odczycie IMAGE_FEATURES?"

    Metadane pokazują konfigurację obrazu. Dopiero próby na konsoli i przez SSH potwierdzą, że uruchomiony system nie przyjmuje haseł.

??? question "Po co uruchamiać końcowy obraz Buildroota?"

    Buildroot konfiguruje konta i ustawia właścicieli plików dopiero przy tworzeniu obrazu. Dlatego z samego katalogu `target/` nie odczytasz uprawnień operatora.

---

[Poprzednia](24-reading.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](25-updates.md)
