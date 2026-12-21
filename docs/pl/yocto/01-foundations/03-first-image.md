# 3. Pierwszy obraz: `core-image-minimal` i `runqemu`

**Cel:** Uruchomisz obraz referencyjny na x86-64.

**Czas:** [pierwszy rozruch](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [2. Cache pobrań i cache stanu współdzielonego](02-caches.md)

## Kroki

Zanim dodasz własny kod, sprawdź, czy host, repozytoria i cache działają.

`core-image-minimal` to obraz referencyjny z OpenEmbedded-Core (OE-Core).
Zawiera powłokę i system bazowy.

Zbuduj go z tym samym plikiem kas i innym celem:

```bash
kas build --target core-image-minimal kas.yml
```

<!-- OUTPUT: kas build --target core-image-minimal kas.yml (last lines) -->

Build kończy się bez linii `ERROR:`.
Pliki obrazu są w `build/tmp/deploy/images/qemux86-64/`.

```bash
ls build/tmp/deploy/images/qemux86-64/ | grep core-image-minimal
```

<!-- OUTPUT: ls build/tmp/deploy/images/qemux86-64/ | grep core-image-minimal -->

Uruchom obraz w QEMU bez okna graficznego:

```bash
kas shell kas.yml -c "runqemu qemux86-64 core-image-minimal nographic slirp"
```

- `nographic` kieruje konsolę do bieżącego terminala.
- `slirp` włącza sieć w trybie użytkownika. Nie wymaga uprawnień roota na hoście.

Gość wypisuje znak zachęty `login:`. Zaloguj się jako `root`.
Blok `dev-login` w `kas.yml` włącza puste hasło roota dla QEMU.

```text
# uname -a
# cat /etc/os-release
```

<!-- OUTPUT: uname -a; cat /etc/os-release (guest) -->

## Sprawdzenie

W QEMU:

```bash
uname -m
```

Architektura gościa to x86_64.

Aby zatrzymać QEMU, naciśnij `Ctrl-A`, a potem `X`.

## Pułapki

Sprawdzaj w QEMU, nie na hoście. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](02-caches.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](milestone.md)
