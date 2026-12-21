QUOTE_SCREEN_VERSION = 1.0
QUOTE_SCREEN_SITE = $(BR2_EXTERNAL_PRZESTAW_PATH)/../meta-przestaw/recipes-trading/quote-screen/files
QUOTE_SCREEN_SITE_METHOD = local
QUOTE_SCREEN_LICENSE = MIT
QUOTE_SCREEN_LICENSE_FILES = LICENSE
QUOTE_SCREEN_DEPENDENCIES = python3 trading-common

define QUOTE_SCREEN_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/quotes.py $(TARGET_DIR)/usr/share/quote-screen/quotes.py
	$(INSTALL) -D -m 0644 $(@D)/quote-screen.py $(TARGET_DIR)/usr/share/quote-screen/quote-screen.py
	mkdir -p $(TARGET_DIR)/usr/bin
	printf '%s\n' '#!/bin/sh' 'exec /usr/bin/python3 /usr/share/quote-screen/quote-screen.py "$$@"' > $(TARGET_DIR)/usr/bin/quote-screen
	chmod 0755 $(TARGET_DIR)/usr/bin/quote-screen
endef

$(eval $(generic-package))
