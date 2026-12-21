SUMMARY = "Minimal systemd image with the udp-listener C++ service"
LICENSE = "MIT"

inherit core-image extrausers

IMAGE_FEATURES += "ssh-server-dropbear"

IMAGE_INSTALL += " \
    udp-listener \
    iproute2 \
"

# Non-root interactive user (password locked by default; set a hashed password
# with `usermod -p '<hash>' operator;` for real deployments).
EXTRA_USERS_PARAMS = " \
    useradd -m -g users -s /bin/sh operator; \
"

# Optional: uncomment to mount the root filesystem read-only at boot.
# IMAGE_FEATURES += "read-only-rootfs"
