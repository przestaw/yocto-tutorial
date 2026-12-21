# M5. Check the release, SBOM and Buildroot port

## Acceptance criteria

Root login must fail on the Yocto console. Match a nonempty SPDX document to this build, then check changing prices on Buildroot. Repeat the other three Buildroot boots from lesson 20.

## Verification

```bash
kas build kas.yml:kas/trading-standalone.yml:kas/prod.yml
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c '
  dir=$(bitbake-getvar -r trading-standalone-image --value DEPLOY_DIR_IMAGE) &&
  name=$(bitbake-getvar -r trading-standalone-image --value IMAGE_LINK_NAME) &&
  python3 -m json.tool "$dir/$name.spdx.json" >/dev/null
'
kas shell kas.yml:kas/trading-standalone.yml:kas/prod.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

Try `root` with a blank password. Exit with Ctrl-A, X. Then boot the Buildroot image from lesson 20.

```bash
br-x86_64-screen/images/start-qemu.sh --serial-only -- -m 1024
```

In QEMU:

```bash
systemctl is-active quote-generator udp-listener
su - operator -c quote-screen
```

## Code

Solution: [m5-release-en](https://github.com/przestaw/yocto-tutorial/tree/m5-release-en). Prepare `lab.pem` as in [lesson 11](../03-product/11-https.md) before parsing.

## Check yourself

??? question "Which report describes components in SPDX format?"

    The image SBOM, not the package manifest.

??? question "Why check the console after inspecting IMAGE_FEATURES?"

    Metadata alone cannot show whether a login succeeds.

??? question "Why boot the final Buildroot filesystem?"

    Account and ownership changes are applied when the image is created.

---

[Previous](24-reading.md) · [Module](index.md) · [Course map](../index.md) · [Next](25-updates.md)
