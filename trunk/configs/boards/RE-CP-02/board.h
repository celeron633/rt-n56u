/* JDCloud RE-CP-02: OpenWrt mt7621_jdcloud_re-cp-02.dts hardware layout. */
#define BOARD_PID               "RE-CP-02"
#define BOARD_NAME              "RE-CP-02"
#define BOARD_DESC              "JDCloud RE-CP-02 Wireless Router"
#define BOARD_VENDOR_NAME       "JDCloud"
#define BOARD_VENDOR_URL        "https://www.jdcloud.com/"
#define BOARD_MODEL_URL         "https://www.jdcloud.com/"
#define BOARD_BOOT_TIME         30
#define BOARD_FLASH_TIME        120
#define BOARD_GPIO_BTN_RESET    18
#define BOARD_GPIO_BTN_WPS      15
#undef  BOARD_GPIO_LED_ALL
#undef  BOARD_GPIO_LED_WIFI
#define BOARD_GPIO_LED_POWER    7 /* blue, active low */
#define BOARD_GPIO_LED_WAN      8 /* green, active low */
#define BOARD_GPIO_LED_UNUSED   6 /* turn off U-Boot's red recovery indicator */
#undef  BOARD_GPIO_LED_LAN
#undef  BOARD_GPIO_LED_USB
#undef  BOARD_GPIO_LED_ROUTER
#undef  BOARD_GPIO_PWR_USB_ON
#undef  BOARD_GPIO_PWR_USB
#define BOARD_HAS_5G_11AC       1
#define BOARD_HAS_5G_11AX       1
#define BOARD_HAS_2G_11AX       1
#define BOARD_NUM_ANT_5G_TX     2
#define BOARD_NUM_ANT_5G_RX     2
#define BOARD_NUM_ANT_2G_TX     2
#define BOARD_NUM_ANT_2G_RX     2
#define BOARD_NUM_ETH_LEDS      0
#define BOARD_NUM_ETH_EPHY      4 /* three LAN + one WAN */
#define BOARD_HAS_EPHY_L1000    1
#define BOARD_HAS_EPHY_W1000    1
