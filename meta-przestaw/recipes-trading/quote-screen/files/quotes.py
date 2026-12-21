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
