# M5.2. Test the boot with `testimage` and the parser with `ptest`

**Goal:** Check that the `screen` services start on their own, deliver a quote to the operator and ship with a working parser.

**Time:** [runtime checks](../index.md#timing) · time the build separately

**Requires:** The [screen from lesson 10](../03-product/10-fifo.md) and your own `lab.pem` from [lesson 11](../03-product/11-https.md). This exercise follows [M5.1](25-updates.md) but does not use its update configuration.

## Steps

A manifest can tell you that `udp-listener` is installed. Can `operator` read a quote after a cold boot? And does the screen reject a quote just one millisecond too old? Use a live feed for the first question and a fixed clock for the second.

### 1. Select the test image

Start in the tutorial repository at [m5-2-tests-en](https://github.com/przestaw/yocto-tutorial/tree/m5-2-tests-en) on `course_en`. The files below are already there. Reuse the valid `lab.pem` from lesson 11. Even though `screen` uses multicast, BitBake also parses the collector recipe.

Use the writable development image for `qemux86-64`. Keep it in an isolated lab. Wrynose's QEMU tests require `allow-empty-password`, `empty-root-password` and `allow-root-login`. The base configuration supplies these settings and the image includes Dropbear. Do not add the production or read-only overlay.

```bash
git status --short
git switch --detach m5-2-tests-en
unset KAS_BUILD_DIR
cfg=kas.yml:kas/trading-screen.yml:kas/tests.yml
cat kas/tests.yml
kas build "$cfg"
```

`IMAGE_CLASSES` adds the `testimage` task. `TEST_RUNQEMUPARAMS` selects user-mode networking (`slirp`). `TEST_SUITES` selects `ping ssh trading_screen ptest`. With `slirp`, `ping` detects localhost and returns without probing the guest. The SSH test runs a command inside the guest.

### 2. Check the boot without starting either service by hand

```bash
cat meta-przestaw/lib/oeqa/runtime/cases/trading_screen.py
```

The host runs `TradingScreenTest.test_screen_boot` after the SSH check. `self.target.run()` returns the exit status and output of a guest command. The test polls `systemctl is-active` separately for `quote-generator.service` and `udp-listener.service`. A single call with both names succeeds if **either** unit is active.

An active process may still be waiting for data. The test switches to `operator`, checks that `/run/trading/quotes.fifo` is a named pipe and waits for a line starting with `v1` and a known symbol. A timeout fails the check. This exercises multicast, the listener and FIFO permissions, not screen rendering.

### 3. Test the installed parser

```bash
app=meta-przestaw/recipes-trading/quote-screen
cat "$app/quote-screen_1.0.bbappend" "$app/files/run-ptest"
```

The append inherits `ptest` and adds `run-ptest` to `SRC_URI`. With `ptest` in `DISTRO_FEATURES`, Wrynose installs the script under `PTEST_PATH`. The overlay adds `quote-screen-ptest` and `ptest-runner` to this image, not every package's tests.

`run-ptest` imports `quotes.py` from `/usr/share/quote-screen` in the guest. It passes `20000` as the current time in milliseconds. By the [lesson 0 rule](../01-foundations/00-quotes.md), a timestamp of `5000` is still valid, while `4999` is too old. A fresh quote with bid above ask must also fail validation. Each case prints `PASS:` or `FAIL:`. A mismatch makes the script exit nonzero.

### 4. Run both checks

```bash
kas shell "$cfg" -c 'bitbake -c testimage trading-screen-image'
```

`testimage` starts QEMU, runs the selected tests and stops the guest. The `ptest` suite invokes `ptest-runner` over SSH. Do not start a second QEMU instance or open a second FIFO reader.

## Check

```bash
kas shell "$cfg" -c '
  logs=$(bitbake-getvar -r trading-screen-image --value TEST_LOG_DIR) &&
  cat "$logs/ptest_log/ptest-runner.log"
'
```

Require a successful task and a passing `test_screen_boot` in the current run. In the `quote-screen` section of the runner log, look for passes for `age-limit`, `too-old` and `crossed`. A missing section or a skipped check is not evidence that the parser works.

To see which test catches a regression, change `<= 15_000` to `< 15_000` in `files/quotes.py` under `quote-screen`. Repeat the build and `testimage` with the same configuration. Only `age-limit` should fail among the three parser cases. Restore the inclusive comparison and repeat both commands.

## Pitfalls

If SSH never connects, check the current `qemu_boot_log.*` in `TEST_LOG_DIR` and the image login settings before investigating the parser. If a service never becomes active, inspect the journal excerpt in the failed test. Do not use an old `ptest_log` after a boot failure.

Wrynose sources: [testimage](https://github.com/openembedded/openembedded-core/blob/wrynose/meta/classes-recipe/testimage.bbclass), [ptest](https://github.com/openembedded/openembedded-core/blob/wrynose/meta/classes-recipe/ptest.bbclass), [OEQA runner](https://github.com/openembedded/openembedded-core/blob/wrynose/meta/lib/oeqa/runtime/cases/ptest.py).

[Common errors](21-errors.md)

## Check yourself

??? question "Why not run systemctl start before checking the services?"

    That would hide a missing boot-time dependency or a disabled unit.

??? question "Why read the FIFO as operator instead of root?"

    Root could read a pipe whose permissions prevent the screen user from reading it.

??? question "Why pass a fixed time instead of waiting 15 seconds?"

    A fixed time tests the exact cutoff and the next millisecond without depending on scheduling.

---

[Previous](25-updates.md) · [Module](index.md) · [Course map](../index.md) · [Next](../index.md)
