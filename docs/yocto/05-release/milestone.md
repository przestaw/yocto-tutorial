# M5. Check the release, SBOM and Buildroot port

We'll check that the Yocto release has its own SPDX document and accepts no password. On Buildroot we'll check that fresh quotes reach the screen.

Build the production image with `TRADING_SSH_PUBKEY` from [lesson M5.06](22-production.md) set in the shell. The second command reads the SPDX path from this image's metadata and checks that the file contains valid JSON. If the file is empty or the command fails, find out why before starting QEMU.

```bash
kas build kas.yml:kas/trading-standalone.yml:kas/prod.yml
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c '
  dir=$(bitbake-getvar -r trading-standalone-image --value DEPLOY_DIR_IMAGE) &&
  name=$(bitbake-getvar -r trading-standalone-image --value IMAGE_LINK_NAME) &&
  python3 -m json.tool "$dir/$name.spdx.json" >/dev/null
'
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

Repeat the checks from [lesson M5.06](22-production.md): `operator` logs in over SSH with the key, and no password works on the console or over SSH. If any password attempt succeeds, reject the image. Exit with Ctrl-A, X and boot the first of the four Buildroot images from lesson M5.04.

```bash
br-x86_64-screen/images/start-qemu.sh --serial-only -- -m 1024
```

In QEMU, check both services and start the screen as the operator:

```text
# systemctl is-active quote-generator udp-listener
# su - operator -c quote-screen
```

Read both lines from `systemctl is-active`. Each should say `active`: the command returns status 0 even if only one service is active. Look for changing prices on the screen. Boot the other three images in turn and repeat the checks for each variant from M5.04.

Solution: [m5-release](https://github.com/przestaw/yocto-tutorial/tree/m5-release). Prepare `lab.pem` as in [lesson M3.02](../03-product/11-https.md) before parsing.

## Check yourself

??? question "Which report describes components in SPDX format?"

    The image SBOM describes components in SPDX format. The package manifest lists names, architectures and versions but isn't an SPDX document.

??? question "Why check the console after inspecting IMAGE_FEATURES?"

    Metadata tells you how the image was configured. Only login attempts on the console and over SSH show that the running system accepts no password.

??? question "Why boot the final Buildroot filesystem?"

    Buildroot sets up accounts and file ownership when it creates the image. The `target/` directory alone won't tell you what the operator can access.

---

[Previous](24-reading.md) · [Module](index.md) · [Course map](../index.md) · [Next](25-updates.md)
