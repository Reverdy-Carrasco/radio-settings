// radio settings v16 — open-field pack for the OP-1 Field.
//
// Four user-editable options (SHOW RDS lives in radio-settings_rds.cpp, RDS OUTPUT in radio-settings_tx.cpp) under Shift+COM, T1, PACKS, radio settings:
//
//   AUTO-SEEK:  STOCK   stock seek, RSSI threshold 18 dBuV
//               MORE    RSSI threshold 8, finds weak stations
//
//   FM MODE:    MONO    stock, nothing written. The firmware itself sets the mono threshold
//                       to 127 at 0x8c0e29f6, which forces mono
//               STEREO  thresholds 0, always stereo
//               AUTO    the chip's own defaults: full stereo from 49 dBuV, full mono below
//                       30 dBuV, a gradual blend between
//
//   SHOW RDS:   OFF / ON
//
//   RDS OUTPUT: OP-1    stock, the name the transmitter sends
//               TAPE    the name of the loaded tape
//
// With the first choices the radio is stock: nothing is written beyond the replayed instruction.
//
// The chip is a Silabs Si4720/Si4721 FM transceiver (confirmed by the stock
// firmware's TX scan commands and RDS processing). The two real blend
// properties on that chip, from the Si4720/21-B20 datasheet, are:
//
//   FM_BLEND_STEREO_THRESHOLD   0x1105   default 0x0031 (49 dBuV)
//   FM_BLEND_MONO_THRESHOLD     0x1106   default 0x001E (30 dBuV)
//
// A single safe hook at 0x8c0e2a40 replays the overwritten instruction
// (set_property on RDS_CONFIG 0x1502 with value 0x5501, identical to stock)
// then writes the two blend thresholds via the firmware's own set_property at
// 0x8c0e1114 (used since v4, known safe). Change takes effect at the next FM
// power-up, i.e. re-enter Input -> Radio; no reboot needed.

#include "build_r6e_card.h"
typedef unsigned int u32;

extern "C" const Op1fCard op1f_card_radio_settings OP1F_NAMED("op1f_card_radio_settings");

// Firmware's set_property: builds a Silabs I2C buffer [0x12, 0, propH, propL,
// valH, valL] and sends 6 bytes via 0x8c0e105c. Known safe since v4.
#define STOCK_SET_PROPERTY ((void (*)(u32, u32))0x8c0e1114u)

enum {
    // Si4720/Si4721 FM RX property IDs — from the Si4720/21-B20 datasheet.
    FM_BLEND_STEREO_THRESHOLD      = 0x1105,
    FM_BLEND_MONO_THRESHOLD        = 0x1106,
    FM_SEEK_TUNE_RSSI_THRESHOLD    = 0x1404,
    RDS_CONFIG                     = 0x1502,
};

enum { OPT_AUTO_SEEK = 0, OPT_FM_MODE = 1 };
enum { SEEK_STOCK = 0, SEEK_MORE = 1 };
enum { FM_MONO = 0, FM_STEREO = 1, FM_AUTO = 2 };

extern "C" void op1f_radio_init_hook() OP1F_NAMED("op1f_radio_init_hook");
extern "C" void op1f_radio_init_hook() {
    // Replay the stock instruction our place overwrites: RDS_CONFIG with 0x5501.
    STOCK_SET_PROPERTY(RDS_CONFIG, 0x5501);

    if (op1f_option(&op1f_card_radio_settings, OPT_AUTO_SEEK) == SEEK_MORE) STOCK_SET_PROPERTY(FM_SEEK_TUNE_RSSI_THRESHOLD, 8);

    int mode = op1f_option(&op1f_card_radio_settings, OPT_FM_MODE);
    if (mode == FM_STEREO || mode == FM_AUTO) {
        STOCK_SET_PROPERTY(FM_BLEND_STEREO_THRESHOLD, mode == FM_AUTO ? 49 : 0);
        STOCK_SET_PROPERTY(FM_BLEND_MONO_THRESHOLD, mode == FM_AUTO ? 30 : 0);
    }
}
