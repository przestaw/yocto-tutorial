# 13. Opcja: system plików root tylko do odczytu

**Cel:** Zachowasz działający potok przy katalogu głównym tylko do odczytu.

**Czas:** [kontrola montowania](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [M3](../03-product/milestone.md)

## Kroki

Najpierw zapisz pracę na gałęzi ćwiczeniowej. M4 zawiera zmiany w systemie i konfigurację ARM64. Zachowaj certyfikat z lekcji 11.

```bash
git status --short
git switch -c lab-m4 m4-arm64-pl
```

Urządzenie, które straci zasilanie w trakcie zapisu, może uszkodzić główny system plików.
Główny system plików tylko do odczytu usuwa to ryzyko dla `/`.

Funkcja obrazu `read-only-rootfs` montuje `/` tylko do odczytu.
`przestaw-image.bb` zawiera tę linię jako komentarz:

```bitbake
# Odkomentuj, aby zamontować główny system plików tylko do odczytu.
# IMAGE_FEATURES += "read-only-rootfs"
```

Security Manual podaje, że każdy skrypt poinstalacyjny musi wtedy działać w czasie budowania, a nie przy pierwszym rozruchu.
Dane czasu działania trafiają do montowań `tmpfs`, takich jak `/run` i `/var/volatile`.
Produkt zapisuje tylko do `/run/trading`, który jest `tmpfs`.

Włącz funkcję na jeden build w osobnym pliku kas `kas/read-only.yml`:

```yaml
header:
  version: 14

local_conf_header:
  read-only: |
    EXTRA_IMAGE_FEATURES += "read-only-rootfs"
```

```bash
kas build kas.yml:kas/trading-screen.yml:kas/read-only.yml
kas shell kas.yml:kas/trading-screen.yml:kas/read-only.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

W gościu:

```text
# grep ' / ' /proc/mounts
# touch /test-file
# ls -l /run/trading/
```

<!-- OUTPUT: grep ' / ' /proc/mounts; touch /test-file; ls -l /run/trading/ (guest) -->

W opcjach montowania `/` szukaj `ro`.
`touch` kończy się błędem systemu plików tylko do odczytu.
FIFO istnieje, a `quote-screen` działa jak wcześniej.

Użyj konsoli szeregowej i `su`. Przy systemie tylko do odczytu skonfiguruj konta przed rozruchem.

**Dla porównania: Buildroot (pomiń w Yocto).**
Wyłącz `BR2_TARGET_GENERIC_REMOUNT_ROOTFS_RW`. Główny system plików zostaje wtedy tylko do odczytu po rozruchu.

## Sprawdzenie

W QEMU:

```bash
grep ' / ' /proc/mounts && test -p /run/trading/quotes.fifo
```

Opcje montowania zawierają ro, a potok istnieje.

## Pułapki

Skrypt poinstalacyjny nie może zakładać zapisu przy pierwszym starcie. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](../03-product/milestone.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](14-append.md)
