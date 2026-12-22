# M2.06. Usługi bez roota

Odbiornik nie potrzebuje uprawnień roota do przetwarzania danych z sieci. Sprawdzimy, czy rzeczywiście działa na osobnym koncie. Zobaczymy też, czym konto usługi różni się od konta, na które loguje się operator.

## Użytkownik systemowy z receptury (klasa `useradd`)

Konto odbiornika ma powstać przy instalacji pakietu, więc opisujemy je w recepturze programu:

```bitbake
inherit useradd

USERADD_PACKAGES = "${PN}"
USERADD_PARAM:${PN} = "--system --no-create-home --shell /sbin/nologin --user-group udp-listener"
```

Zanim usługa wystartuje, w obrazie są już użytkownik i grupa `udp-listener`. Ustawienia `User=` i `Group=` w unicie wskazują systemd, z czyimi uprawnieniami uruchomić program.

## Użytkownik do logowania z obrazu (klasa `extrausers`)

Konto do logowania nie jest związane z pakietem odbiornika. Dlatego to receptura obrazu `przestaw-image.bb` tworzy użytkownika `operator`:

```bitbake
inherit core-image extrausers

EXTRA_USERS_PARAMS = " \
    useradd -m -g users -s /bin/sh operator; \
"
```

Hasło użytkownika `operator` jest domyślnie zablokowane. W komentarzu w recepturze obrazu znajdziesz przykład ustawienia skrótu hasła za pomocą `usermod -p`.

Grupa `operator` już istnieje w systemie. Żeby nie tworzyć kolejnej grupy o tej samej nazwie, opcją `-g users` wskazujemy istniejącą grupę podstawową.

## Użytkownik dynamiczny z systemd

Usługa nie zawsze potrzebuje stałego konta. W lekcjach M3.01 i M3.02 ustawimy w unitach `DynamicUser=yes`. Wtedy systemd przydzieli identyfikator użytkownika przy uruchomieniu usługi i zwolni go po jej zatrzymaniu. Nie musimy więc tworzyć konta w recepturze.

Przy `DynamicUser=yes` większość systemu plików jest dla usługi tylko do odczytu. Za pomocą `ReadWritePaths=` możemy zezwolić jej na zapis pod wybranymi ścieżkami.

## Wspólna grupa dla FIFO

W następnym module kilka kont będzie potrzebowało dostępu do tego samego potoku nazwanego. FIFO z [lekcji M3.01](../03-product/10-fifo.md) należy do grupy `trading`. Usługi zapisujące do potoku dołączamy do tej grupy przez `SupplementaryGroups=trading`, a konto `operator` przez `EXTRA_USERS_PARAMS`.

Uprawnienia katalogu `0750` pozwalają członkom grupy wejść do niego, ale nie podmienić potoku. Sam potok ma uprawnienia `0660`, więc **każdy** członek grupy może z niego czytać i do niego pisać, również `operator`. Taki układ zakłada, że ufamy operatorowi.

Wróć do obrazu `przestaw-image` z M2 i sprawdź w QEMU oba konta:

```text
# id udp-listener
# id operator
```

<!-- OUTPUT: id udp-listener; id operator (guest) -->

Pierwsze polecenie pokaże identyfikator i grupy użytkownika `udp-listener`, a drugie te same dane dla operatora. Samo istnienie konta `udp-listener` nie dowodzi jeszcze, że proces działa na tym koncie, a nie jako `root`.

Porównaj więc w QEMU identyfikator użytkownika (UID) procesu z UID konta usługi:

```text
# pid=$(systemctl show -p MainPID --value udp-listener) && test "$pid" -gt 0 && grep '^Uid:' "/proc/$pid/status" && id -u udp-listener
```

Druga liczba w wierszu z danymi procesu to efektywny UID. Powinna być różna od zera i zgadzać się z wynikiem ostatniego polecenia. W zadaniu końcowym powtórzysz tę kontrolę zaraz po rozruchu.

**Buildroot (pomiń w Yocto)**

Konta usług definiujemy w pakietach za pomocą `<PKG>_USERS`, jak w [lekcji M2.02](../02-service/05-receiver.md). Konta do logowania opisuje plik `buildroot-external/board/przestaw/users_table.txt`:

```text
operator -1 operator -1 * /home/operator /bin/sh - Operator account
```

`BR2_ROOTFS_USERS_TABLES` wskazuje ten plik.

---

[Poprzednia](08-packages.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](milestone.md)
