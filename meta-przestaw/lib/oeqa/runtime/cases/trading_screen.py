from oeqa.core.decorator.depends import OETestDepends
from oeqa.runtime.case import OERuntimeTestCase


class TradingScreenTest(OERuntimeTestCase):
    @OETestDepends(["ssh.SSHTest.test_ssh"])
    def test_screen_boot(self):
        # Check each service separately: is-active succeeds if any listed unit is active.
        for unit in ("quote-generator.service", "udp-listener.service"):
            status, output = self.target.run(
                "n=0; while [ $n -lt 30 ]; do "
                f"systemctl is-active --quiet {unit} && exit 0; "
                "n=$((n+1)); sleep 1; done; "
                f"journalctl -b -u {unit} -n 20 --no-pager; exit 1",
                timeout=60,
            )
            self.assertEqual(status, 0, f"{unit} did not start:\n{output}")

        status, line = self.target.run(
            "su - operator -c 'test -p /run/trading/quotes.fifo && "
            "head -n 1 /run/trading/quotes.fifo'",
            timeout=30,
        )
        self.assertEqual(status, 0, f"Cannot read quotes as operator: {line}")
        self.assertRegex(line, r"(?m)^v1,(AAA|BBB|CCC),")
