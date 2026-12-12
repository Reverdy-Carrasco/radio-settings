// radio settings v2 — open-field pack for the OP-1 Field.
//
// A card level 6 under PACKS (Shift + COM, T1) with two user-editable options:
//
//   AUTO-SEEK:    TE (stock seek, RSSI threshold 18 dBuV)
//                 MORE (RSSI threshold forced to 8 dBuV, so the seek finds weak stations)
//
//   FORCE SIGNAL: OFF (the Silabs defaults, nothing we add)
//                 AUTO (six FM blend thresholds tuned so the radio blends into stereo on a much
//                       weaker signal — the v1 values)
//                 STEREO (every blend threshold pushed so the chip always blends into stereo)
//                 MONO (every blend threshold pushed the other way: the chip always stays mono)
//
// Both default to the first choice (TE / OFF): the pack installed and un-touched = Field 100 % stock.
//
// Every change takes effect at the next FM power-up (re-open Input -> Radio). Our hook sits at the
// stock FM init at 0x8c0e2a40, which the firmware runs every time the Silabs Si473x is powered up,
// not just at boot. So the user flips an option and simply goes back to the radio page: the firmware
// powers the chip up, calls us, and we read the live option values and apply them before the chip
// is listened to.
//
// The hook is a long call written by the loader over the eight bytes at 0x8c0e2a40. Those eight
// bytes are the two instructions the stock init runs with the chip before the main loop (a
// LDIMMhalf of FM_AGC_OVERRIDE = 0x1502 into R0 and a CALL set_property that writes it). Our
// routine takes them over and begins by replaying that stock write; then it reads the options and
// writes whatever properties the user picked. The firmware's next instruction, a 2-byte 0x6008 at
// 0x8c0e2a48, is not touched: the firmware's init runs on from there when we return.
//
// Needs open-field base 32+ for the options ask (base 44 at time of writing). Patches one firmware
// place (0x8c0e2a40, 8 bytes). All addresses read in OS 1.7.3+0 of the OP-1 Field; the CRC-32 in
// profile.json guards the pack against any other firmware.

#include "build_r6e_card.h"
typedef unsigned int u32;

extern "C" const Op1fCard op1f_card_radio_settings OP1F_NAMED("op1f_card_radio_settings");

// -------------------------------------------------------------------------------------------------
// The firmware's own set_property: builds a Silabs I2C buffer [0x12, 0, propH, propL, valH, valL]
// and sends it. R0 = property number, R1 = value. Safe to call from the main thread (which is
// where the FM init runs). VMA from the reverse of OS 1.7.3+0.
// -------------------------------------------------------------------------------------------------
#define STOCK_SET_PROPERTY ((void (*)(u32, u32))0x8c0e1114u)

// Silabs Si473x FM property numbers.
enum {
    FM_SEEK_TUNE_RSSI_THRESHOLD    = 0x1404,
    FM_AGC_OVERRIDE                = 0x1502,
    FM_BLEND_RSSI_STEREO_THRESHOLD = 0x1700,
    FM_BLEND_RSSI_MONO_THRESHOLD   = 0x1701,
    FM_BLEND_SNR_STEREO_THRESHOLD  = 0x1800,
    FM_BLEND_SNR_MONO_THRESHOLD    = 0x1801,
    FM_BLEND_MULTIPATH_STEREO_THR  = 0x1804,
    FM_BLEND_MULTIPATH_MONO_THR    = 0x1805,
};

// The two user-editable options. Indices into card.asks[0].options, in the recipe's order.
enum { OPT_AUTO_SEEK = 0, OPT_FORCE_SIGNAL = 1 };

// AUTO-SEEK choices (recipe: ["TE", "MORE"]).
enum { SEEK_TE = 0, SEEK_MORE = 1 };

// FORCE SIGNAL choices (recipe: ["OFF", "AUTO", "STEREO", "MONO"]).
enum { SIG_OFF = 0, SIG_AUTO = 1, SIG_STEREO = 2, SIG_MONO = 3 };

// -------------------------------------------------------------------------------------------------
// The hook. Called by the loader's long call at 0x8c0e2a40, on the main thread, every time the
// firmware powers up the Silabs FM chip and runs its init sequence.
// -------------------------------------------------------------------------------------------------
extern "C" void op1f_radio_init_hook() OP1F_NAMED("op1f_radio_init_hook");
extern "C" void op1f_radio_init_hook() {
    // 1. Replay the stock write of FM_AGC_OVERRIDE (= 0x1502, value 0x5501): what the two
    //    instructions we took over did.
    STOCK_SET_PROPERTY(FM_AGC_OVERRIDE, 0x5501);

    // 2. Read our two options. op1f_option returns the stored position (0-255) once the base has
    //    read user/pf/.options on the first frame; before that, it returns the option's `first`
    //    (0 and 0 here, so a negative answer still falls back to the stock behaviour).
    int seek = op1f_option(&op1f_card_radio_settings, OPT_AUTO_SEEK);
    int sig  = op1f_option(&op1f_card_radio_settings, OPT_FORCE_SIGNAL);
    if (seek < 0) seek = SEEK_TE;
    if (sig  < 0) sig  = SIG_OFF;

    // 3. AUTO-SEEK: TE keeps the stock's 18, MORE lowers it to 8 so the seek finds weak stations.
    if (seek == SEEK_MORE) {
        STOCK_SET_PROPERTY(FM_SEEK_TUNE_RSSI_THRESHOLD, 8);
    }

    // 4. FORCE SIGNAL. OFF: leave the Silabs defaults. The other three write all six blend
    //    thresholds, so flipping between them at the next power-up always gets a consistent chip.
    if (sig == SIG_AUTO) {
        // Tuned: blend stereo on a fairly weak signal, drop to mono only on a very weak one.
        STOCK_SET_PROPERTY(FM_BLEND_RSSI_STEREO_THRESHOLD, 16);
        STOCK_SET_PROPERTY(FM_BLEND_RSSI_MONO_THRESHOLD,    8);
        STOCK_SET_PROPERTY(FM_BLEND_SNR_STEREO_THRESHOLD,  10);
        STOCK_SET_PROPERTY(FM_BLEND_SNR_MONO_THRESHOLD,     5);
        STOCK_SET_PROPERTY(FM_BLEND_MULTIPATH_STEREO_THR,  64);
        STOCK_SET_PROPERTY(FM_BLEND_MULTIPATH_MONO_THR,   127);
    } else if (sig == SIG_STEREO) {
        // Everything pushed so the chip always blends stereo whatever the signal.
        STOCK_SET_PROPERTY(FM_BLEND_RSSI_STEREO_THRESHOLD,   0);
        STOCK_SET_PROPERTY(FM_BLEND_RSSI_MONO_THRESHOLD,     0);
        STOCK_SET_PROPERTY(FM_BLEND_SNR_STEREO_THRESHOLD,    0);
        STOCK_SET_PROPERTY(FM_BLEND_SNR_MONO_THRESHOLD,      0);
        STOCK_SET_PROPERTY(FM_BLEND_MULTIPATH_STEREO_THR,  127);
        STOCK_SET_PROPERTY(FM_BLEND_MULTIPATH_MONO_THR,    127);
    } else if (sig == SIG_MONO) {
        // Everything pushed the other way: the chip stays mono whatever the signal.
        STOCK_SET_PROPERTY(FM_BLEND_RSSI_STEREO_THRESHOLD, 127);
        STOCK_SET_PROPERTY(FM_BLEND_RSSI_MONO_THRESHOLD,   127);
        STOCK_SET_PROPERTY(FM_BLEND_SNR_STEREO_THRESHOLD,  127);
        STOCK_SET_PROPERTY(FM_BLEND_SNR_MONO_THRESHOLD,    127);
        STOCK_SET_PROPERTY(FM_BLEND_MULTIPATH_STEREO_THR,    0);
        STOCK_SET_PROPERTY(FM_BLEND_MULTIPATH_MONO_THR,      0);
    }
}
