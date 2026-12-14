// radio settings v11 — open-field pack for the OP-1 Field.
//
// REVELATION: the Field's Silabs chip is a Si4720 / Si4721 (FM transceiver,
// confirmed by the TX scan commands in the log: scanning tx 87-108MHz, tx band
// N dBuV, power up fm 3 / 1, etc.). The RDS logs point to Si4721 specifically.
// Our v1..v10 wrote to prop IDs 0x1700..0x1707 and 0x1800..0x1805 that come
// from the Si4704/05 standard datasheet — those props DO NOT EXIST on
// Si4720/21. The chip silently ignored every one of them, which is why no
// FORCE SIGNAL setting ever changed the audio (v8 showed L-R was only noise,
// identical whether FORCE=OFF or STEREO). v9's wrapper call probably errored
// out on the unknown prop IDs and left the bus wedged.
//
// Real Si4720/21 FM RX blend properties (datasheet Si4720/21-B20, section 5):
//   FM_BLEND_STEREO_THRESHOLD   0x1105   default 0x0031 (49 dBµV)
//   FM_BLEND_MONO_THRESHOLD     0x1106   default 0x001E (30 dBµV)
// That's it — two properties, both RSSI-based, no SNR or multipath blend on
// this chip family. Stereo blends in when RSSI >= STEREO threshold and falls
// back to mono when RSSI <= MONO threshold.
//
// Also, the instruction we replace at 0x8c0e2a40 loads prop 0x1502 with value
// 0x5501. On Si4721 that's RDS_CONFIG, not FM_AGC_OVERRIDE as we had assumed.
// 0x5501 enables RDS with a specific block error threshold. The replay below
// is still correct (same prop, same value), the name is just updated.
//
// v11 keeps the safe single hook at 0x8c0e2a40, writes via set_property direct
// (0x8c0e1114, known safe), and finally writes the real blend props.
// FORCE SIGNAL:
//   OFF    stock defaults (we only replay the overwritten instruction)
//   AUTO   blend at ~20 dBµV, mono below ~10 (more stereo than stock)
//   STEREO threshold 0 for both: always stereo, never fall back
//   MONO   threshold 127 for both: never stereo, always mono
// SPORT probe kept for on-air verification; now expected to show real L != R
// divergence (multi-bit) when STEREO is selected on a station with a pilot.

#include "build_r6e_card.h"
typedef unsigned int u32;
typedef int i32;

extern "C" const Op1fCard op1f_card_radio_settings OP1F_NAMED("op1f_card_radio_settings");

static const char LOG_FILE[] = "op1f/radio-settings.cpp";

// Firmware's set_property: builds Silabs I2C buffer [0x12, 0, propH, propL,
// valH, valL] and sends 6 bytes via 0x8c0e105c. Known safe (used since v4).
#define STOCK_SET_PROPERTY ((void (*)(u32, u32))0x8c0e1114u)

enum {
    // Si4721 property IDs — from the Si4720/21-B20 datasheet.
    FM_DEEMPHASIS                  = 0x1100,
    FM_BLEND_STEREO_THRESHOLD      = 0x1105,  // real blend prop (RSSI dBµV)
    FM_BLEND_MONO_THRESHOLD        = 0x1106,
    FM_SEEK_TUNE_SNR_THRESHOLD     = 0x1403,
    FM_SEEK_TUNE_RSSI_THRESHOLD    = 0x1404,
    RDS_CONFIG                     = 0x1502,  // was mis-named "FM_AGC_OVERRIDE"
};

enum { OPT_AUTO_SEEK = 0, OPT_FORCE_SIGNAL = 1 };
enum { SEEK_TE = 0, SEEK_MORE = 1 };
enum { SIG_OFF = 0, SIG_AUTO = 1, SIG_STEREO = 2, SIG_MONO = 3 };

// SPORT0A receive buffers (op1emu audio.md line 597): mic 0/1, line 2/3, FM 4/5.
static i32 volatile* const SPORT_A = (i32 volatile*)0x119015a0u;
static i32 volatile* const SPORT_B = (i32 volatile*)0x11901ba0u;
static u32 volatile* const INPUT_SOURCE = (u32 volatile*)0x11902e48u;

extern "C" void op1f_radio_init_hook() OP1F_NAMED("op1f_radio_init_hook");
extern "C" void op1f_radio_init_hook() {
    // Replay the two instructions our place overwrites: load R0 = 0x1502
    // (RDS_CONFIG on Si4721) and call set_property with R1 already set by
    // the caller to 0x5501 (enable RDS with specific error threshold).
    STOCK_SET_PROPERTY(RDS_CONFIG, 0x5501);

    int seek = op1f_option(&op1f_card_radio_settings, OPT_AUTO_SEEK);
    int sig  = op1f_option(&op1f_card_radio_settings, OPT_FORCE_SIGNAL);
    if (seek < 0) seek = SEEK_TE;
    if (sig  < 0) sig  = SIG_OFF;

    if (seek == SEEK_MORE) STOCK_SET_PROPERTY(FM_SEEK_TUNE_RSSI_THRESHOLD, 8);

    // Two real blend props only — no 0x17xx, no 0x18xx (those don't exist).
    if (sig != SIG_OFF) {
        u32 stereo_th, mono_th;
        switch (sig) {
          case SIG_AUTO:   stereo_th = 20;  mono_th = 10;  break;  // more stereo
          case SIG_STEREO: stereo_th = 0;   mono_th = 0;   break;  // always stereo
          case SIG_MONO:   stereo_th = 127; mono_th = 127; break;  // always mono
          default:         stereo_th = 49;  mono_th = 30;  break;  // Silabs defaults
        }
        STOCK_SET_PROPERTY(FM_BLEND_STEREO_THRESHOLD, stereo_th);
        STOCK_SET_PROPERTY(FM_BLEND_MONO_THRESHOLD,   mono_th);
    }

    op1f_log(3, LOG_FILE, 1, "radio-settings v11 init hook (Si4721 props): seek=%d sig=%d", seek, sig);
}

// --- SPORT probe: display-thread frame callback ---------------------------

extern "C" void op1f_card_frame(const Op1fFrame* now) OP1F_NAMED("op1f_card_frame");

static unsigned last_probe_ms;  // BSS-zeroed, no C++ static guard.

extern "C" void op1f_card_frame(const Op1fFrame* now) {
    unsigned ms = now->ms;
    unsigned last_ms = last_probe_ms;
    if ((ms - last_ms) < 500u) return;
    last_probe_ms = ms;

    if (*INPUT_SOURCE != 2u) return;

    i32 a_l0 = SPORT_A[0*6 + 4]; i32 a_r0 = SPORT_A[0*6 + 5];
    i32 a_l1 = SPORT_A[1*6 + 4]; i32 a_r1 = SPORT_A[1*6 + 5];
    i32 a_l2 = SPORT_A[2*6 + 4]; i32 a_r2 = SPORT_A[2*6 + 5];
    i32 a_l3 = SPORT_A[3*6 + 4]; i32 a_r3 = SPORT_A[3*6 + 5];
    i32 b_l0 = SPORT_B[0*6 + 4]; i32 b_r0 = SPORT_B[0*6 + 5];

    op1f_log(3, LOG_FILE, 1,
        "sport probe A f0 L=%08x R=%08x  f1 L=%08x R=%08x  f2 L=%08x R=%08x  f3 L=%08x R=%08x  B f0 L=%08x R=%08x",
        a_l0, a_r0, a_l1, a_r1, a_l2, a_r2, a_l3, a_r3, b_l0, b_r0);
}
