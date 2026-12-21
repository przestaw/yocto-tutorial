# 2. Download cache and shared state cache

**Goal:** Share downloads and task outputs across builds.

**Time:** [cache setup](../index.md#timing) · no build

**Requires:** [1. Host requirements](01-host.md)

## Steps

Two images and two machines mean many builds.
Without a shared cache, every build directory downloads and compiles the same sources again.

Yocto uses two caches:

| Variable | Content | Shared between |
| --- | --- | --- |
| `DL_DIR` | downloaded source archives and Git mirrors | all builds on the host |
| `SSTATE_DIR` | outputs of single tasks (shared state, sstate) | all builds with matching task signatures |

BitBake computes a signature for each task from its inputs.
If the signature matches an object in `SSTATE_DIR`, BitBake restores that object and skips the task.

Set both directories outside the repository before every kas run:

```bash
mkdir -p ~/yocto-cache/downloads ~/yocto-cache/sstate
export DL_DIR=~/yocto-cache/downloads
export SSTATE_DIR=~/yocto-cache/sstate
```

kas passes `DL_DIR` and `SSTATE_DIR` from the environment to the build.

Check the values that BitBake uses:

```bash
kas shell kas.yml -c "bitbake-getvar --value DL_DIR && bitbake-getvar --value SSTATE_DIR"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar --value DL_DIR && bitbake-getvar --value SSTATE_DIR" -->

Both lines show paths under `~/yocto-cache`.
After the first build, `~/yocto-cache/sstate` contains subdirectories.

**Buildroot comparison (not a Yocto step).**
Set the download cache with `BR2_DL_DIR` in the configuration or environment.
Buildroot has no shared state for whole packages.
`BR2_CCACHE=y` caches compiler output only.
A change of an option that affects many packages needs `make clean all`.

## Check

```bash
kas shell kas.yml -c "bitbake-getvar --value DL_DIR && bitbake-getvar --value SSTATE_DIR"
```

Both paths point outside the checkout.

## Pitfalls

An export affects only this shell and its children. [Common errors](../05-release/21-errors.md).

---

[Previous](01-host.md) · [Module](index.md) · [Course map](../index.md) · [Next](03-first-image.md)
