# 4. Your layer: `create-layer` and `layer.conf`

**Goal:** Locate your layer in BitBake’s search path.

**Time:** [layer inspection](../index.md#timing) · no build

**Requires:** [M1](../01-foundations/milestone.md)

## Steps

Start with a clean checkout. This snapshot enables `meta-przestaw` in `kas.yml` and selects `przestaw-image`. Compare it with M1 before creating the practice layer.

```bash
git status --short
git switch --detach m2-service-en
```

Recipes for your product belong in your own layer.
A layer keeps your changes apart from OE-Core and Poky.
You update upstream layers without merging your edits into them.

### Create a layer with `bitbake-layers`

Create a throwaway layer to see the generated files:

```bash
kas shell kas.yml -c "bitbake-layers create-layer ../meta-demo && find ../meta-demo -type f"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-layers create-layer ../meta-demo && find ../meta-demo -type f" -->

`meta-demo/` contains `conf/layer.conf`, a license file, a README and an example recipe.

Delete it after you compare it with `meta-przestaw`:

```bash
rm -r meta-demo
```

### The `meta-przestaw` layer

`meta-przestaw/conf/layer.conf` in the repository:

```bitbake
# We have a conf and classes directory, add to BBPATH
BBPATH .= ":${LAYERDIR}"

# We have recipes-* directories, add to BBFILES
BBFILES += "${LAYERDIR}/recipes-*/*/*.bb \
            ${LAYERDIR}/recipes-*/*/*.bbappend"

BBFILE_COLLECTIONS += "przestaw"
BBFILE_PATTERN_przestaw = "^${LAYERDIR}/"
BBFILE_PRIORITY_przestaw = "6"

LAYERDEPENDS_przestaw = "core"
LAYERSERIES_COMPAT_przestaw = "wrynose"
```

| Line | Meaning |
| --- | --- |
| `BBPATH` | BitBake searches this layer for `conf/` and `classes/` files. |
| `BBFILES` | Recipes and appends that BitBake parses. |
| `BBFILE_COLLECTIONS` | The layer name used by the other variables. |
| `BBFILE_PRIORITY_przestaw` | Order when two layers provide the same recipe. A higher number wins. |
| `LAYERDEPENDS_przestaw` | The layer needs OE-Core (`core`). |
| `LAYERSERIES_COMPAT_przestaw` | The layer declares support for the Wrynose release series. |

kas writes `bblayers.conf` on every run.
`bitbake-layers add-layer` changes that file only until the next kas run.
To add a layer for good, add it to `repos:` in a kas file.

List the active layers:

```bash
kas shell kas.yml -c "bitbake-layers show-layers"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-layers show-layers" -->

The list contains `meta`, `meta-poky`, `meta-yocto-bsp` and `meta-przestaw` with priority 6.

**Buildroot comparison (not a Yocto step).**
An external tree plays the role of a layer.
`buildroot-external/external.desc` declares its name:

```text
name: PRZESTAW
```

`external.mk` includes every `package/*/*.mk`, and `Config.in` adds the package menus.
Buildroot has no layer priorities. One external tree cannot replace a package from Buildroot itself.

## Check

```bash
kas shell kas.yml -c "bitbake-layers show-layers"
```

Find meta-przestaw and its priority.

## Pitfalls

Creating a layer does not activate it. [Common errors](../05-release/21-errors.md).

---

[Previous](../01-foundations/milestone.md) · [Module](index.md) · [Course map](../index.md) · [Next](05-receiver.md)
