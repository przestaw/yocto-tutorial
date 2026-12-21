# 10. Exercise: generator, FIFO, parser and screen

**Goal:** Send multicast quotes through a FIFO to the screen.

**Time:** [three host terminals](../index.md#timing) · time the build separately

**Requires:** [M2](../02-service/milestone.md)

## Steps

For the exercises, start on a new branch from M2. If you prefer the complete M3 code, first issue the certificate from [lesson 11](11-https.md) before any BitBake command.

```bash
git switch -c lab-m3 m2-service-en
```

`udp-listener` logs datagrams to the journal only.
The product needs a source of test quotes and a screen that shows them.
Keep the existing socket and its command-line options. Only the output changes.

| Part | Language | Role |
| --- | --- | --- |
| `trading-common` | configuration | group `trading` and the FIFO `/run/trading/quotes.fifo` |
| `quote-generator` | Python | sends random test quotes over UDP multicast, offline |
| `udp-listener` change | C++20 | writes every payload line to the FIFO |
| `quote-screen` | Python | reads the FIFO, checks every line and draws a table |

Create the directories:

```bash
mkdir -p meta-przestaw/recipes-trading/{trading-common,quote-generator,quote-screen}/files
```

### 10.1 `trading-common`: group and FIFO

systemd-tmpfiles creates the directory and the FIFO at every boot.
`/run` is a `tmpfs`, so it is empty after each boot.

`meta-przestaw/recipes-trading/trading-common/files/trading.conf`:

```text
d /run/trading 0750 root trading -
p /run/trading/quotes.fifo 0660 root trading -
```

`meta-przestaw/recipes-trading/trading-common/trading-common_1.0.bb`:

```bitbake
SUMMARY = "Shared group and FIFO for the trading screen"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = "file://trading.conf"
S = "${UNPACKDIR}"

inherit allarch useradd

USERADD_PACKAGES = "${PN}"
GROUPADD_PARAM:${PN} = "--system trading"

do_install() {
    install -d ${D}${nonarch_libdir}/tmpfiles.d
    install -m 0644 ${UNPACKDIR}/trading.conf ${D}${nonarch_libdir}/tmpfiles.d/trading.conf
}

FILES:${PN} += "${nonarch_libdir}/tmpfiles.d"
```

`allarch` marks the package as independent of the CPU architecture.
Reuse across machines still depends on matching task signatures.

### 10.2 `quote-generator`

`meta-przestaw/recipes-trading/quote-generator/files/quote-generator.py`:

```python
#!/usr/bin/python3
"""Offline test quote generator. Sends v1,SYMBOL,BID,ASK,UNIX_MS lines over UDP multicast."""
import argparse
import random
import socket
import time

def main() -> int:
    parser = argparse.ArgumentParser(description="Send test quotes over UDP multicast")
    parser.add_argument("--group", default="239.255.0.1")
    parser.add_argument("--port", type=int, default=5000)
    parser.add_argument("--interval", type=float, default=1.0, help="seconds between rounds")
    parser.add_argument("--symbols", default="AAA,BBB,CCC")
    args = parser.parse_args()

    prices = {symbol: 100.0 for symbol in args.symbols.split(",") if symbol}
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM, socket.IPPROTO_UDP)
    sock.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_TTL, 1)
    # The sender and the listener run in the same guest.
    sock.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_LOOP, 1)

    while True:
        for symbol in prices:
            mid = max(1.0, prices[symbol] + random.uniform(-0.5, 0.5))
            prices[symbol] = mid
            spread = random.uniform(0.01, 0.10)
            line = (
                f"v1,{symbol},{mid - spread / 2:.2f},{mid + spread / 2:.2f},"
                f"{int(time.time() * 1000)}"
            )
            sock.sendto(line.encode("ascii"), (args.group, args.port))
        time.sleep(args.interval)

if __name__ == "__main__":
    raise SystemExit(main())
```

`IP_MULTICAST_TTL` (time to live) is 1, so datagrams stay in the local network.
`IP_MULTICAST_LOOP` is 1, so a receiver on the same host gets the datagrams.

`meta-przestaw/recipes-trading/quote-generator/files/quote-generator.service`:

```ini
[Unit]
Description=Offline test quote generator
After=network-online.target
Wants=network-online.target

[Service]
DynamicUser=yes
ExecStart=/usr/bin/quote-generator --group 239.255.0.1 --port 5000
Restart=on-failure
RestartSec=2

[Install]
WantedBy=multi-user.target
```

`meta-przestaw/recipes-trading/quote-generator/quote-generator_1.0.bb`:

```bitbake
SUMMARY = "Offline test quote generator (UDP multicast)"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
    file://quote-generator.py \
    file://quote-generator.service \
"
S = "${UNPACKDIR}"

inherit allarch systemd

SYSTEMD_SERVICE:${PN} = "quote-generator.service"

do_install() {
    install -d ${D}${bindir} ${D}${systemd_system_unitdir}
    install -m 0755 ${UNPACKDIR}/quote-generator.py ${D}${bindir}/quote-generator
    install -m 0644 ${UNPACKDIR}/quote-generator.service ${D}${systemd_system_unitdir}/
}

RDEPENDS:${PN} = "python3-core python3-io python3-math"
```

In Wrynose, `socket.py` and `_socket` belong to `python3-io`, `random.py` to `python3-math`. The `math` extension itself, `select` and `argparse` are in `python3-core`. Check `layers/openembedded-core/meta/recipes-devtools/python/python3/python3-manifest.json` against the packages you built:

```bash
kas shell kas.yml -c 'bitbake python3 &&
  for module in socket.py random.py lib-dynload/math.\*.so; do
    oe-pkgdata-util find-path "/usr/lib*/python3*/$module"
  done'
```

### 10.3 FIFO output in `udp-listener`

Change the existing files in `meta-przestaw/recipes-apps/udp-listener/files/`.

The output rules:

- the FIFO opens with `O_NONBLOCK`, so a missing reader never blocks the receive loop;
- `open()` fails with `ENXIO` while no reader is attached, and the line is dropped;
- `write()` fails with `EAGAIN` when the pipe is full, and the line is dropped;
- `write()` fails with `EPIPE` when the reader is gone, and the receiver closes the FIFO and opens it again for the next line;
- a write of up to `PIPE_BUF` bytes is atomic, so lines never mix.

`forwarded` counts complete writes, not valid quotes. `dropped` counts records the writer could not put in the pipe. A malformed price can therefore increase both `forwarded` in the journal and `rejected` on the screen.

Add the includes to `main.cpp`:

```cpp
#include <fcntl.h>

#include <climits>
#include <optional>
#include <utility>
```

Add the output path to `Config`:

```cpp
struct Config {
    std::string group = "239.255.0.1";
    std::uint16_t port = 5000;
    std::string output;  // empty: no FIFO output
};
```

Add the option to `parse_args()`, before the `--help` branch:

```cpp
        } else if (arg == "--output" && i + 1 < argc) {
            cfg.output = argv[++i];
```

Change the usage line:

```cpp
            std::cout << "Usage: udp-listener [--group IP] [--port PORT] [--output FIFO]\n";
```

Both C++ programs need the same writer. Save `fifo.hpp` beside the listener’s `main.cpp`. Add `file://fifo.hpp` inside its recipe’s `SRC_URI`. We open the pipe once per line. It costs a system call but leaves no dead descriptor after a disconnect.

```cpp
#pragma once
#include <cerrno>
#include <climits>
#include <cstdio>
#include <fcntl.h>
#include <iostream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

struct FifoSink {
    std::string path;
    unsigned long forwarded = 0, dropped = 0;

    void write_line(std::string line) {
        bool sent = false;
        // Include the newline in the atomic write limit.
        if (line.size() < PIPE_BUF && line.find_first_of("\r\n") == std::string::npos) {
            line += '\n';
            int fd = ::open(path.c_str(), O_WRONLY | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW);
            if (fd >= 0) {
                struct stat st{};
                if (::fstat(fd, &st) == 0 && S_ISFIFO(st.st_mode)) {
                    auto n = ::write(fd, line.data(), line.size());
                    sent = n == static_cast<ssize_t>(line.size());
                    if (n < 0 && errno != EAGAIN && errno != EPIPE) std::perror("write");
                } else {
                    std::cerr << "expected FIFO: " << path << '\n';
                }
                ::close(fd);
            } else if (errno != ENXIO) {
                std::perror(path.c_str());
            }
        }
        if (sent) ++forwarded;
        else ++dropped;
        std::cout << "forwarded=" << forwarded << " dropped=" << dropped << std::endl;
    }
};
```

Include `#include "fifo.hpp"` in `main.cpp`.

In `main()`, ignore `SIGPIPE` after the two `sigaction()` calls.
Without this line, a closed reader ends the process:

```cpp
    ::signal(SIGPIPE, SIG_IGN);
```

Create the sink before the receive loop:

```cpp
    std::optional<FifoSink> sink;
    if (!cfg.output.empty()) {
        sink.emplace(FifoSink{cfg.output});
    }
```

Keep the declaration of `buf`. Replace the entire `while` loop in `main.cpp`, stopping just before `IP_DROP_MEMBERSHIP`. On Linux, `MSG_TRUNC` returns the full datagram length, which can exceed the space in `buf`. Check for errors first, then check the length before reading a single byte.

```cpp
    while (g_running.load()) {
        sockaddr_in sender{};
        socklen_t sender_len = sizeof(sender);
        ssize_t n = ::recvfrom(
            fd, buf.data(), buf.size(), MSG_TRUNC,
            reinterpret_cast<sockaddr*>(&sender), &sender_len);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            std::cerr << "recvfrom() failed: " << std::strerror(errno) << '\n';
            break;
        }
        const auto size = static_cast<std::size_t>(n);
        if (size > buf.size()) {
            std::cerr << "oversized datagram\n";
            continue;
        }

        const std::string payload = sanitize_payload(buf.data(), size);
        char addr_str[INET_ADDRSTRLEN]{};
        ::inet_ntop(AF_INET, &sender.sin_addr, addr_str, sizeof(addr_str));
        std::cout << "from=" << addr_str << ':' << ntohs(sender.sin_port)
                  << " bytes=" << n
                  << " payload=\"" << payload << '\"' << std::endl;
        if (sink) {
            sink->write_line(std::string(buf.data(), size));
        }
    }
```

Only sanitize the log. Turning a control byte into a decimal point could turn junk into a valid price. A datagram of exactly 2048 bytes fits. At 2049 bytes, expect `oversized datagram` and no FIFO write.

Change `ExecStart=` and add the group in `udp-listener.service`:

```ini
[Service]
Type=simple
User=udp-listener
Group=udp-listener
SupplementaryGroups=trading
ExecStart=/usr/bin/udp-listener --group 239.255.0.1 --port 5000 --output /run/trading/quotes.fifo
Restart=on-failure
RestartSec=2
```

Add the run-time dependency to `udp-listener_1.0.bb`:

```bitbake
RDEPENDS:${PN} += "trading-common"
```

### 10.4 `quote-screen`: parser and screen

Keep `quotes.py` from the first exercise. Save the following file next to it. A pipe with no writers returns EOF. On Linux a nonblocking read then returns immediately, so we sleep between polls. Keeping the read end open lets either writer restart. Redraw even if no bytes arrive.

`meta-przestaw/recipes-trading/quote-screen/files/quote-screen.py`:

```python
#!/usr/bin/python3
import argparse
import os
import stat
import time
from quotes import now_ms, parse

def draw(quotes, rejected):
    print("\033[2J\033[H SYMBOL      BID      ASK    SPREAD    AGE(s)")
    now = now_ms()
    for symbol, (bid, ask, stamp) in sorted(quotes.items()):
        age = (now - stamp) / 1000
        state = "" if 0 <= age <= 15 else "STALE"
        print(f" {symbol:<6} {bid:8.2f} {ask:8.2f} {ask-bid:9.2f} {age:9.1f} {state}")
    print(f"rejected={rejected}", flush=True)

def run(path):
    fd = os.open(path, os.O_RDONLY | os.O_NONBLOCK | os.O_NOFOLLOW)
    if not stat.S_ISFIFO(os.fstat(fd).st_mode):
        raise ValueError("expected FIFO")
    quotes, pending, rejected = {}, b"", 0
    while True:
        try:
            pending += os.read(fd, 65536)
        except BlockingIOError:
            pass
        *lines, pending = pending.split(b"\n")
        for line in lines:
            q = parse(line.decode("ascii", errors="replace"), now_ms())
            if q is None:
                rejected += 1
                continue
            symbol, bid, ask, stamp = q
            # Reject delayed duplicates before replacing the displayed price.
            if symbol in quotes and stamp <= quotes[symbol][2]:
                rejected += 1
                continue
            quotes[symbol] = bid, ask, stamp
        draw(quotes, rejected)
        time.sleep(0.5)

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", default="/run/trading/quotes.fifo")
    try:
        run(parser.parse_args().input)
    except KeyboardInterrupt:
        pass
```

Install both files together under a private directory. The launcher below uses the installed interpreter and keeps the module off the global Python path.

`meta-przestaw/recipes-trading/quote-screen/quote-screen_1.0.bb`:

```bitbake
SUMMARY = "Terminal screen for trading quotes"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = "file://quote-screen.py file://quotes.py"
S = "${UNPACKDIR}"

inherit allarch

do_install() {
    install -d ${D}${bindir} ${D}${datadir}/quote-screen
    install -m 0644 ${UNPACKDIR}/*.py ${D}${datadir}/quote-screen/
    printf '%s\n' '#!/bin/sh' 'exec /usr/bin/python3 /usr/share/quote-screen/quote-screen.py "$@"' > ${D}${bindir}/quote-screen
    chmod 0755 ${D}${bindir}/quote-screen
}

RDEPENDS:${PN} = "python3-core trading-common"
```

`quote-screen` has no systemd unit. A person starts it after login.

### 10.5 Test on the host before the build

```bash
cd meta-przestaw/recipes-trading/quote-screen/files
python3 - <<'PY'
from quotes import parse
assert parse("v1,AAA,1,2,5000", 20000)
for record in ("v2,AAA,1,2,5000", "v1,AAA,NaN,2,5000", "v1,AAA,1,inf,5000",
               "v1,AAA,2,1,5000", "v1,AAA,1,2,4999", "v1,AAA,1,2,20001"):
    assert parse(record, 20000) is None, record
PY
cd -
```

Before starting either UDP program, ask Linux which interface it would use. `IP_MULTICAST_LOOP` requests a local copy. It neither selects `lo` nor keeps packets off the network.

```bash
ip -4 route get 239.255.0.1
ip -br -4 addr
ip link show
```

<!-- OUTPUT: ip -4 route get 239.255.0.1 (host) -->

Check `dev` and `src`. Use an active interface with IPv4 and `MULTICAST` on a network where you may send test traffic. If the route is suitable, change nothing. Otherwise stop and use an isolated lab VM. Only if **no route exists** and you administer that VM, you can add a route for this group alone. Set `dev` to the verified lab interface in a separate terminal and keep it open:

```bash
sudo ip route add 239.255.0.1/32 dev "${dev:?set dev first}" metric 5050
ip -4 route get 239.255.0.1
```

Stop if the addition fails or the route is wrong. Only route changes need administrator privileges. After the test (or a failed check), **only if your addition succeeded** and the entry is unchanged, undo it with `sudo ip route del 239.255.0.1/32 dev "$dev" metric 5050`.

Build the receiver on the host and connect all three programs through a FIFO in the current directory.
Run each block in its own terminal:

```bash
cmake -S meta-przestaw/recipes-apps/udp-listener/files -B build-host
cmake --build build-host
mkfifo quotes.fifo
./build-host/udp-listener --output quotes.fifo
```

```bash
python3 meta-przestaw/recipes-trading/quote-screen/files/quote-screen.py --input quotes.fifo
```

```bash
python3 meta-przestaw/recipes-trading/quote-generator/files/quote-generator.py
```

The screen shows rows for `AAA`, `BBB` and `CCC`. The prices change every second.
The receiver terminal shows one `from=... payload="v1,..."` line per datagram.

Stop only the screen. Watch `dropped` rise, reopen it and check `forwarded`. Stop the generator for more than 15 seconds. The age should keep increasing and the rows should turn `STALE`. Restart the generator, then restart just the listener. The same screen should recover both times. Run only one reader: two readers divide the stream.

Build the new recipes:

```bash
kas shell kas.yml -c "bitbake trading-common quote-generator quote-screen udp-listener"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake trading-common quote-generator quote-screen udp-listener" (last lines) -->

The build ends without `ERROR:` lines.
The images come in [lesson 12](../03-product/12-images.md).

**Buildroot comparison (not a Yocto step).** [Lesson 20](../05-release/20-buildroot.md) packages the same four parts.

## Check

```bash
test -p quotes.fifo && ls -l quotes.fifo
```

During the host test, the path is a pipe and all three prices update.

Stop all three with `Ctrl-C` and delete `quotes.fifo` and `build-host/`.

## Pitfalls

Two readers split the stream. Check before cleanup. [Common errors](../05-release/21-errors.md).

---

[Previous](../02-service/milestone.md) · [Module](index.md) · [Course map](../index.md) · [Next](11-https.md)
