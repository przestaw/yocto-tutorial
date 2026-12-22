# M4. Run both images on ARM64

Check whether both screens behave on ARM64 as they did in M3. An active service doesn't tell you whether fresh quotes are getting through.

Keep the cache paths from lesson M1.03 and record the sstate summary for each build. Start with UDP:

```bash
kas build kas-qemuarm64.yml:kas/trading-screen.yml
kas shell kas-qemuarm64.yml:kas/trading-screen.yml -c "runqemu qemuarm64 trading-screen-image nographic slirp"
```

In QEMU, check that `uname -m` reports `aarch64`, both services are active and there's a multicast route. Look for changing prices for `AAA`, `BBB` and `CCC`. Exit with Ctrl-C and shut down the guest:

```text
# uname -m
# systemctl is-active quote-generator udp-listener
# ip -4 route get 239.255.0.1
# test -p /run/trading/quotes.fifo && su - operator -c quote-screen
# poweroff
```

Make sure the same HTTPS server as in M3 is running on the host. Build and boot the second image:

```bash
kas build kas-qemuarm64.yml:kas/trading-standalone.yml
kas shell kas-qemuarm64.yml:kas/trading-standalone.yml -c "runqemu qemuarm64 trading-standalone-image nographic slirp"
```

Confirm `aarch64` again in QEMU. Check that the collector is active and `curl` retrieves a quote. This time the price of `AAA` stays constant but the timestamp should change. Exit with Ctrl-C before shutting down:

```text
# uname -m
# systemctl is-active quote-collector
# curl -fsS --cacert /etc/quote-lab.pem https://10.0.2.2:8443/quotes
# test -p /run/trading/quotes.fifo && su - operator -c quote-screen
# poweroff
```

Solution: [m4-arm64](https://github.com/przestaw/yocto-tutorial/tree/m4-arm64). Prepare `lab.pem` as in [lesson M3.02](../03-product/11-https.md) before parsing.

## Check yourself

??? question "Which cache can save native compilation?"

    If task signatures match, BitBake can restore host tools from the shared state cache in `SSTATE_DIR` rather than compile them again.

??? question "Why does the FIFO still work on read-only root?"

    The FIFO lives under `/run`, which the system mounts separately as a writable `tmpfs`.

??? question "Which kernel option lets the receiver join a multicast group?"

    `CONFIG_IP_MULTICAST` lets the receiver join the group. It doesn't forward packets between interfaces, so it doesn't need multicast routing.

Both variants now run on ARM64. In M5 we'll test an application change and check what ships in a release.

---

[Previous](16-arm64.md) · [Module](index.md) · [Course map](../index.md) · [Next](../05-release/index.md)
