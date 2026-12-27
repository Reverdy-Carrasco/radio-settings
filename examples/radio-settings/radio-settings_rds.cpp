// radio settings: RDS. The name of the station heard, in a speech bubble over the radio of the input screen.
//
// The firmware already decodes RDS: once a whole name (PS, 8 characters) has come it copies it to RDS_NAME and sets
// RDS_VALID, and it clears RDS_VALID at each tune and seek. This only reads them.
// The bubble and its text are a picture of our own (radio-rds.svg, put together on the unit), drawn by the
// firmware's Screen::draw from an under function (base 73), so the unit's popups stay over it and micline.svg is
// left as it is. With RDS OFF nothing is loaded, joined or drawn.

#include "build_r6e_card.h"
typedef unsigned int u32;
typedef unsigned char u8;

extern "C" const Op1fCard op1f_card_radio_settings OP1F_NAMED("op1f_card_radio_settings");
extern "C" int op1f_under_join(const Op1fCard*, void (*)(const Op1fFrame*)) OP1F_NAMED("op1f_under_join") __attribute__((weak));

#define SCREEN_DRAW ((void (*)(void*))0x8fc25778u)      // Screen::draw: reads the word at +4, the document
#define INPUT_SOURCE (*(volatile u32*)0x11902e48u)
#define RDS_VALID (*(volatile u8*)0x8401b000u)
#define RDS_NAME ((const volatile u8*)0x8401b0c4u)

enum { INPUT_SCREEN = 43, SOURCE_RADIO = 2, NAME_MOST = 8, OPT_RDS = 2, Q = 1024, NEVER = 1 << 30 };
enum { KEYTOREC, RECORDING, STANDBY, INPUTS, ICONS, PARTS };
static const char* const PART[PARTS] = { "keytorec", "recording", "standby", "inputs", "input_icons" };
static const char FILE_NAME[] = "op1f/radio-settings.cpp";

// RDS's own characters from 0x80 (EBU table G0) as the plain letters the unit's font has.
static const char PLAIN[129] = "aaeeiioouuNCSs!Iaaeeiioouuncsgii                                AAEEIIOOUURCSZDLaaeeiioouurcszdlAAAOyYOOPNRCSZTdaaaowyoopnrcszt ";

static void* bubble;            // our picture, 0 until RDS is first ON
static int tried, joined;
static char name[NAME_MOST + 1];
static int laid;                // the text was set once
static void* stock;             // the input screen's document the parts were found in
static void* part[PARTS];
static int offset = NEVER;      // where the bubble stands, in 1024ths of a pixel
static int home_x, home_y = NEVER;

static int down(void* node) { return node ? ((const int*)((const char*)node + 4))[7] : 0; }
static int visible(void* node) { return node != 0 && ((const u8*)node)[0x5c] != 0; }

static int find_parts() {
    void* now = op1f_screen(INPUT_SCREEN);
    if (now == 0) return 0;
    if (now != stock) {
        stock = now;
        for (int i = 0; i < PARTS; ++i) part[i] = op1f_node(now, PART[i]);
    }
    return 1;
}

static int on() { return op1f_option(&op1f_card_radio_settings, OPT_RDS) == 1; }

static void draw(const Op1fFrame* now) {
    if (now->canvas == 0 || bubble == 0 || !laid || name[0] == 0) return;
    if (now->screen != (u32)INPUT_SCREEN || INPUT_SOURCE != (u32)SOURCE_RADIO || !on() || !find_parts()) return;
    if (visible(part[KEYTOREC]) || visible(part[RECORDING]) || visible(part[STANDBY])) return;   // the sampler's boxes stand there
    u32 holder[16];
    for (int i = 0; i < 16; ++i) holder[i] = 0;
    holder[1] = (u32)bubble;
    SCREEN_DRAW(holder);
}

// The unit lifts the icons when the sampler's box is away: the bubble goes with them.
static void follow() {
    int y = down(part[INPUTS]) + down(part[ICONS]);
    if (y == offset) return;
    void* shape = op1f_node(bubble, "rp_bubble");
    void* text = op1f_text_node(bubble, "rp_name");
    if (shape == 0 || text == 0) return;
    if (home_y == NEVER) {
        const int* m = (const int*)((const char*)text + 4);
        home_x = m[6];
        home_y = m[7];
    }
    int m[9] = { Q, 0, 0, 0, Q, 0, 0, y, Q };
    op1f_move(shape, m);
    m[6] = home_x;
    m[7] = home_y + y;
    op1f_move(text, m);
    offset = y;
}

// Reads the name; 1 when it changed.
static int read_name() {
    char next[NAME_MOST + 1];
    int n = 0, first = 0;
    if (RDS_VALID) {
        for (; n < NAME_MOST; ++n) {
            u8 c = RDS_NAME[n];
            if (c == 0) break;
            next[n] = c >= 0x80 ? PLAIN[c - 0x80] : c < 0x20 || c == 0x7f ? ' ' : (char)c;
        }
        while (n > 0 && next[n - 1] == ' ') --n;
        while (first < n && next[first] == ' ') ++first;
    }
    int changed = 0, i = 0;
    for (; first < n; ++first, ++i)
        if (name[i] != next[first]) { name[i] = next[first]; changed = 1; }
    if (name[i] != 0) { name[i] = 0; changed = 1; }
    return changed;
}

void radio_settings_tx_frame(const Op1fFrame* now);          // radio-settings_tx.cpp
extern "C" void radio_settings_frame(const Op1fFrame* now) OP1F_NAMED("radio_settings_frame");
extern "C" void radio_settings_frame(const Op1fFrame* now) {
    radio_settings_tx_frame(now);
    if (now->screen != (u32)INPUT_SCREEN || !on()) return;
    if (!tried) {
        tried = 1;
        if (&op1f_under_join == 0) { op1f_log(2, FILE_NAME, 1, "rds: needs base 73 or later"); return; }
        bubble = op1f_picture(&op1f_card_radio_settings, "radio-rds.svg");
    }
    if (bubble == 0) return;
    if (!joined) joined = op1f_under_join(&op1f_card_radio_settings, draw);
    if (INPUT_SOURCE != (u32)SOURCE_RADIO || !find_parts()) return;
    if (read_name()) {
        if (name[0]) { op1f_text_set(bubble, "rp_name", name, 0, OP1F_CENTRE); laid = 1; }
        op1f_log(3, FILE_NAME, 2, "rds: name '%s'", name);
    }
    if (laid) follow();
}
