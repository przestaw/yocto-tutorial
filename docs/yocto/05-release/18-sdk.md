# M5.02. SDK for application developers

We'll build `quote-collector` outside BitBake using the same compiler and libraries we used for the image.

An application developer can do this with a software development kit (SDK). We'll supply it as a script that installs the cross compiler, libraries and headers.

Build the SDK for the standalone image:

```bash
kas shell kas-qemuarm64.yml:kas/trading-standalone.yml -c "bitbake trading-standalone-image -c populate_sdk"
ls build/tmp/deploy/sdk/
```

<!-- OUTPUT: ls build/tmp/deploy/sdk/ -->

Look for an installer ending in `.sh`.

Open a clean shell in the repository. When prompted, enter the path to one ARM64 installer from the listing. Source its environment only in this shell.

Note the two paths the shell prints. The native sysroot holds tools that run on the host, while the target sysroot holds headers and libraries that must match the guest.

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

Check that the libcurl paths point into the target sysroot and the resulting executable is an AArch64 ELF file.

If the SDK is missing a tool or headers, add a separate `sdk:` block under `local_conf_header:` in `kas.yml`. The ARM64 configuration includes this file. Add only the lines you need:

```yaml
  sdk: |
    TOOLCHAIN_HOST_TASK:append = " nativesdk-cmake"
    TOOLCHAIN_TARGET_TASK:append = " curl-dev"
```

The first line adds the CMake toolchain file, the second the curl headers. Check the name of the header package as in [lesson M2.05](../02-service/08-packages.md). Keep the leading space inside the quotes: `:append` doesn't insert a separator. Regenerate and reinstall the SDK, then retry in a clean build directory.

The SDK shows what we compile against. The manifests in the next lesson show what actually ended up in the image.

---

[Previous](17-devtool.md) · [Module](index.md) · [Course map](../index.md) · [Next](19-sbom.md)
