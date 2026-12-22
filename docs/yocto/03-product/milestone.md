# M3. Display quotes from both feeds

Boot the two images in turn and compare what the operator sees. If you're using [m3-product](https://github.com/przestaw/yocto-tutorial/tree/m3-product), prepare `lab.pem` as in [lesson M3.02](../03-product/11-https.md) before BitBake parses the recipes.

On the host, build and boot the image with the generator and UDP receiver:

```bash
kas build kas.yml:kas/trading-screen.yml
kas shell kas.yml:kas/trading-screen.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

In QEMU, check the architecture, both services and the multicast route. If the pipe exists, start the screen as the operator. Look for changing prices for `AAA`, `BBB` and `CCC`. Exit with Ctrl-C and shut down the guest:

```text
# uname -m
# systemctl is-active quote-generator udp-listener
# ip -4 route get 239.255.0.1
# test -p /run/trading/quotes.fifo && su - operator -c quote-screen
# poweroff
```

Start the M3.02 server on the host if necessary. Now build and boot the HTTPS image:

```bash
kas build kas.yml:kas/trading-standalone.yml
kas shell kas.yml:kas/trading-standalone.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

In QEMU, check the collector and fetch a quote directly from the server. Compare it with the operator's screen. Only `AAA` should appear. Prices stay constant but fresh timestamps keep the quote current. Exit with Ctrl-C and shut down the guest:

```text
# uname -m
# systemctl is-active quote-collector
# curl -fsS --cacert /etc/quote-lab.pem https://10.0.2.2:8443/quotes
# test -p /run/trading/quotes.fifo && su - operator -c quote-screen
# poweroff
```

## Check yourself

??? question "Why just one reader?"

    Two readers split the same byte stream, so neither can count on receiving every quote.

??? question "Where does the private key go?"

    The server needs the private key, so it stays on the host outside the checkout. The collector image gets only the public certificate.

??? question "What should happen if the feed stops?"

    The screen keeps redrawing the table even without new quotes. The displayed age increases, and once it exceeds 15 seconds the row shows `STALE`.

Both variants now run on x86-64. Next we'll customize the system and run the same applications on ARM64.

---

[Previous](12-images.md) · [Module](index.md) · [Course map](../index.md) · [Next](../04-system/index.md)
