# 18. SDK for application developers

**Goal:** Cross-compile the collector outside BitBake.

**Time:** [cross-compilation](../index.md#timing) · time the build separately

**Requires:** [17. `devtool`: edit, build and deploy](17-devtool.md)

## Steps

An application developer wants to build `quote-collector` with the same compiler and libraries as the image.
That person does not run BitBake.

The SDK (software development kit) is a self-installing script.
It contains the cross compiler and a sysroot with the libraries and headers of the image.

Build the SDK for the standalone image:

```bash
kas shell kas-qemuarm64.yml:kas/trading-standalone.yml -c "bitbake trading-standalone-image -c populate_sdk"
ls build/tmp/deploy/sdk/
```

<!-- OUTPUT: ls build/tmp/deploy/sdk/ -->

The directory contains an installer that ends in `.sh`.

Open a clean shell in the repository. Select exactly one ARM64 installer from the listing. Source its environment only in this shell. The native sysroot holds tools that run on the host. The target sysroot holds the headers and libraries that must match the guest.

```bash
read -r -p 'SDK installer path: ' installer
sh "$installer" -d "$HOME/sdk/trading-arm64" -y
. "$HOME"/sdk/trading-arm64/environment-setup-*
echo "$CXX"
echo "$OECORE_NATIVE_SYSROOT"
echo "$SDKTARGETSYSROOT"
test -r "$SDKTARGETSYSROOT/usr/include/curl/curl.h"
cmake -S meta-przestaw/recipes-trading/quote-collector/files -B build-sdk-arm64 \
  -DCMAKE_TOOLCHAIN_FILE="$OECORE_NATIVE_SYSROOT/usr/share/cmake/OEToolchainConfig.cmake"
cmake --build build-sdk-arm64
grep -i 'curl.*:.*=' build-sdk-arm64/CMakeCache.txt
file build-sdk-arm64/quote-collector
```

<!-- OUTPUT: file build-sdk-arm64/quote-collector -->

Check for an AArch64 ELF and libcurl paths under the target sysroot. If the toolchain file is missing, add `TOOLCHAIN_HOST_TASK:append = " nativesdk-cmake"` to the SDK configuration. If headers are missing, use the package from [lesson 8](../02-service/08-packages.md) in `TOOLCHAIN_TARGET_TASK:append`. Regenerate and reinstall the SDK before retrying in a clean build directory.

## Check

```bash
file build-sdk-arm64/quote-collector
```

Check for AArch64 ELF.

## Pitfalls

Do not reuse a native CMake cache. [Common errors](../05-release/21-errors.md).

---

[Previous](17-devtool.md) · [Module](index.md) · [Course map](../index.md) · [Next](19-sbom.md)
