# Yocto for C++ developers: a quote terminal

We'll use Yocto to build two versions of a Linux quote terminal. In one, a C++ program listens for quotes over UDP multicast. In the other, it fetches them over HTTPS. The same Python program displays prices in both.

We'll start with a minimal x86-64 system. Once the terminal works, we'll build both images for ARM64 too. Each module ends with a lab in QEMU.

## Requirements

The course assumes you're comfortable with C++20, the Linux shell and Git. We'll cover Yocto from scratch and build on Ubuntu 24.04 or 26.04. Check the [host requirements](01-foundations/01-host.md) before the first build.

[przestaw/yocto-tutorial](https://github.com/przestaw/yocto-tutorial/tree/master) · [Start with lesson M1.01](01-foundations/00-quotes.md)

## Course map

| Module | Lab |
| --- | --- |
| [M1. Foundations](01-foundations/index.md)[](01-foundations/00-quotes.md){ #0-where-the-quotes-come-from hidden="hidden" }[](01-foundations/01-host.md){ #1-host-requirements hidden="hidden" }[](01-foundations/02-caches.md){ #2-download-cache-and-shared-state-cache hidden="hidden" }[](01-foundations/03-first-image.md){ #3-first-image-core-image-minimal-and-runqemu hidden="hidden" } | [Boot core-image-minimal in QEMU](01-foundations/milestone.md) |
| [M2. Your layer and application](02-service/index.md)[](02-service/04-layer.md){ #4-your-layer-create-layer-and-layerconf hidden="hidden" }[](02-service/05-receiver.md){ #5-a-recipe-for-the-c-receiver hidden="hidden" }[](02-service/06-licenses.md){ #6-licenses hidden="hidden" }[](02-service/07-systemd.md){ #7-systemd hidden="hidden" }[](02-service/08-packages.md){ #8-dependencies-packageconfig-dev-and-dbg-packages hidden="hidden" }[](02-service/09-users.md){ #9-services-without-root hidden="hidden" } | [Start udp-listener at boot](02-service/milestone.md) |
| [M3. The product](03-product/index.md)[](03-product/10-fifo.md){ #10-exercise-generator-fifo-parser-and-screen hidden="hidden" }[](03-product/11-https.md){ #11-exercise-https-collector-with-libcurl hidden="hidden" }[](03-product/12-images.md){ #12-exercise-two-images-and-their-kas-files hidden="hidden" } | [Display quotes from both feeds](03-product/milestone.md) |
| [M4. System customization](04-system/index.md)[](04-system/13-read-only.md){ #13-option-read-only-root-file-system hidden="hidden" }[](04-system/14-append.md){ #14-changing-a-recipe-from-another-layer-bbappend hidden="hidden" }[](04-system/15-kernel.md){ #15-kernel-configuration-fragment-cfg hidden="hidden" }[](04-system/16-arm64.md){ #16-second-architecture-and-the-shared-state-cache hidden="hidden" } | [Run both images on ARM64](04-system/milestone.md) |
| [M5. Workflow and release](05-release/index.md)[](05-release/17-devtool.md){ #17-devtool-edit-build-and-deploy hidden="hidden" }[](05-release/18-sdk.md){ #18-sdk-for-application-developers hidden="hidden" }[](05-release/19-sbom.md){ #19-manifests-license-reports-and-sbom hidden="hidden" }[](05-release/20-buildroot.md){ #20-the-same-product-in-buildroot hidden="hidden" }[](05-release/21-errors.md){ #21-common-errors hidden="hidden" }[](05-release/22-production.md){ #22-optional-development-and-production-configuration hidden="hidden" }[](05-release/23-comparison.md){ #23-yocto-vs-buildroot hidden="hidden" }[](05-release/24-reading.md){ #24-further-reading hidden="hidden" } | [Check the release, SBOM and Buildroot port](05-release/milestone.md) |

## Optional labs after M5

- [M5.09. Update `udp-listener` without rebuilding the image](05-release/25-updates.md)
- [M5.10. Test the boot with `testimage` and the parser with `ptest`](05-release/26-tests.md)
