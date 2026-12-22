# M1.03. Download cache and shared state cache

We'll set up two shared caches so BitBake can reuse downloads and task outputs even when we build the next image in a different directory:

| Variable | Content | Shared between |
| --- | --- | --- |
| `DL_DIR` | downloaded source archives and Git mirrors | all builds on the host |
| `SSTATE_DIR` | outputs of single tasks (shared state, sstate) | all builds with matching task signatures |

Identical sources don't guarantee identical results. BitBake computes a signature from each task's inputs. If it finds a matching result in `SSTATE_DIR`, it restores that result instead of running the task again.

Create both directories outside the repository. Repeat the two `export` lines in each new shell before running kas:

```bash
mkdir -p ~/yocto-cache/downloads ~/yocto-cache/sstate
export DL_DIR=~/yocto-cache/downloads
export SSTATE_DIR=~/yocto-cache/sstate
```

Check which values of `DL_DIR` and `SSTATE_DIR` kas passed from your environment to BitBake:

```bash
kas shell kas.yml -c "bitbake-getvar --value DL_DIR && bitbake-getvar --value SSTATE_DIR"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar --value DL_DIR && bitbake-getvar --value SSTATE_DIR" -->

Both paths should be under `~/yocto-cache`. Once you build the first image in the next lesson, look for subdirectories containing task outputs in `~/yocto-cache/sstate`.

**Buildroot (not a Yocto step)**

Buildroot uses `BR2_DL_DIR` in the configuration or environment for downloads, but has no equivalent of sstate for whole packages. `BR2_CCACHE=y` caches only compiler output, so run `make clean all` after changing an option that affects many packages.

---

[Previous](01-host.md) · [Module](index.md) · [Course map](../index.md) · [Next](03-first-image.md)
