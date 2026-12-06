/*
 * Author: andip71, 01.09.2017
 *
 * Version 1.2.0
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#define BOEFFLA_WL_BLOCKER_VERSION	"1.2.0"

/*
 * Default block list. Portable across MTK/QCOM: every entry is either
 * vendor-namespaced (inert where the SoC differs) or a BT/USB/IPA idle
 * wakelock.
 * No alarmtimer/[timerfd] -- those break RTC alarms and their numbering
 * is not portable. No input/i2c/spi nodes -- those break wake-on-touch.
 * No modem keep-alive (mtk_md, mtk_md_wl) -- the 5G modem requires the
 * link to stay up through idle; blocking it drops the data connection.
 * WLAN scan, roam, WoW, multicast and rx wakelocks stay unblocked to avoid
 * off-channel dwell timeouts and intermittent WiFi disconnects/stalls.
 * BT transport locks (4a8c000.qcom,qup_uart, hal_bluetooth_lock, btsdio_wl)
 * stay unblocked to avoid screen-off A2DP/SCO crackling and drops.
 * Per-device offenders go in the runtime sysfs 'wakelock_blocker' node.
 */
#define LIST_WL_DEFAULT \
	"DIAG_WS;" \
	"4e00000.ssusb;" \
	"IPA_WS;IPA_CLIENT_APPS_WAN_CONS;IPA_CLIENT_APPS_WAN_LOW_LAT_CONS;" \
	"IPA_CLIENT_APPS_LAN_CONS;rmnet_ipa%d;rmnet_ctl;RMNET_SHS"

#define LENGTH_LIST_WL				1024
/* Both lists are sysfs-writable, so both get the full capacity. Deriving this
 * from strlen(LIST_WL_DEFAULT) is not a constant expression and capped any
 * replacement at the compiled default's length. */
#define LENGTH_LIST_WL_DEFAULT			LENGTH_LIST_WL
/* ";default;user;" -- three delimiters plus the terminator. */
#define LENGTH_LIST_WL_SEARCH			(LENGTH_LIST_WL_DEFAULT + LENGTH_LIST_WL + 4)
