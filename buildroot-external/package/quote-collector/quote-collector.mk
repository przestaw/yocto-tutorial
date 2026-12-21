QUOTE_COLLECTOR_VERSION = 1.0
QUOTE_COLLECTOR_SITE = $(BR2_EXTERNAL_PRZESTAW_PATH)/../meta-przestaw/recipes-trading/quote-collector/files
QUOTE_COLLECTOR_SITE_METHOD = local
QUOTE_COLLECTOR_LICENSE = MIT
QUOTE_COLLECTOR_LICENSE_FILES = LICENSE
QUOTE_COLLECTOR_DEPENDENCIES = libcurl trading-common

define QUOTE_COLLECTOR_INSTALL_INIT_SYSTEMD
	$(INSTALL) -D -m 0644 $(@D)/lab.pem $(TARGET_DIR)/etc/quote-lab.pem
	$(INSTALL) -D -m 0644 $(@D)/quote-collector.service \
		$(TARGET_DIR)/usr/lib/systemd/system/quote-collector.service
	$(INSTALL) -D -m 0644 $(@D)/quote-collector.default \
		$(TARGET_DIR)/etc/default/quote-collector
endef

$(eval $(cmake-package))
