# M3. Display quotes from both feeds

## Acceptance criteria

Expect changing AAA, BBB and CCC over multicast and fresh AAA over HTTPS. Start the host server from lesson 11 before the second boot. Exit each screen with Ctrl-C.

## Verification

```bash
kas build kas.yml:kas/trading-screen.yml
kas shell kas.yml:kas/trading-screen.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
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
kas build kas.yml:kas/trading-standalone.yml
kas shell kas.yml:kas/trading-standalone.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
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

Solution: [m3-product-en](https://github.com/przestaw/yocto-tutorial/tree/m3-product-en). Prepare `lab.pem` as in [lesson 11](../03-product/11-https.md) before parsing.

## Check yourself

??? question "Why just one reader?"

    Two readers consume different parts of the same byte stream.

??? question "Where does the private key go?"

    It stays on the host, outside the checkout.

??? question "What should happen if the feed stops?"

    The displayed age increases and old quotes become stale.

---

[Previous](12-images.md) · [Module](index.md) · [Course map](../index.md) · [Next](../04-system/index.md)
