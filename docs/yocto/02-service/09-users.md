# M2.06. Services without root

The receiver doesn't need root privileges to process network data. Running it as root would put the whole system at risk if something went wrong. We'll check that it runs under its own account and see how that differs from the operator's login account.

## A system user from a recipe (`useradd` class)

The service account should come with the package, so we define it in the receiver recipe:

```bitbake
inherit useradd

USERADD_PACKAGES = "${PN}"
USERADD_PARAM:${PN} = "--system --no-create-home --shell /sbin/nologin --user-group udp-listener"
```

The user and the group `udp-listener` exist in the image before the service starts.
The unit runs the program as that user with `User=` and `Group=`.

## A login user from the image (`extrausers` class)

The login account doesn't belong to the receiver package. Instead the image recipe `przestaw-image.bb` creates `operator`:

```bitbake
inherit core-image extrausers

EXTRA_USERS_PARAMS = " \
    useradd -m -g users -s /bin/sh operator; \
"
```

The `operator` password is locked by default. A comment in the image recipe shows how to set a password hash with `usermod -p`.

The system already has an `operator` group. `-g users` selects an existing primary group rather than trying to create one named after the account.

## A dynamic user from systemd

Not every service needs a permanent account. In M3.01 and M3.02 we'll set `DynamicUser=yes` so systemd allocates a user ID when the service starts and frees it when the service stops. There's no account to create in the recipe.

With `DynamicUser=yes`, most of the filesystem is read-only for the service. `ReadWritePaths=` allows writes at selected paths.

## Shared group for the FIFO

In the next module several accounts will need access to the same named pipe. The FIFO in [lesson M3.01](../03-product/10-fifo.md) belongs to the group `trading`. The writer services join it with `SupplementaryGroups=trading`, while `operator` joins through `EXTRA_USERS_PARAMS`.

Mode `0750` lets the group traverse the directory but not replace the pipe. `0660` lets **every** group member read and write, including `operator`. Only use this layout for a trusted operator.

Back in the M2 guest running `przestaw-image`, check both accounts:

```text
# id udp-listener
# id operator
```

<!-- OUTPUT: id udp-listener; id operator (guest) -->

The commands show the user ID and groups for `udp-listener` and `operator` respectively. The existence of a service account doesn't prove the receiver runs under it rather than as `root`.

In QEMU, compare the process user ID (UID) with the service account UID:

```text
# pid=$(systemctl show -p MainPID --value udp-listener) && test "$pid" -gt 0 && grep '^Uid:' "/proc/$pid/status" && id -u udp-listener
```

The second number is the effective UID. It should be nonzero and match the last command's result. You'll repeat this check just after boot in the lab.

**Buildroot (not a Yocto step)**

Packages create users in `<PKG>_USERS`, as in [lesson M2.02](../02-service/05-receiver.md).
The board adds login users in a users table, `buildroot-external/board/przestaw/users_table.txt`:

```text
operator -1 operator -1 * /home/operator /bin/sh - Operator account
```

`BR2_ROOTFS_USERS_TABLES` points to that file.

---

[Previous](08-packages.md) · [Module](index.md) · [Course map](../index.md) · [Next](milestone.md)
