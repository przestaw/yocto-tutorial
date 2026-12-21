# Yocto for C++ developers: a quote terminal

Build a Linux quote terminal for x86-64 and ARM64. One image listens to UDP multicast. The other fetches quotes over HTTPS. Both use the same Python screen. Each module ends with a lab in QEMU.

## Requirements

You need C++20, a Linux shell, Git and Ubuntu 24.04 or 26.04. No prior Yocto experience is required. Check the [host requirements](01-foundations/01-host.md) before the first build.

[przestaw/yocto-tutorial](https://github.com/przestaw/yocto-tutorial) · [Start with lesson 0](01-foundations/00-quotes.md)

## Course map

| Module | Lessons | Milestone |
| --- | --- | --- |
| [1. Foundations](01-foundations/index.md) | [0](01-foundations/00-quotes.md "0. Where the quotes come from"){ #0-where-the-quotes-come-from } · [1](01-foundations/01-host.md "1. Host requirements"){ #1-host-requirements } · [2](01-foundations/02-caches.md "2. Download cache and shared state cache"){ #2-download-cache-and-shared-state-cache } · [3](01-foundations/03-first-image.md "3. First image: core-image-minimal and runqemu"){ #3-first-image-core-image-minimal-and-runqemu } | [M1. Boot core-image-minimal in QEMU](01-foundations/milestone.md) |
| [2. Your layer and application](02-service/index.md) | [4](02-service/04-layer.md "4. Your layer: create-layer and layer.conf"){ #4-your-layer-create-layer-and-layerconf } · [5](02-service/05-receiver.md "5. A recipe for the C++ receiver"){ #5-a-recipe-for-the-c-receiver } · [6](02-service/06-licenses.md "6. Licenses"){ #6-licenses } · [7](02-service/07-systemd.md "7. systemd"){ #7-systemd } · [8](02-service/08-packages.md "8. Dependencies, PACKAGECONFIG, -dev and -dbg packages"){ #8-dependencies-packageconfig-dev-and-dbg-packages } · [9](02-service/09-users.md "9. Services without root"){ #9-services-without-root } | [M2. Start udp-listener at boot](02-service/milestone.md) |
| [3. The product](03-product/index.md) | [10](03-product/10-fifo.md "10. Exercise: generator, FIFO, parser and screen"){ #10-exercise-generator-fifo-parser-and-screen } · [11](03-product/11-https.md "11. Exercise: HTTPS collector with libcurl"){ #11-exercise-https-collector-with-libcurl } · [12](03-product/12-images.md "12. Exercise: two images and their kas files"){ #12-exercise-two-images-and-their-kas-files } | [M3. Display quotes from both feeds](03-product/milestone.md) |
| [4. System customization](04-system/index.md) | [13](04-system/13-read-only.md "13. Option: read-only root file system"){ #13-option-read-only-root-file-system } · [14](04-system/14-append.md "14. Changing a recipe from another layer: .bbappend"){ #14-changing-a-recipe-from-another-layer-bbappend } · [15](04-system/15-kernel.md "15. Kernel configuration fragment .cfg"){ #15-kernel-configuration-fragment-cfg } · [16](04-system/16-arm64.md "16. Second architecture and the shared state cache"){ #16-second-architecture-and-the-shared-state-cache } | [M4. Run both images on ARM64](04-system/milestone.md) |
| [5. Workflow and release](05-release/index.md) | [17](05-release/17-devtool.md "17. devtool: edit, build and deploy"){ #17-devtool-edit-build-and-deploy } · [18](05-release/18-sdk.md "18. SDK for application developers"){ #18-sdk-for-application-developers } · [19](05-release/19-sbom.md "19. Manifests, license reports and SBOM"){ #19-manifests-license-reports-and-sbom } · [20](05-release/20-buildroot.md "20. The same product in Buildroot"){ #20-the-same-product-in-buildroot } · [21](05-release/21-errors.md "21. Common errors"){ #21-common-errors } · [22](05-release/22-production.md "22. Development and production configuration"){ #22-optional-development-and-production-configuration } · [23](05-release/23-comparison.md "23. Yocto vs Buildroot"){ #23-yocto-vs-buildroot } · [24](05-release/24-reading.md "24. Further reading"){ #24-further-reading } | [M5. Check the release, SBOM and Buildroot port](05-release/milestone.md) |

## After M5

- [M5.1. Update `udp-listener` without rebuilding the image](05-release/25-updates.md)
- [M5.2. Test the boot with `testimage` and the parser with `ptest`](05-release/26-tests.md)

## Timing

No timings have been recorded yet. Measure hands-on work separately from build time. For each build, record the machine and whether the caches were warm.
