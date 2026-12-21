# 19. Manifests, license reports and SBOM

**Goal:** Match the package list and SPDX report to an image.

**Time:** [manifest comparison](../index.md#timing) · time the build separately

**Requires:** [18. SDK for application developers](18-sdk.md)

## Steps

You need to know exactly what is in an image: packages, versions and licenses.
A customer or an auditor asks for this list.

Yocto writes three kinds of reports for every image:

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

The image SBOM belongs in `tmp/deploy/images/MACHINE/`. Use the build metadata to select the manifest rather than guessing the timestamp.

For each build, check the manifest for that exact image.

```bash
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

```

<!-- OUTPUT: package lists from all four image manifests -->

Both images need `quote-screen` and `trading-common`. Only `screen` needs `udp-listener` and `quote-generator`. Only `standalone` needs `quote-collector`.

### Changes between builds: `buildhistory`

`buildhistory` stores the image content in a Git repository after every build.
Add it to `local_conf_header`:

```yaml
local_conf_header:
  buildhistory: |
    INHERIT += "buildhistory"
    BUILDHISTORY_COMMIT = "1"
```

After two builds, compare them:

```bash
kas shell kas.yml:kas/trading-screen.yml -c "buildhistory-diff"
```

<!-- OUTPUT: kas shell kas.yml:kas/trading-screen.yml -c "buildhistory-diff" -->

The output lists added and removed packages and changes in their size or version.

**Buildroot comparison (not a Yocto step).**
`make legal-info` writes `output/legal-info/` with the manifest, license texts and source archives.
`make show-info` prints package data as JSON.

## Check

```bash
find build/tmp/deploy/images -name 'trading-*.spdx.json'
```

Find a report for the selected machine and image.

## Pitfalls

An older report can survive a rebuild. [Common errors](../05-release/21-errors.md).

---

[Previous](18-sdk.md) · [Module](index.md) · [Course map](../index.md) · [Next](20-buildroot.md)
