UDP_LISTENER_VERSION = 1.0
UDP_LISTENER_SITE = $(BR2_EXTERNAL_PRZESTAW_PATH)/../meta-przestaw/recipes-apps/udp-listener/files
UDP_LISTENER_SITE_METHOD = local
UDP_LISTENER_LICENSE = MIT
UDP_LISTENER_LICENSE_FILES = LICENSE

ifeq ($(BR2_PACKAGE_SYSTEMD),y)
UDP_LISTENER_DEPENDENCIES += systemd
UDP_LISTENER_CONF_OPTS += -DWITH_SYSTEMD=ON
else
UDP_LISTENER_CONF_OPTS += -DWITH_SYSTEMD=OFF
endif

define UDP_LISTENER_USERS
	udp-listener -1 udp-listener -1 * - /sbin/nologin - UDP multicast logger
endef

define UDP_LISTENER_INSTALL_INIT_SYSTEMD
	$(INSTALL) -D -m 0644 $(@D)/udp-listener.service \
		$(TARGET_DIR)/usr/lib/systemd/system/udp-listener.service
endef

$(eval $(cmake-package))
