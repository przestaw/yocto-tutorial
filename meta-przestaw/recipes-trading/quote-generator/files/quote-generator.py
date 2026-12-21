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
