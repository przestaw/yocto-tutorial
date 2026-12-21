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
