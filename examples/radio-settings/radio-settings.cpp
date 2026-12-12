// radio settings v4 — open-field pack for the OP-1 Field.
//
// Back to the single safe hook at 0x8c0e2a40 after v3's second hook (on configure_fm_blend)
// crashed with ADI_EXC_0 (set_property direct is not safe at that very early Silabs power-up
// point; the stock used a wrapper at 0x8c0d9cc4 that does an I2C-ready check we don't match).
//
// Two user-editable options under Shift+COM, T1, PACKS, radio settings:
//
//   AUTO-SEEK:    TE (stock seek, RSSI threshold 18 dBuV)
//                 MORE (RSSI threshold forced to 8, so the seek finds weak stations)
//
//   FORCE SIGNAL: OFF    (keep the stock values the firmware writes; pack does nothing audible)
//                 AUTO   (blend thresholds tuned so the radio blends stereo on a weaker signal)
//                 STEREO (every blend threshold pushed so the chip always blends stereo)
//                 MONO   (every blend threshold pushed the other way: the chip always stays mono)
//
// Both default to the first choice (TE / OFF): the pack installed and un-touched = Field stock.
// A change takes effect at the next FM power-up (re-enter Input -> Radio).
//
// v4 also writes the complete 0x1700..0x1707 block (what configure_fm_blend wrote stock) in
// addition to the 0x18xx block, in case the Silabs variant on the Field honours one block but not
// the other. And at every FM power-up our hook writes one line to the log through op1f_log:
//   radio-settings init hook: seek=X sig=Y
// so a fresh log tells us the hook runs and with which option values, and confirms that nothing
// else in the stock init writes those blend thresholds after we did.

#include "build_r6e_card.h"
typedef unsigned int u32;

extern "C" const Op1fCard op1f_card_radio_settings OP1F_NAMED("op1f_card_radio_settings");

static const char LOG_FILE[] = "op1f/radio-settings.cpp";

// The firmware's own set_property: builds a Silabs I2C buffer and sends it. R0 = property, R1 = val.
#define STOCK_SET_PROPERTY ((void (*)(u32, u32))0x8c0e1114u)

enum {
    FM_SEEK_TUNE_RSSI_THRESHOLD    = 0x1404,
    FM_AGC_OVERRIDE                = 0x1502,
    // 0x1700..0x1707 block (what the stock configure_fm_blend writes)
    P_17_00 = 0x1700, P_17_01 = 0x1701, P_17_02 = 0x1702, P_17_03 = 0x1703,
    P_17_04 = 0x1704, P_17_05 = 0x1705, P_17_06 = 0x1706, P_17_07 = 0x1707,
    // 0x18xx block (what v1..v3 wrote)
    FM_BLEND_SNR_STEREO_THRESHOLD  = 0x1800,
    FM_BLEND_SNR_MONO_THRESHOLD    = 0x1801,
    FM_BLEND_MULTIPATH_STEREO_THR  = 0x1804,
    FM_BLEND_MULTIPATH_MONO_THR    = 0x1805,
};

enum { OPT_AUTO_SEEK = 0, OPT_FORCE_SIGNAL = 1 };
enum { SEEK_TE = 0, SEEK_MORE = 1 };
enum { SIG_OFF = 0, SIG_AUTO = 1, SIG_STEREO = 2, SIG_MONO = 3 };

extern "C" void op1f_radio_init_hook() OP1F_NAMED("op1f_radio_init_hook");
extern "C" void op1f_radio_init_hook() {
    // Replay what the two overwritten instructions did.
    STOCK_SET_PROPERTY(FM_AGC_OVERRIDE, 0x5501);

    int seek = op1f_option(&op1f_card_radio_settings, OPT_AUTO_SEEK);
    int sig  = op1f_option(&op1f_card_radio_settings, OPT_FORCE_SIGNAL);
    if (seek < 0) seek = SEEK_TE;
    if (sig  < 0) sig  = SIG_OFF;

    if (seek == SEEK_MORE) STOCK_SET_PROPERTY(FM_SEEK_TUNE_RSSI_THRESHOLD, 8);

    if (sig != SIG_OFF) {
        u32 rssi_st, rssi_mo, snr_st, snr_mo, mp_st, mp_mo;
        switch (sig) {
          case SIG_AUTO:
            rssi_st = 16; rssi_mo = 8;   snr_st = 10;  snr_mo = 5;   mp_st = 64;  mp_mo = 127; break;
          case SIG_STEREO:
            rssi_st = 0;  rssi_mo = 0;   snr_st = 0;   snr_mo = 0;   mp_st = 127; mp_mo = 127; break;
          case SIG_MONO:
            rssi_st = 127; rssi_mo = 127; snr_st = 127; snr_mo = 127; mp_st = 0;  mp_mo = 0;   break;
          default:
            rssi_st = 0;  rssi_mo = 0;   snr_st = 0;   snr_mo = 0;   mp_st = 0;  mp_mo = 0;   break;
        }

        // 0x1700..0x1707 block (same RSSI values on 0x1700/01; the rate props 0x1702/03 stay at 1;
        // SNR/multipath fall into 0x1704..0x1707 in this block).
        STOCK_SET_PROPERTY(P_17_00, rssi_st);
        STOCK_SET_PROPERTY(P_17_01, rssi_mo);
        STOCK_SET_PROPERTY(P_17_02, 1);
        STOCK_SET_PROPERTY(P_17_03, 1);
        STOCK_SET_PROPERTY(P_17_04, snr_st);
        STOCK_SET_PROPERTY(P_17_05, snr_mo);
        STOCK_SET_PROPERTY(P_17_06, mp_st);
        STOCK_SET_PROPERTY(P_17_07, mp_mo);

        // 0x18xx block (what v2 wrote; harmless duplicates for the newer Si473x variants).
        STOCK_SET_PROPERTY(FM_BLEND_SNR_STEREO_THRESHOLD, snr_st);
        STOCK_SET_PROPERTY(FM_BLEND_SNR_MONO_THRESHOLD,   snr_mo);
        STOCK_SET_PROPERTY(FM_BLEND_MULTIPATH_STEREO_THR, mp_st);
        STOCK_SET_PROPERTY(FM_BLEND_MULTIPATH_MONO_THR,   mp_mo);
    }

    op1f_log(3, LOG_FILE, 1, "radio-settings init hook: seek=%d sig=%d", seek, sig);
}
