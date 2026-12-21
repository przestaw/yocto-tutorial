LICENSE = "MIT"

inherit core-image extrausers features_check

REQUIRED_DISTRO_FEATURES = "systemd"

IMAGE_FEATURES += "ssh-server-dropbear"

IMAGE_INSTALL += " \
    quote-screen \
    iproute2 \
"

EXTRA_USERS_PARAMS = " \
    useradd -m -g users -s /bin/sh -G trading operator; \
"

# Optional: mount the root filesystem read-only (see below).
# IMAGE_FEATURES += "read-only-rootfs"
