# M4. Run both images on ARM64

## Acceptance criteria

Keep the cache paths from lesson 2. Record both Sstate summaries, confirm aarch64 and repeat M3 with the same server. Check live prices, not just the service states.

## Verification

```bash
kas build kas-qemuarm64.yml:kas/trading-screen.yml
kas shell kas-qemuarm64.yml:kas/trading-screen.yml -c "runqemu qemuarm64 trading-screen-image nographic slirp"
```

In QEMU:

```bash
uname -m
systemctl is-active quote-generator udp-listener
ip -4 route get 239.255.0.1
test -p /run/trading/quotes.fifo && su - operator -c quote-screen
poweroff
```

```bash
kas build kas-qemuarm64.yml:kas/trading-standalone.yml
kas shell kas-qemuarm64.yml:kas/trading-standalone.yml -c "runqemu qemuarm64 trading-standalone-image nographic slirp"
```

In QEMU:

```bash
uname -m
systemctl is-active quote-collector
curl -fsS --cacert /etc/quote-lab.pem https://10.0.2.2:8443/quotes
test -p /run/trading/quotes.fifo && su - operator -c quote-screen
poweroff
```

## Code

Solution: [m4-arm64-en](https://github.com/przestaw/yocto-tutorial/tree/m4-arm64-en). Prepare `lab.pem` as in [lesson 11](../03-product/11-https.md) before parsing.

## Check yourself

??? question "Which cache can save native compilation?"

    SSTATE_DIR, if the task signatures match.

??? question "Why does the FIFO still work on read-only root?"

    It lives under the writable /run mount.

??? question "Which option enables group membership?"

    CONFIG_IP_MULTICAST. Routing is a different operation.

---

[Previous](16-arm64.md) · [Module](index.md) · [Course map](../index.md) · [Next](../05-release/index.md)
