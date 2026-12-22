# M5.06. Konfiguracja deweloperska i produkcyjna

W laboratorium możesz zalogować się jako root bez hasła. Przygotujemy wydanie, które nie przyjmie żadnego hasła, ani na konsoli szeregowej, ani przez SSH. Zdalny dostęp zostaje: konto `operator` zaloguje się kluczem SSH.

## Klucz operatora

Parę kluczy wygeneruj na hoście, poza repozytorium. Klucz prywatny zostaje na twoim komputerze, a do obrazu trafi tylko publiczny.

```bash
mkdir -p "$HOME/quote-lab"
ssh-keygen -t ed25519 -f "$HOME/quote-lab/operator_ed25519" -C operator@quote-lab
export TRADING_SSH_PUBKEY="$(cat "$HOME/quote-lab/operator_ed25519.pub")"
```

`ssh-keygen` zapyta o hasło do klucza. Chroni ono plik na hoście, a nie konto w obrazie. Przed budowaniem wydania w każdej nowej powłoce powtórz linię z `export`.

## Ustawienia wydania

Ustawienia wydania są w pliku `kas/prod.yml`:

```yaml
header:
  version: 14

env:
  TRADING_SSH_PUBKEY: null

local_conf_header:
  production: |
    IMAGE_FEATURES:remove = "allow-empty-password empty-root-password allow-root-login serial-autologin-root"
    IMAGE_CLASSES += "trading-ssh-key"
    EXTRA_USERS_PARAMS:append:pn-trading-standalone-image = " usermod -L root; "
```

Sekcja `env` każe kas przekazać `TRADING_SSH_PUBKEY` z twojej powłoki do BitBake. `IMAGE_FEATURES:remove` usuwa ułatwienia deweloperskie, ale `ssh-server-dropbear` zostaje. `IMAGE_CLASSES` dołącza do obrazu klasę `meta-przestaw/classes-recipe/trading-ssh-key.bbclass`:

```bitbake
# Obraz wydania: operator loguje się przez SSH kluczem, hasłem nie loguje się nikt.
# kas/prod.yml przekazuje TRADING_SSH_PUBKEY z powłoki hosta.
TRADING_SSH_PUBKEY ??= ""

# :append uruchamia funkcję po set_user_group, które tworzy konto operator.
ROOTFS_POSTPROCESS_COMMAND:append = " trading_ssh_key_only"

trading_ssh_key_only () {
    if [ -z "${TRADING_SSH_PUBKEY}" ]; then
        bbfatal "TRADING_SSH_PUBKEY is empty. Export the operator's public key before building a release image."
    fi

    ssh_dir=${IMAGE_ROOTFS}/home/operator/.ssh
    install -d -m 0700 $ssh_dir
    echo "${TRADING_SSH_PUBKEY}" > $ssh_dir/authorized_keys
    chmod 0600 $ssh_dir/authorized_keys
    chown -R $(awk -F: '$1 == "operator" { print $3 ":" $4 }' ${IMAGE_ROOTFS}${sysconfdir}/passwd) $ssh_dir

    # dropbear -s wyłącza logowanie hasłem dla wszystkich kont.
    sed -i '/^DROPBEAR_EXTRA_ARGS=/ s/"$/ -s"/' ${IMAGE_ROOTFS}${sysconfdir}/default/dropbear
    grep -q '^DROPBEAR_EXTRA_ARGS=.* -s"$' ${IMAGE_ROOTFS}${sysconfdir}/default/dropbear ||
        bbfatal "Could not turn off password logins in ${sysconfdir}/default/dropbear."
}
```

Funkcja działa pod koniec tworzenia systemu plików, gdy konto `operator` już istnieje. Zapisuje klucz w `authorized_keys` z właścicielem i prawami, których wymaga dropbear, i dodaje opcję `-s`. Domyślna opcja `-w`, która blokuje logowanie roota przez SSH, zostaje, bo usunęliśmy `allow-root-login`. Bez klucza budowanie przerwie się błędem.

## Sprawdź w QEMU

Po pierwszym poleceniu sprawdź, czy w wyniku jest `ssh-server-dropbear` i nie ma czterech usuniętych funkcji. Potem zbuduj obraz i uruchom go.

```bash
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c "bitbake-getvar -r trading-standalone-image --value IMAGE_FEATURES"
kas build kas.yml:kas/trading-standalone.yml:kas/prod.yml
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

Na konsoli szeregowej spróbuj zalogować się jako `root`, a potem jako `operator`, z pustym i z dowolnym hasłem. Żadna próba nie może się udać.

Przy `slirp` port 2222 na hoście prowadzi do SSH w gościu. W drugim terminalu hosta:

```bash
ssh_qemu() { ssh -o IdentitiesOnly=yes -o UserKnownHostsFile="$HOME/quote-lab/known_hosts" -p 2222 "$@"; }
ssh_qemu -i "$HOME/quote-lab/operator_ed25519" operator@127.0.0.1 id
ssh_qemu -o PubkeyAuthentication=no operator@127.0.0.1
ssh_qemu -o PubkeyAuthentication=no root@127.0.0.1
ssh_qemu -i "$HOME/quote-lab/operator_ed25519" root@127.0.0.1
```

Przy pierwszym połączeniu potwierdź klucz hosta, wpisując `yes`. Polecenie `id` powinno pokazać konto `operator` w grupie `trading`. Trzy pozostałe próby muszą się skończyć komunikatem `Permission denied (publickey).`

Ekran uruchomisz przez `ssh_qemu -t -i "$HOME/quote-lab/operator_ed25519" operator@127.0.0.1 quote-screen`, o ile działa serwer z [lekcji M3.02](../03-product/11-https.md). Zakończ go Ctrl-C, a QEMU przez Ctrl-A, X. Po ponownym zbudowaniu obraz dostanie nowy klucz hosta, więc przed następnym połączeniem usuń `$HOME/quote-lab/known_hosts`.

---

[Poprzednia](21-errors.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](23-comparison.md)
