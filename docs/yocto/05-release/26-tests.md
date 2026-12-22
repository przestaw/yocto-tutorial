# M5.10. Test the boot with `testimage` and the parser with `ptest`

We'll automate two checks. The first uses a live feed to verify that `operator` can read a quote after boot. The second uses a fixed clock to test whether the parser rejects a quote just one millisecond too old.

## 1. Select the test image

The [m5-2-tests](https://github.com/przestaw/yocto-tutorial/tree/m5-2-tests) tag includes tests for the [screen from M3.01](../03-product/10-fifo.md). Leave out the update settings from M5.09. Keep the valid `lab.pem` from [M3.02](../03-product/11-https.md) because BitBake also parses the HTTPS collector recipe.

Use the writable development image for `qemux86-64`. Keep it in an isolated lab. Wrynose's QEMU tests require `allow-empty-password`, `empty-root-password` and `allow-root-login`. The base configuration supplies these settings and the image includes Dropbear. Do not add the production or read-only overlay.

```bash
git status --short
git switch --detach m5-2-tests
unset KAS_BUILD_DIR
cfg=kas.yml:kas/trading-screen.yml:kas/tests.yml
cat kas/tests.yml
kas build "$cfg"
```

In this configuration, `IMAGE_CLASSES` adds the `testimage` task and `TEST_RUNQEMUPARAMS` selects user-mode networking (`slirp`). `TEST_SUITES` lists the tests to run: `ping ssh trading_screen ptest`.

With `slirp`, `ping` recognizes localhost and returns without probing the guest. The SSH test is the first to run a command inside it.

## 2. Check the boot without starting either service by hand

Open the test and look at how it determines whether both services started at boot:

```bash
cat meta-przestaw/lib/oeqa/runtime/cases/trading_screen.py
```

The host runs `TradingScreenTest.test_screen_boot` after the SSH check. `self.target.run()` returns the exit status and output of a guest command. The test polls `systemctl is-active` separately for `quote-generator.service` and `udp-listener.service`. A single call with both names succeeds if **either** unit is active.

An active process may still be waiting for data. The test switches to `operator`, checks that `/run/trading/quotes.fifo` is a named pipe and reads one line. The test fails if the read times out or the first line doesn't start with `v1,AAA,`, `v1,BBB,` or `v1,CCC,`. This checks multicast, the listener and FIFO permissions, not screen rendering.

## 3. Test the installed parser

Trace how the parser test gets into the image and which copy of the parser it loads:

```bash
app=meta-przestaw/recipes-trading/quote-screen
cat "$app/quote-screen_1.0.bbappend" "$app/files/run-ptest"
```

The append inherits `ptest` and adds `run-ptest` to `SRC_URI`. With `ptest` in `DISTRO_FEATURES`, Wrynose installs the script under `PTEST_PATH`. The overlay adds `quote-screen-ptest` and `ptest-runner` to this image, not every package's tests.

`run-ptest` imports `quotes.py` from `/usr/share/quote-screen` in the guest. It passes `20000` as the current time in milliseconds. By the [lesson M1.01 rule](../01-foundations/00-quotes.md), a timestamp of `5000` makes the quote exactly 15 seconds old and still valid. At `4999` it's one millisecond too old.

The parser must also reject a fresh quote with the bid above the ask. The script prints `PASS:` or `FAIL:` for each case and exits with a nonzero status if any result differs from what's expected.

## 4. Run both checks

Don't start another QEMU instance or open a second FIFO reader. One command runs both checks:

```bash
kas shell "$cfg" -c 'bitbake -c testimage trading-screen-image'
```

`testimage` starts QEMU, runs the selected tests and stops the guest. The `ptest` suite invokes `ptest-runner` over SSH. Read its log:

```bash
kas shell "$cfg" -c '
  logs=$(bitbake-getvar -r trading-screen-image --value TEST_LOG_DIR) &&
  cat "$logs/ptest_log/ptest-runner.log"
'
```

In this run, the task must succeed and `test_screen_boot` must pass. In the `quote-screen` section of the runner log, check that `age-limit`, `too-old` and `crossed` all passed. A missing section or a skipped check is not evidence that the parser works.

Now introduce a bug. Change `<= 15_000` to `< 15_000` in `files/quotes.py` under `quote-screen`. Repeat the build and `testimage` with the same configuration. Only `age-limit` should fail among the three parser cases because the parser now rejects quotes exactly 15 seconds old. Restore the inclusive comparison, repeat both commands and check that all three pass again.

If SSH never connects, check the current `qemu_boot_log.*` in `TEST_LOG_DIR` and the image login settings before investigating the parser. If a service never becomes active, inspect the journal excerpt in the failed test. Do not use an old `ptest_log` after a boot failure.

Wrynose sources: [testimage](https://github.com/openembedded/openembedded-core/blob/wrynose/meta/classes-recipe/testimage.bbclass), [ptest](https://github.com/openembedded/openembedded-core/blob/wrynose/meta/classes-recipe/ptest.bbclass), [OEQA runner](https://github.com/openembedded/openembedded-core/blob/wrynose/meta/lib/oeqa/runtime/cases/ptest.py).

[Common errors](21-errors.md)

## Check yourself

??? question "Why not run systemctl start before checking the services?"

    That would hide a missing boot-time dependency or a disabled unit.

??? question "Why read the FIFO as operator instead of root?"

    Root could read a pipe whose permissions prevent the screen user from reading it.

??? question "Why pass a fixed time instead of waiting 15 seconds?"

    With a fixed clock we can check the exact cutoff and one millisecond beyond it. The result doesn't depend on when the system schedules the test again.

---

[Previous](25-updates.md) · [Module](index.md) · [Course map](../index.md) · [Next](../index.md)
