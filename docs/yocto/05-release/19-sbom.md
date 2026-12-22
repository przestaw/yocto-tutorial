# M5.03. Manifests, license reports and SBOM

Return to a terminal with kas where you haven't loaded the SDK environment. We'll use three reports to identify the packages in each image, their versions and their licenses:

| Report | Content |
| --- | --- |
| `*.manifest` next to the image | one line per package: name, architecture, version |
| `license.manifest` | package, version, recipe and license for every package in the image |
| SPDX 3.0 documents | SBOM (software bill of materials) in SPDX JSON format |

Since 6.0, Yocto writes SPDX 3.0 only. SPDX 2.2 output is gone.

Find the reports of `trading-screen-image`:

```bash
find build/tmp/deploy -name 'trading-screen-image*manifest*'
find build/tmp/deploy/licenses -name license.manifest -path '*trading-screen-image*'
find build/tmp/deploy -name 'trading-screen-image*.spdx.json'
```

<!-- OUTPUT: find build/tmp/deploy -name 'trading-screen-image*manifest*' ... -->

The image SBOM lives in `tmp/deploy/images/MACHINE/`. The loop below looks up the manifest name and directory for each variant on both architectures. It reads existing files, so you may be comparing builds from M3 and M4. If one of the images is missing, the loop stops there. To compare a single release, build all four images from the same revision first.

```bash
(
for machine in qemux86-64 qemuarm64; do
  cfg=kas.yml
  if [ "$machine" = qemuarm64 ]; then cfg=kas-qemuarm64.yml; fi
  for variant in screen standalone; do
    image="trading-$variant-image"
    kas shell "$cfg:kas/trading-$variant.yml" -c "
      dir=\$(bitbake-getvar -r $image --value DEPLOY_DIR_IMAGE) &&
      name=\$(bitbake-getvar -r $image --value IMAGE_LINK_NAME) &&
      grep -E '^(udp-listener|quote-generator|quote-collector|quote-screen|trading-common) ' \"\$dir/\$name.manifest\"" || exit 1
  done
done
)
```

<!-- OUTPUT: package lists from all four image manifests -->

Both images need `quote-screen` and `trading-common`. The feed determines the rest: only `screen` needs `udp-listener` and `quote-generator`, while only `standalone` needs `quote-collector`.

Now locate the SBOMs for those images:

```bash
find build/tmp/deploy/images -name 'trading-*.spdx.json'
```

Match the report to the current image and machine. Older reports may still be present.

## Changes between builds: `buildhistory`

To compare successive images, enable `buildhistory`. It records information about the image contents in a Git repository after each build. Add this block under the existing `local_conf_header:` key in `kas.yml`:

```yaml
  buildhistory: |
    INHERIT += "buildhistory"
    BUILDHISTORY_COMMIT = "1"
```

Build the image, change the package selection and build it again. Compare the two versions:

```bash
kas shell kas.yml:kas/trading-screen.yml -c "buildhistory-diff"
```

<!-- OUTPUT: kas shell kas.yml:kas/trading-screen.yml -c "buildhistory-diff" -->

The output lists added and removed packages and changes in their size or version.

**Buildroot (not a Yocto step)**

Next we'll build the same terminal with Buildroot. There, `make legal-info` writes the manifest, license texts and source archives to `output/legal-info/`, while `make show-info` prints package data as JSON.

---

[Previous](18-sdk.md) · [Module](index.md) · [Course map](../index.md) · [Next](20-buildroot.md)
