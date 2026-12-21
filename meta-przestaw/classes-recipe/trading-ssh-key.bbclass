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
