# M5.06. Development and production configuration

In the lab you can log in as root without a password. We'll build a release that accepts no password at all, neither on the serial console nor over SSH. Remote access stays: the `operator` account logs in with an SSH key.

## The operator's key

Generate a key pair on the host, outside the repository. The private key stays on your machine; only the public key goes into the image.

```bash
mkdir -p "$HOME/quote-lab"
ssh-keygen -t ed25519 -f "$HOME/quote-lab/operator_ed25519" -C operator@quote-lab
export TRADING_SSH_PUBKEY="$(cat "$HOME/quote-lab/operator_ed25519.pub")"
```

`ssh-keygen` asks for a passphrase. It protects the file on the host, not the account in the image. Repeat the `export` line in every new shell before building the release.

## Release settings

The release settings are in `kas/prod.yml`:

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

The `env` section tells kas to pass `TRADING_SSH_PUBKEY` from your shell to BitBake. `IMAGE_FEATURES:remove` drops the development shortcuts but keeps `ssh-server-dropbear`. `IMAGE_CLASSES` adds `meta-przestaw/classes-recipe/trading-ssh-key.bbclass` to the image:

```bitbake
# Release images: the operator logs in over SSH with a key, nobody with a password.
# kas/prod.yml passes TRADING_SSH_PUBKEY through from the host shell.
TRADING_SSH_PUBKEY ??= ""

# :append runs this after set_user_group has created the operator account.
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

    # dropbear -s turns off password logins for every account.
    sed -i '/^DROPBEAR_EXTRA_ARGS=/ s/"$/ -s"/' ${IMAGE_ROOTFS}${sysconfdir}/default/dropbear
    grep -q '^DROPBEAR_EXTRA_ARGS=.* -s"$' ${IMAGE_ROOTFS}${sysconfdir}/default/dropbear ||
        bbfatal "Could not turn off password logins in ${sysconfdir}/default/dropbear."
}
```

The function runs late in root filesystem creation, when the `operator` account already exists. It writes the key to `authorized_keys` with the owner and permissions dropbear requires, and adds `-s`. The default `-w` option, which blocks root logins over SSH, stays in place because we removed `allow-root-login`. Without a key, the build stops with an error.

## Check it in QEMU

After the first command, check that the output contains `ssh-server-dropbear` and none of the four removed features. Then build the image and boot it.

```bash
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c "bitbake-getvar -r trading-standalone-image --value IMAGE_FEATURES"
kas build kas.yml:kas/trading-standalone.yml:kas/prod.yml
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

At the serial console, try to log in as `root` and then as `operator`, first with a blank password and then with any other. Every attempt must fail.

With `slirp`, port 2222 on the host leads to SSH in the guest. In a second host terminal:

```bash
ssh_qemu() { ssh -o IdentitiesOnly=yes -o UserKnownHostsFile="$HOME/quote-lab/known_hosts" -p 2222 "$@"; }
ssh_qemu -i "$HOME/quote-lab/operator_ed25519" operator@127.0.0.1 id
ssh_qemu -o PubkeyAuthentication=no operator@127.0.0.1
ssh_qemu -o PubkeyAuthentication=no root@127.0.0.1
ssh_qemu -i "$HOME/quote-lab/operator_ed25519" root@127.0.0.1
```

Confirm the host key with `yes` on the first connection. `id` should show the `operator` account in the `trading` group. The other three attempts must end with `Permission denied (publickey).`

If the server from [lesson M3.02](../03-product/11-https.md) is running, start the screen with `ssh_qemu -t -i "$HOME/quote-lab/operator_ed25519" operator@127.0.0.1 quote-screen`. Stop it with Ctrl-C and exit QEMU with Ctrl-A, X. A rebuilt image gets a new host key, so delete `$HOME/quote-lab/known_hosts` before connecting again.

---

[Previous](21-errors.md) · [Module](index.md) · [Course map](../index.md) · [Next](23-comparison.md)
