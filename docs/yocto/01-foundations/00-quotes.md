# 0. Where the quotes come from

**Goal:** Parse a quote and reject stale data.

**Time:** [parser trial](../index.md#timing) · no build

**Requires:** [Course requirements](../index.md)

## Steps

A buyer offers 100.01. A seller wants 100.03. How wide is the spread, and when did we last hear from either of them? Start with one line on standard input. All you need for now is Linux and Python 3.10 or newer.

```bash
git clone --branch course_en https://github.com/przestaw/yocto-tutorial.git
cd yocto-tutorial
git switch --detach m1-first-image-en
```

Run commands from the checkout root. The parser below is already in the first snapshot. Read it, then try the two inputs.

Every quote is one ASCII line:

```text
v1,SYMBOL,BID,ASK,UNIX_MS
```

`v1` is the format version. `UNIX_MS` is the quote time in milliseconds since the Unix epoch.

The sender supplies the best bid and ask, in that order. We use three fictitious instruments. A datagram holds one record without a newline. In a file or named pipe, LF ends each record.

`meta-przestaw/recipes-trading/quote-screen/files/quotes.py`:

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

```bash
printf 'v1,AAA,100.01,100.03,%s\nbad line\n' "$(date +%s%3N)" |
  python3 meta-przestaw/recipes-trading/quote-screen/files/quotes.py
```

<!-- OUTPUT: printf ... | python3 meta-przestaw/recipes-trading/quote-screen/files/quotes.py -->

Check the subtraction: the spread should be 0.02. The second line should be rejected. Try `NaN` instead of the bid. Comparing it with zero alone would miss the error. These floats are for display, not settlement.

Close the terminal. Should the receiver stop? If it kept every quote until you came back, you would spend the first few seconds watching yesterday’s prices. Instead, we drop records while nobody is reading. The next update is enough.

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

UDP is the User Datagram Protocol.
A FIFO (first in, first out) is a named pipe in the file system.
HTTPS is HTTP over TLS (Transport Layer Security).

We will build both images for `qemux86-64` and `qemuarm64` with Yocto Project 6.0 Wrynose (LTS), BitBake 2.18 and kas. Both feeds are under our control. [Lesson 20](../05-release/20-buildroot.md) packages the same sources with Buildroot.

### Following the code

Start at [m1-first-image-en](https://github.com/przestaw/yocto-tutorial/tree/m1-first-image-en). For each module you can inspect the finished files or make your own changes on a new branch. Before switching tags, save your edits on that branch and check that `git status --short` is empty. Never overwrite an exercise to get to the next lesson.

Use `git log --reverse --oneline m1-first-image-en..m2-service-en` to see how the service was added. Compare any two stages with `git diff m2-service-en m3-product-en -- meta-przestaw`.

From M3 on, issue your own certificate as shown in [lesson 11](../03-product/11-https.md) before running BitBake. Keep the private key outside Git.

### Conventions

- Commands that start with `kas` run on the host in the repository root.
- Commands inside `kas shell ... -c "..."` run in the BitBake environment.
- Commands that start with `#` in a text block run inside the QEMU guest.

![Yocto architecture: layers, recipes, BitBake and image](../img/yocto-architecture.svg)

## Check

```bash
printf 'v1,AAA,1,2,0\n' | python3 meta-przestaw/recipes-trading/quote-screen/files/quotes.py
```

The parser rejects the expired timestamp.

## Pitfalls

Use milliseconds, not seconds. [Common errors](../05-release/21-errors.md).

---

[Previous](index.md) · [Module](index.md) · [Course map](../index.md) · [Next](01-host.md)
