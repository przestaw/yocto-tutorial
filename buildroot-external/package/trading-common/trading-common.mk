TRADING_COMMON_VERSION = 1.0
TRADING_COMMON_SITE = $(BR2_EXTERNAL_PRZESTAW_PATH)/../meta-przestaw/recipes-trading/trading-common/files
TRADING_COMMON_SITE_METHOD = local
TRADING_COMMON_LICENSE = MIT
TRADING_COMMON_LICENSE_FILES = LICENSE

define TRADING_COMMON_USERS
	- -1 trading -1 - - - - Trading screen group
endef

define TRADING_COMMON_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/trading.conf $(TARGET_DIR)/usr/lib/tmpfiles.d/trading.conf
endef

$(eval $(generic-package))
