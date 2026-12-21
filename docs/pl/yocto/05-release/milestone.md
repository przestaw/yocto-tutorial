# M5. Sprawdź wydanie, SBOM i wersję Buildroot

## Co powinno działać

Konsola Yocto ma odmówić logowania na konto root. Dopasuj niepusty dokument SPDX do tego buildu i sprawdź zmiany cen w Buildroocie. Powtórz pozostałe trzy rozruchy z lekcji 20.

## Sprawdzenie

```bash
kas build kas.yml:kas/trading-standalone.yml:kas/prod.yml
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c '
  dir=$(bitbake-getvar -r trading-standalone-image --value DEPLOY_DIR_IMAGE) &&
  name=$(bitbake-getvar -r trading-standalone-image --value IMAGE_LINK_NAME) &&
  python3 -m json.tool "$dir/$name.spdx.json" >/dev/null
'
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

Spróbuj zalogować się jako `root` bez hasła. Wyjdź przez Ctrl-A, X. Następnie uruchom obraz Buildroota z lekcji 20.

```bash
br-x86_64-screen/images/start-qemu.sh --serial-only -- -m 1024
```

W QEMU:

```bash
systemctl is-active quote-generator udp-listener
su - operator -c quote-screen
```

## Kod

Rozwiązanie: [m5-release-pl](https://github.com/przestaw/yocto-tutorial/tree/m5-release-pl). Przed parsowaniem przygotuj `lab.pem` jak w [lekcji 11](../03-product/11-https.md).

## Sprawdź się

??? question "Który raport opisuje komponenty w formacie SPDX?"

    SBOM obrazu, nie manifest pakietów.

??? question "Po co sprawdzać konsolę po odczycie IMAGE_FEATURES?"

    Same metadane nie potwierdzają odmowy logowania.

??? question "Po co uruchamiać końcowy obraz Buildroota?"

    Konta i właściciele plików są ustawiani przy tworzeniu obrazu.

---

[Poprzednia](24-reading.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](25-updates.md)
