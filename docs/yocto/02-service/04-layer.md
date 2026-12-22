# M2.01. Your layer: `create-layer` and `layer.conf`

We'll create a practice layer to see how BitBake finds our recipes. Keeping them in a separate layer means we can update OE-Core and Poky without merging our changes into theirs.

Check the working tree first. Switch to the M2 tag only if the first command prints nothing:

```bash
git status --short
git switch --detach m2-service
```

Compare `kas.yml` with M1. It now enables `meta-przestaw` and selects `przestaw-image` as the build target.

## Create a layer with `bitbake-layers`

Create a throwaway layer to see the generated files:

```bash
kas shell kas.yml -c "bitbake-layers create-layer ../meta-demo && find ../meta-demo -type f"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-layers create-layer ../meta-demo && find ../meta-demo -type f" -->

The command runs inside `build/`, so `../meta-demo` puts the layer at the root of the checkout, next to `meta-przestaw`. Inside `meta-demo/` you'll find `conf/layer.conf`, a license file, a README and an example recipe.

Compare it with `meta-przestaw`, then delete only the practice layer:

```bash
rm -r meta-demo
```

## The `meta-przestaw` layer

Here's how `meta-przestaw/conf/layer.conf` tells BitBake which files belong to our layer:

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
| `BBFILES` | Path patterns for the recipes and append files BitBake should parse. |
| `BBFILE_COLLECTIONS` | The layer name used by the other variables. |
| `BBFILE_PRIORITY_przestaw` | Order when two layers provide the same recipe. A higher number wins. |
| `LAYERDEPENDS_przestaw` | The layer needs OE-Core (`core`). |
| `LAYERSERIES_COMPAT_przestaw` | The layer declares support for the Wrynose release series. |

A layer's own configuration doesn't make it active. Each time kas runs, it rewrites the list in `bblayers.conf`, overwriting changes made by `bitbake-layers add-layer`. For a permanent addition, list the layer under `repos:` in a kas file.

List the active layers:

```bash
kas shell kas.yml -c "bitbake-layers show-layers"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-layers show-layers" -->

Alongside `meta`, `meta-poky` and `meta-yocto-bsp`, look for `meta-przestaw` with priority 6. BitBake can now find the receiver recipe we'll build next.

**Buildroot (not a Yocto step)**

Buildroot uses an external tree in place of a layer. `buildroot-external/external.desc` declares its name:

```text
name: PRZESTAW
```

`external.mk` includes every `package/*/*.mk`, and `Config.in` adds the package menus.
Buildroot has no layer priorities, so you can't use an external tree to override a built-in package.

---

[Previous](../01-foundations/milestone.md) · [Module](index.md) · [Course map](../index.md) · [Next](05-receiver.md)
