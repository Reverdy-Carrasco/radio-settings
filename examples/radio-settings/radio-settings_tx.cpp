// radio settings: RDS OUTPUT. The name the FM transmitter sends over RDS: OP-1 (stock) or the loaded tape's.
//
// When the transmission starts, the firmware sends a text as pages of 8 characters (PS), each repeated a few times.
// Two places make it take that text from TX_NAME, which holds the stock text until RDS OUTPUT is TAPE. The display
// thread finds the tape's name; the radio's service, on the key thread, puts it into TX_NAME, and sends it to the
// chip when it changed while the transmitter runs.

#include "build_r6e_card.h"
typedef unsigned int u32;
typedef unsigned char u8;

extern "C" const Op1fCard op1f_card_radio_settings OP1F_NAMED("op1f_card_radio_settings");

struct TapePlace { u32 places, there, loaded; char label[16]; };      // base 79's record of a tape's place
extern "C" int op1f_tape_place(const Op1fCard*, unsigned, const char*, TapePlace*, char*, unsigned) OP1F_NAMED("op1f_tape_place") __attribute__((weak));

#define STOCK_SET_PROPERTY ((void (*)(u32, u32))0x8c0e1114u)
#define STOCK_SEND ((int (*)(u32, const u8*, u32, u8*))0x8c0e105cu)   // bytes, command, answer's bytes, answer
#define STOCK_TAPE_INDEX ((int (*)())0x8fc219a8u)                    // the loaded tape's place, -1 for none
#define RADIO_MODE (*(volatile u32*)0x8401b004u)                     // 1: transmitter
#define RADIO_JOB (*(volatile u8*)0x8401b012u)                       // not 0: a job of the radio's is still to run
#define RADIO_READY (*(volatile u8*)0x8401b013u)                     // 1: its init is done
#define RADIO_TUNING (*(volatile u32*)0x8401b018u)                   // 0: neither tuning nor scanning
#define TX_HAS_RDS (*(volatile u8*)0x8401b034u)

enum { OPT_RDS_OUTPUT = 3, PAGE = 8, PAGES = 4, ROOM = PAGE * PAGES + 4, TX_RDS_PS = 0x36, TX_RDS_PS_MESSAGE_COUNT = 0x2c05 };
static const char FILE_NAME[] = "op1f/radio-settings.cpp";

extern "C" char op1f_radio_tx_name[ROOM] OP1F_NAMED("op1f_radio_tx_name") __attribute__((aligned(4)));
char op1f_radio_tx_name[ROOM] = "OP-1";

static char next[ROOM] = "OP-1";                 // the display thread's; the key thread reads it while `waiting`
static volatile u32 waiting;
static int unsent;                               // the key thread's: TX_NAME changed while the transmitter ran

extern "C" void op1f_radio_tx_service() OP1F_NAMED("op1f_radio_tx_service");
extern "C" void op1f_radio_tx_service() {
    if (waiting) {
        for (int i = 0; i < ROOM; ++i) op1f_radio_tx_name[i] = next[i];
        asm volatile("" : : : "memory");
        waiting = 0;
        unsent = 1;
    }
    if (!unsent || RADIO_JOB != 0) return;
    if (RADIO_MODE != 1) { unsent = 0; return; }                      // off or receiving: the next start sends it
    if (RADIO_READY != 1 || RADIO_TUNING != 0) return;
    unsent = 0;
    if (TX_HAS_RDS == 0) return;
    int length = 0;
    while (op1f_radio_tx_name[length]) ++length;
    u32 pages = (u32)(length + PAGE - 1) >> 3;
    for (u32 part = 0; part < pages * 2; ++part) {
        u8 command[8] __attribute__((aligned(4)));
        u8 answer[4];
        command[0] = TX_RDS_PS;
        command[1] = (u8)part;
        for (int i = 0; i < 4; ++i) {
            int at = (int)part * 4 + i;
            command[2 + i] = at < length ? (u8)op1f_radio_tx_name[at] : ' ';
        }
        STOCK_SEND(6, command, 1, answer);
    }
    STOCK_SET_PROPERTY(TX_RDS_PS_MESSAGE_COUNT, pages);
}

// The label as pages of 8, cut between words where it can be. Every page is filled up with spaces.
static void lay(char* out, const char* label) {
    int page = 0, column = 0, i = 0;
    while (label[i] == ' ') ++i;
    while (label[i] && page < PAGES) {
        int word = 0;
        while (label[i + word] && label[i + word] != ' ') ++word;
        if (column && column + 1 + word > PAGE) {                     // it does not fit behind what stands there
            while (column < PAGE) out[page * PAGE + column++] = ' ';
            column = 0;
            if (++page == PAGES) break;
        }
        if (column) out[page * PAGE + column++] = ' ';
        for (; word > 0 && page < PAGES; --word) {
            char c = label[i++];
            out[page * PAGE + column++] = c < 0x20 || c > 0x7e ? ' ' : c;
            if (column == PAGE && (word > 1 || label[i])) { column = 0; ++page; }
        }
        while (label[i] == ' ') ++i;
    }
    if (page < PAGES && column) {
        while (column < PAGE) out[page * PAGE + column++] = ' ';
        ++page;
    }
    out[page * PAGE] = 0;
}

static int same(const char* a, const char* b) {
    int i = 0;
    while (a[i] && a[i] == b[i]) ++i;
    return a[i] == b[i];
}

static int option_was, tape_was = -2;
static u32 screen_was, disk_was, look, said;

void radio_settings_tx_frame(const Op1fFrame* now);
void radio_settings_tx_frame(const Op1fFrame* now) {
    int option = op1f_option(&op1f_card_radio_settings, OPT_RDS_OUTPUT) == 1;
    if (!option && !option_was) return;                               // stock: nothing is read or changed
    char text[ROOM];
    if (!option) {
        if (waiting) return;
        text[0] = 'O'; text[1] = 'P'; text[2] = '-'; text[3] = '1'; text[4] = 0;
        option_was = 0;
        tape_was = -2;
    } else {
        // The name is read again when another tape is loaded, and after the screens and the disk mode that can rename one.
        int tape = STOCK_TAPE_INDEX();
        if (!option_was || tape != tape_was || now->screen != screen_was || now->disk != disk_was) look = 1;
        option_was = 1;
        tape_was = tape;
        screen_was = now->screen;
        disk_was = now->disk;
        if (!look || waiting || now->disk || tape < 0) return;
        if (&op1f_tape_place == 0) {
            if (!said) { said = 1; op1f_log(2, FILE_NAME, 3, "rds output: needs base 79 or later"); }
            return;
        }
        TapePlace here;
        int got = op1f_tape_place(&op1f_card_radio_settings, (u32)tape, 0, &here, 0, 0);
        if (got == OP1F_NOT_NOW) return;                              // asked again at the next frame
        look = 0;
        if (got < 0 || !here.there) return;
        lay(text, here.label);
        if (text[0] == 0) return;
    }
    if (same(text, next)) return;
    for (int i = 0; i < ROOM; ++i) { next[i] = text[i]; if (text[i] == 0) break; }
    asm volatile("" : : : "memory");                                // the name stands before the word that says so
    waiting = 1;
    op1f_log(3, FILE_NAME, 4, "rds output: '%s'", next);
}
