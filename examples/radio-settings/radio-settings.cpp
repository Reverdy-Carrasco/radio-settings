// radio settings v12 — open-field pack for the OP-1 Field.
//
// Two user-editable options under Shift+COM, T1, PACKS, radio settings:
//
//   AUTO-SEEK:    TE     stock seek, RSSI threshold 18 dBuV
//                 MORE   RSSI threshold forced to 8, finds weak stations
//
//   FORCE SIGNAL: OFF    stock defaults (pack installed and un-touched = Field
//                        100% stock, no Silabs write beyond the replayed one)
//                 AUTO   STEREO 20 / MONO 10 — more stereo than stock
//                 STEREO STEREO 0  / MONO 0   — always stereo (no fallback)
//                 MONO   STEREO 127/ MONO 127 — always mono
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

enum { OPT_AUTO_SEEK = 0, OPT_FORCE_SIGNAL = 1 };
enum { SEEK_TE = 0, SEEK_MORE = 1 };
enum { SIG_OFF = 0, SIG_AUTO = 1, SIG_STEREO = 2, SIG_MONO = 3 };

extern "C" void op1f_radio_init_hook() OP1F_NAMED("op1f_radio_init_hook");
extern "C" void op1f_radio_init_hook() {
    // Replay the stock instruction our place overwrites: load prop 0x1502
    // (RDS_CONFIG) with value 0x5501.
    STOCK_SET_PROPERTY(RDS_CONFIG, 0x5501);

    int seek = op1f_option(&op1f_card_radio_settings, OPT_AUTO_SEEK);
    int sig  = op1f_option(&op1f_card_radio_settings, OPT_FORCE_SIGNAL);
    if (seek < 0) seek = SEEK_TE;
    if (sig  < 0) sig  = SIG_OFF;

    if (seek == SEEK_MORE) STOCK_SET_PROPERTY(FM_SEEK_TUNE_RSSI_THRESHOLD, 8);

    if (sig != SIG_OFF) {
        u32 stereo_th, mono_th;
        switch (sig) {
          case SIG_AUTO:   stereo_th = 20;  mono_th = 10;  break;
          case SIG_STEREO: stereo_th = 0;   mono_th = 0;   break;
          case SIG_MONO:   stereo_th = 127; mono_th = 127; break;
          default:         stereo_th = 49;  mono_th = 30;  break;  // Silabs defaults
        }
        STOCK_SET_PROPERTY(FM_BLEND_STEREO_THRESHOLD, stereo_th);
        STOCK_SET_PROPERTY(FM_BLEND_MONO_THRESHOLD,   mono_th);
    }
}
