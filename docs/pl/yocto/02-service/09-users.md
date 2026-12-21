# 9. Usługi bez roota

**Cel:** Sprawdzisz tożsamość działającego odbiornika.

**Czas:** [kontrola UID](../index.md#pomiar-czasu) · bez budowania

**Wymaga:** [8. Zależności, `PACKAGECONFIG`, pakiety `-dev` i `-dbg`](08-packages.md)

## Kroki

Usługa czyta dane z sieci. Gdy działa jako root, błąd w niej odsłania cały system.
Obraz potrzebuje też konta, na które człowiek loguje się bez roota.

Repozytorium tworzy użytkowników na dwa sposoby.

### Użytkownik systemowy z receptury (klasa `useradd`)

```bitbake
inherit useradd

USERADD_PACKAGES = "${PN}"
USERADD_PARAM:${PN} = "--system --no-create-home --shell /sbin/nologin --user-group udp-listener"
```

Użytkownik i grupa `udp-listener` istnieją w obrazie, zanim usługa wystartuje.
Unit uruchamia program jako ten użytkownik przez `User=` i `Group=`.

### Użytkownik do logowania z obrazu (klasa `extrausers`)

`przestaw-image.bb` tworzy użytkownika `operator`:

```bitbake
inherit core-image extrausers

EXTRA_USERS_PARAMS = " \
    useradd -m -g users -s /bin/sh operator; \
"
```

Hasło użytkownika `operator` jest zablokowane.
Komentarz w recepturze obrazu pokazuje, jak ustawić skrót hasła przez `usermod -p`.

Grupa `operator` już istnieje w systemie. Opcja `-g users` wybiera grupę podstawową zamiast tworzyć grupę o nazwie konta.

### Użytkownik dynamiczny z systemd

Nowe usługi z rozdziałów 10 i 11 używają `DynamicUser=yes`.
systemd przydziela identyfikator użytkownika przy starcie usługi i zwalnia go po jej zatrzymaniu.
Żadna receptura nie musi tworzyć tego użytkownika.
`DynamicUser=yes` montuje też większość systemu plików w trybie tylko do odczytu dla tej usługi.
`ReadWritePaths=` ponownie otwiera wybrane ścieżki do zapisu.

### Wspólna grupa dla FIFO

FIFO z [lekcji 10](../03-product/10-fifo.md) należy do grupy `trading`.
Usługi zapisujące dołączają do niej przez `SupplementaryGroups=trading`.
`operator` dołącza przez `EXTRA_USERS_PARAMS`.

Tryb `0750` pozwala grupie wejść do katalogu, ale nie podmienić potoku. Przy `0660` **każdy** członek grupy może czytać i pisać, również `operator`. Ten układ zakłada zaufanego operatora.

Sprawdź użytkowników w działającym `przestaw-image`:

```text
# id udp-listener
# id operator
```

<!-- OUTPUT: id udp-listener; id operator (guest) -->

`udp-listener` działa jako użytkownik `udp-listener`, a nie jako `root`.

**Dla porównania: Buildroot (pomiń w Yocto).**
Pakiety tworzą użytkowników w `<PKG>_USERS`, jak w [lekcji 5](../02-service/05-receiver.md).
Konta do logowania płyta dodaje w tabeli użytkowników `buildroot-external/board/przestaw/users_table.txt`:

```text
operator -1 operator -1 * /home/operator /bin/sh - Operator account
```

`BR2_ROOTFS_USERS_TABLES` wskazuje ten plik.

## Sprawdzenie

W QEMU:

```bash
pid=$(systemctl show -p MainPID --value udp-listener) && test "$pid" -gt 0 && grep '^Uid:' "/proc/$pid/status" && id -u udp-listener
```

Efektywny UID (druga liczba) odpowiada kontu usługi i nie jest zerem.

## Pułapki

Samo User= nie tworzy konta. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](08-packages.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](milestone.md)
