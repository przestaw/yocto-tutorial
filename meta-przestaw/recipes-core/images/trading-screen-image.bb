SUMMARY = "Trading screen fed by UDP multicast test quotes"

require trading-common.inc

IMAGE_INSTALL += " \
    quote-generator \
    udp-listener \
"
