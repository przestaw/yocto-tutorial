# M1.01. Where the quotes come from

A buyer bids 100.01 and a seller asks 100.03. The difference between the ask and the bid is the spread: 0.02 here. Before we display it, we'll check that both prices make sense and the quote is still current.

For now, all you need is Linux and Python 3.10 or newer. Clone the repository and check out the code for the first module:

```bash
git clone --branch master https://github.com/przestaw/yocto-tutorial.git
cd yocto-tutorial
git switch --detach m1-first-image
```

The tag `m1-first-image` points to a commit that already includes the parser. With `--detach` you can inspect it without switching to a branch. Run the remaining commands from the checkout root.

Every quote is one ASCII line:

```text
v1,SYMBOL,BID,ASK,UNIX_MS
```

After the format version (`v1`) and instrument symbol (`AAA`, `BBB` or `CCC`), the sender gives the best bid and ask, in that order. All three instruments are fictitious. The last field, `UNIX_MS`, records the quote time in milliseconds since the Unix epoch.

The parser subtracts that timestamp from the current time (`now - stamp`). It rejects quotes from the future and anything older than 15 seconds, or 15,000 milliseconds.

Here's how `meta-przestaw/recipes-trading/quote-screen/files/quotes.py` checks those conditions:

```python
import math
import sys
import time

def now_ms():
    # Keep the clock in milliseconds on both sides of the pipe.
    return time.time_ns() // 1_000_000

def parse(line, now):
    fields = line.removesuffix("\n").split(",")
    if not line.isascii() or len(fields) != 5 or fields[0] != "v1":
        return None
    _, symbol, bid, ask, stamp = fields
    if symbol not in ("AAA", "BBB", "CCC") or not stamp.isdigit():
        return None
    try:
        bid, ask, stamp = float(bid), float(ask), int(stamp)
    except ValueError:
        return None
    if not (math.isfinite(bid) and math.isfinite(ask) and 0 < bid <= ask):
        return None
    if not 0 <= now - stamp <= 15_000:
        return None
    return symbol, bid, ask, stamp

if __name__ == "__main__":
    for line in sys.stdin:
        q = parse(line, now_ms())
        if q is None:
            print("rejected")
        else:
            symbol, bid, ask, stamp = q
            print(f"{symbol} spread={ask - bid:.2f}")
```

Feed the parser two lines on standard input: a quote with the current timestamp and a line that doesn't match the format.

```bash
printf 'v1,AAA,100.01,100.03,%s\nbad line\n' "$(date +%s%3N)" |
  python3 meta-przestaw/recipes-trading/quote-screen/files/quotes.py
```

<!-- OUTPUT: printf ... | python3 meta-przestaw/recipes-trading/quote-screen/files/quotes.py -->

Check that the first line gives a spread of 0.02 and the parser rejects the second. We use floating point for display, not settlement.

Try `NaN` as the bid. Even `0 < bid` alone would reject it because the comparison returns `False`. Now restore the bid and use `inf` as the ask. This time `0 < bid <= ask` is true despite the infinite price. That's why the parser checks both prices with `math.isfinite`.

Finally, keep the prices valid but set the timestamp to zero:

```bash
printf 'v1,AAA,1,2,0\n' | python3 meta-przestaw/recipes-trading/quote-screen/files/quotes.py
```

The parser rejects this quote too: the Unix epoch began well over 15 seconds ago.

In the finished terminal, one of two C++ programs will supply the quotes. The first receives multicast traffic over UDP (User Datagram Protocol), one quote per datagram with no trailing newline. The second fetches quotes over HTTPS, which protects the HTTP connection with TLS (Transport Layer Security).

Both pass quotes to the screen through a named pipe, or FIFO (first in, first out). In the pipe, as in a file, LF marks the end of each record.

The receiver opens the FIFO for writing in nonblocking mode. If you close the screen, no reader is left and `open()` fails at once. The receiver drops that quote and keeps running. When you reopen the screen, you see the next update rather than a backlog of old prices.

```text
trading-screen-image (offline)

  quote-generator --UDP multicast 239.255.0.1:5000--> udp-listener (C++20, systemd)
                                                           |
                                                           v
                                          /run/trading/quotes.fifo
                                                           |
                                                           v
                                          quote-screen (Python parser + terminal screen)

trading-standalone-image (online)

  HTTPS source --libcurl--> quote-collector (C++20, systemd)
                                   |
                                   v
                     /run/trading/quotes.fifo --> quote-screen (same parser)
```

We'll run both feeds ourselves and build both images for `qemux86-64` and `qemuarm64` with Yocto Project 6.0 Wrynose (LTS), BitBake 2.18 and kas. [Lesson M5.04](../05-release/20-buildroot.md) packages the same sources with Buildroot.

## Following the code

Each module has a tag, starting with [m1-first-image](https://github.com/przestaw/yocto-tutorial/tree/m1-first-image). To work through the exercises yourself, create a branch before editing. Commit your changes there and check that `git status --short` prints nothing before switching tags.

Use `git log --reverse --oneline m1-first-image..m2-service` to see how the service was added. Compare any two stages with `git diff m2-service m3-product -- meta-przestaw`.

Once your checkout includes the HTTPS collector recipe, BitBake expects its certificate even if you're building the UDP image. Before running BitBake, issue the certificate as shown in [lesson M3.02](../03-product/11-https.md). Keep the private key outside Git.

## Conventions

- Commands that start with `kas` run on the host in the repository root.
- Commands inside `kas shell ... -c "..."` run in the BitBake environment.
- Commands that start with `#` in a text block run inside the QEMU guest.

![Yocto architecture: layers, recipes, BitBake and image](../img/yocto-architecture.svg)

The parser now runs on the host. Next we'll set up that same machine to build the Linux system for the terminal.

---

[Previous](index.md) · [Course map](../index.md) · [Next](01-host.md)
