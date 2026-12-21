QUOTE_GENERATOR_VERSION = 1.0
QUOTE_GENERATOR_SITE = $(BR2_EXTERNAL_PRZESTAW_PATH)/../meta-przestaw/recipes-trading/quote-generator/files
QUOTE_GENERATOR_SITE_METHOD = local
QUOTE_GENERATOR_LICENSE = MIT
QUOTE_GENERATOR_LICENSE_FILES = LICENSE
QUOTE_GENERATOR_DEPENDENCIES = python3

define QUOTE_GENERATOR_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/quote-generator.py $(TARGET_DIR)/usr/bin/quote-generator
endef

define QUOTE_GENERATOR_INSTALL_INIT_SYSTEMD
	$(INSTALL) -D -m 0644 $(@D)/quote-generator.service $(TARGET_DIR)/usr/lib/systemd/system/quote-generator.service
endef

$(eval $(generic-package))
