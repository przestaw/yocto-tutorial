# M4.01. Opcja: system plików root tylko do odczytu

Jeśli w trakcie zapisu zabraknie zasilania, główny system plików może ulec uszkodzeniu. Zamontujemy więc `/` tylko do odczytu i sprawdzimy, czy odbiornik nadal może przekazywać notowania przez potok FIFO.

Zapisz dotychczasową pracę na gałęzi ćwiczeniowej i zachowaj certyfikat z lekcji M3.02. Utwórz nową gałąź z tagu `m4-arm64`, który zawiera już zmiany w systemie i konfigurację ARM64:

```bash
git status --short
git switch -c lab-m4 m4-arm64
```

Za montowanie `/` tylko do odczytu odpowiada opcja obrazu `read-only-rootfs`. W recepturze `przestaw-image.bb` widzieliśmy ją w komentarzu:

```bitbake
# Odkomentuj, aby zamontować główny system plików tylko do odczytu.
# IMAGE_FEATURES += "read-only-rootfs"
```

Przy pierwszym rozruchu nie będzie już można zapisać zmian w `/`. Dlatego, jak wyjaśnia Security Manual, wszystkie skrypty poinstalacyjne muszą się wykonać podczas budowania obrazu. Konta też skonfiguruj przed rozruchem.

Oba obrazy produktu korzystają z `trading-common.inc`, a nie z `przestaw-image.bb`. Nie zmieniaj żadnego z tych plików. Na czas ćwiczenia użyj gotowej nakładki kas `kas/read-only.yml`:

```yaml
header:
  version: 14

local_conf_header:
  read-only: |
    EXTRA_IMAGE_FEATURES += "read-only-rootfs"
```

Dołącz go do konfiguracji kas, zbuduj obraz i uruchom go w QEMU:

```bash
kas build kas.yml:kas/trading-screen.yml:kas/read-only.yml
kas shell kas.yml:kas/trading-screen.yml:kas/read-only.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

W konsoli szeregowej systemu gościa sprawdź, jak system zamontował `/`, spróbuj utworzyć plik i odszukaj potok:

```text
# grep ' / ' /proc/mounts
# touch /test-file
# ls -l /run/trading/
```

<!-- OUTPUT: grep ' / ' /proc/mounts; touch /test-file; ls -l /run/trading/ (guest) -->

W opcjach montowania `/` powinno być `ro`, a `touch` powinien zgłosić błąd, bo system plików jest tylko do odczytu. Mimo to na liście zobaczysz potok FIFO.

System montuje `/run` i `/var/volatile` osobno jako `tmpfs`, więc nadal można tam pisać. Nasze programy zapisują dane tylko w `/run/trading`. Uruchom `quote-screen` przez `su` tak jak w M3. Notowania powinny się pojawić jak wcześniej.

W następnej lekcji zmienimy komunikat logowania już podczas budowania obrazu.

**Buildroot (pomiń w Yocto)**

Wyłącz `BR2_TARGET_GENERIC_REMOUNT_ROOTFS_RW`. Główny system plików zostaje wtedy tylko do odczytu po rozruchu.

---

[Poprzednia](../03-product/milestone.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](14-append.md)
