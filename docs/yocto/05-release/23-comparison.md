# M5.07. Yocto vs Buildroot

In M5.04 we switched from Yocto to Buildroot without changing the application code or what the terminal had to do. What changed was how we described, built and maintained the system.

## Architecture and mental model

In Buildroot we use Kconfig and Make to choose the components of a Linux system, describe how to build them and assemble the final filesystem.

Yocto, through BitBake and OpenEmbedded, describes software components and their relationships. Recipes produce packages, and images are assembled from those packages. Hardware support, distribution policy and product-specific software can be maintained separately.

| | Buildroot | Yocto |
|---|---|---|
| Build engine | Make | BitBake |
| Configuration | Kconfig | Metadata and configuration files |
| Software description | `.mk`, `Config.in` | `.bb`, `.bbappend`, `.bbclass` |
| Customization | External trees, overlays, scripts | Layers, recipes, classes |
| Primary output | System image | Packages and system images |
| Product variants | Separate configurations | Combinations of metadata |
| Dependency handling | Package dependencies and build steps | Task dependency graph and signatures |

For our terminal, we gave each combination of architecture and feed its own Buildroot output directory. In Yocto we paired a machine configuration with an image definition and used the same layer throughout.

## Rebuilds and caching

Buildroot records completed steps in its output directory. We can rebuild individual packages, share downloads and use `ccache`. But changing a configuration option doesn't automatically rebuild every package it affects. Some changes require a clean rebuild of the whole system.

Yocto uses task signatures to decide which results it can reuse. With the shared state cache (`sstate`), we can restore matching results in another build directory or on another machine.

| Scenario | Buildroot | Yocto |
|---|---|---|
| Application source change | Explicit package rebuild | Signature-based task invalidation when inputs are tracked |
| Dependency configuration change | May require a clean rebuild | Signature-based invalidation |
| New image variant | Separate build output | Reuse of compatible tasks |
| New architecture | Separate build output | Partial reuse, particularly native tasks |
| Shared CI cache | Downloads and compiler cache | Downloads and shared-state cache |

## Package management and updates

With Buildroot we normally deploy a whole system image. To update the device, we build a new image and replace the old one.

Yocto can follow the same strategy, but it can also generate independently installable RPM, DEB or IPK packages. Runtime package management is optional.

In M5.09 we'll update `udp-listener` without replacing the image. That's useful for small application changes or security fixes, but it leaves us responsible for checking package compatibility, managing dependencies, verifying update integrity and recovering from failures.

Whole-image updates avoid some of these problems. With A/B partitions, for example, we can keep the previous image for rollback. In either build system, producing an image or package is only part of delivering secure over-the-air (OTA) updates.

Long-term maintenance also requires knowing what was shipped. Lesson M5.03 introduces package manifests, license reports and SPDX SBOMs. Buildroot provides `legal-info` and package metadata through `show-info`.

## Cost of customization and maintenance

Adding a simple application to Buildroot usually involves a Makefile fragment, a Kconfig entry and, where necessary, installation instructions.

Yocto requires understanding additional concepts: task execution, variable expansion, recipe inheritance, layers, overrides and package splitting.

Both implementations integrate the same five components (`udp-listener`, `quote-generator`, `quote-collector`, `quote-screen`, `trading-common`). The application sources are shared; the integration metadata differs.

If we switch build systems later, we'll have to rewrite much of that metadata. We can often keep the application sources, CMake files, patches and systemd units.

## When to choose which

| Requirement | Prefer |
|---|---|
| Small, fixed-function device | Buildroot |
| Quick bring-up of a board with a suitable board support package (BSP) | Buildroot |
| Small team with limited build-system experience | Buildroot |
| Straightforward whole-image updates | Buildroot |
| Several related hardware platforms | Yocto |
| Product-specific distribution policies | Yocto |
| Vendor-supported OpenEmbedded BSP | Yocto |
| Shared build artifacts across CI and developers | Yocto |
| Independent package updates | Yocto |
| Long-term maintenance of multiple product variants | Yocto |

These are guidelines, not rules. You can maintain a Buildroot product for years or use Yocto to build a small, fixed-function system.

Start with the available BSPs, how many variants you expect to ship, how you'll update them, your team's experience and how long you plan to support the product.

---

[Previous](22-production.md) · [Module](index.md) · [Course map](../index.md) · [Next](24-reading.md)
