# 9. Services without root

**Goal:** Verify the running receiver’s identity.

**Time:** [UID check](../index.md#timing) · no build

**Requires:** [8. Dependencies, `PACKAGECONFIG`, `-dev` and `-dbg` packages](08-packages.md)

## Steps

The service reads network data. Running as root, a bug in it exposes the whole system.
The image also needs a person to log in without root.

The repository uses two ways to create users.

### A system user from a recipe (`useradd` class)

```bitbake
inherit useradd

USERADD_PACKAGES = "${PN}"
USERADD_PARAM:${PN} = "--system --no-create-home --shell /sbin/nologin --user-group udp-listener"
```

The user and the group `udp-listener` exist in the image before the service starts.
The unit runs the program as that user with `User=` and `Group=`.

### A login user from the image (`extrausers` class)

`przestaw-image.bb` creates the user `operator`:

```bitbake
inherit core-image extrausers

EXTRA_USERS_PARAMS = " \
    useradd -m -g users -s /bin/sh operator; \
"
```

The password of `operator` is locked.
The comment in the image recipe shows how to set a hashed password with `usermod -p`.

The system already has an `operator` group. `-g users` selects an existing primary group rather than trying to create one named after the account.

### A dynamic user from systemd

The new services in chapters 10 and 11 use `DynamicUser=yes`.
systemd allocates a user ID when the service starts and frees it when the service stops.
No recipe has to create that user.
`DynamicUser=yes` also mounts most of the file system read-only for the service.
`ReadWritePaths=` opens chosen paths again.

### Shared group for the FIFO

The FIFO in [lesson 10](../03-product/10-fifo.md) belongs to the group `trading`.
The writer services join it with `SupplementaryGroups=trading`.
`operator` joins it through `EXTRA_USERS_PARAMS`.

Mode `0750` lets the group traverse the directory but not replace the pipe. `0660` lets **every** group member read and write, including `operator`. Only use this layout for a trusted operator.

Check the users in the running `przestaw-image`:

```text
# id udp-listener
# id operator
```

<!-- OUTPUT: id udp-listener; id operator (guest) -->

`udp-listener` runs as the user `udp-listener`, not as `root`.

**Buildroot comparison (not a Yocto step).**
Packages create users in `<PKG>_USERS`, as in [lesson 5](../02-service/05-receiver.md).
The board adds login users in a users table, `buildroot-external/board/przestaw/users_table.txt`:

```text
operator -1 operator -1 * /home/operator /bin/sh - Operator account
```

`BR2_ROOTFS_USERS_TABLES` points to that file.

## Check

In QEMU:

```bash
pid=$(systemctl show -p MainPID --value udp-listener) && test "$pid" -gt 0 && grep '^Uid:' "/proc/$pid/status" && id -u udp-listener
```

The effective UID (second number) matches the service account and is not zero.

## Pitfalls

User= alone does not create the account. [Common errors](../05-release/21-errors.md).

---

[Previous](08-packages.md) · [Module](index.md) · [Course map](../index.md) · [Next](milestone.md)
