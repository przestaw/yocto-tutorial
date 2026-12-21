# M5.07. Yocto vs Buildroot

In lesson M5.04, we built the same product using Buildroot instead of Yocto. The application code and functional requirements remained the same. What changed was how we described, built and maintained the system.

## Architecture and mental model

Buildroot builds a Linux system from a selected configuration. We describe which components are needed, how to build them and how to assemble the final filesystem. It relies on Make and Kconfig.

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

In our project, Buildroot uses separate output directories for combinations of architecture and product variant. In Yocto, we combine machine configuration with image definitions and reuse the same layer.

## Rebuilds and caching

Buildroot records completed build steps in its output directory. We can rebuild individual packages, share downloaded sources and enable `ccache`. However, configuration changes are not automatically propagated to every affected package. Some changes require a clean rebuild.

Yocto calculates task signatures to determine which work can be reused. Its shared-state cache (`sstate`) allows compatible task outputs to be restored in another build directory or on another machine.

| Scenario | Buildroot | Yocto |
|---|---|---|
| Application source change | Explicit package rebuild | Signature-based task invalidation when inputs are tracked |
| Dependency configuration change | May require a clean rebuild | Signature-based invalidation |
| New image variant | Separate build output | Reuse of compatible tasks |
| New architecture | Separate build output | Partial reuse, particularly native tasks |
| Shared CI cache | Downloads and compiler cache | Downloads and shared-state cache |

## Package management and updates

Buildroot treats the system image as the deployment unit. The conventional update strategy is to build a new image and replace the old one.

Yocto can follow the same strategy, but it can also generate independently installable RPM, DEB or IPK packages. Runtime package management is optional.

Lesson M5.09 demonstrates updating `udp-listener` without replacing the complete image. This approach can be useful for small application updates or security fixes. It introduces additional responsibilities: package compatibility, dependency management, update integrity and recovery after failure.

Whole-image updates avoid some of these problems. An A/B partition scheme, for example, can retain a previous system image for rollback. Neither build system provides a complete, secure OTA infrastructure simply by producing an image or package.

Long-term maintenance also requires knowing what was shipped. Lesson M5.03 introduces package manifests, license reports and SPDX SBOMs. Buildroot provides `legal-info` and package metadata through `show-info`.

## Cost of customization and maintenance

Adding a simple application to Buildroot usually involves a Makefile fragment, a Kconfig entry and, where necessary, installation instructions.

Yocto requires understanding additional concepts: task execution, variable expansion, recipe inheritance, layers, overrides and package splitting.

Both implementations integrate the same five components (`udp-listener`, `quote-generator`, `quote-collector`, `quote-screen`, `trading-common`). The application sources are shared; the integration metadata differs.

Migrating between the two systems later involves rewriting much of this integration metadata. Application source code, CMake files, patches and systemd units can often be retained.

## When to choose which

| Requirement | Prefer |
|---|---|
| Small, fixed-function device | Buildroot |
| Rapid hardware bring-up with suitable BSP support | Buildroot |
| Small team with limited build-system experience | Buildroot |
| Straightforward whole-image updates | Buildroot |
| Several related hardware platforms | Yocto |
| Product-specific distribution policies | Yocto |
| Vendor-supported OpenEmbedded BSP | Yocto |
| Shared build artifacts across CI and developers | Yocto |
| Independent package updates | Yocto |
| Long-term maintenance of multiple product variants | Yocto |

These are tendencies rather than hard requirements. Buildroot can support long-lived products, and Yocto can produce small, fixed-function systems.

Start by evaluating the available BSP, the number of expected variants, the update strategy, the team's experience and the expected product lifetime.

---

[Previous](22-production.md) · [Module](index.md) · [Course map](../index.md) · [Next](24-reading.md)
