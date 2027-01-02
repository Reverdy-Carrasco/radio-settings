// radio settings: SHOW RDS. What the station heard sends, on the input screen: its name in ochre over the frequency,
// and its text (radiotext) in a speech bubble over the radio, which fills as the letters come.
//
// The name: the firmware decodes it (PS, 8 characters) into RDS_NAME and sets RDS_VALID; this only reads them.
// The text: the firmware decodes it too but shows it nowhere, empties it each time it begins again and does not say
// when it is another one. So its decoder hands each group it takes to op1f_rds_text_group as well, and its reset, at
// each tune and seek, is counted (radio-settings_tx.s has the stubs). The text is put together here, on the key
// thread, and survives its own repeats: a piece missed once is filled in by the next one.
//
// The bubble, the text and the name are a picture of our own (radio-rds.svg, put together on the unit), drawn by the
// firmware's Screen::draw from an under function (base 73), so the unit's popups stay over it and micline.svg is
// left as it is. With SHOW RDS OFF nothing is loaded, joined or drawn.

#include "build_r6e_card.h"
typedef unsigned int u32;
typedef unsigned char u8;

extern "C" const Op1fCard op1f_card_radio_settings OP1F_NAMED("op1f_card_radio_settings");
extern "C" int op1f_under_join(const Op1fCard*, void (*)(const Op1fFrame*)) OP1F_NAMED("op1f_under_join") __attribute__((weak));

#define SCREEN_DRAW ((void (*)(void*))0x8fc25778u)      // Screen::draw: reads the word at +4, the document
#define INPUT_SOURCE (*(volatile u32*)0x11902e48u)
#define RDS_VALID (*(volatile u8*)0x8401b000u)
#define RDS_NAME ((const volatile u8*)0x8401b0c4u)
#define OCHRE (*(const volatile u32*)0x84c96ae0u)       // the unit's ochre, as the radio's frequency takes it
struct Box { int x_min, x_max, y_min, y_max; };
#define LABEL_BOX ((Box (*)(void*))0x8fc3820cu)          // the box of a label's letters, in 1024ths of a pixel
#define BETWEEN() asm volatile("" : : : "memory")

enum { INPUT_SCREEN = 43, SOURCE_RADIO = 2, NAME_MOST = 8, TEXT_MOST = 64, OPT_RDS = 2, Q = 1024, NEVER = 1 << 30 };
enum { LABEL_KIND = 0x848d4854, LABEL_COLOUR = 0x74 / 4 };                       // the firmware's label: its table, its colour
enum { KEYTOREC, RECORDING, STANDBY, INPUTS, ICONS, TEXTS, PARTS };
static const char* const PART[PARTS] = { "keytorec", "recording", "standby", "inputs", "input_icons", "inputs_texts" };
static const char FILE_NAME[] = "op1f/radio-settings.cpp";

// RDS's own characters from 0x80 (EBU table G0) as the plain letters the unit's font has.
static const char PLAIN[129] = "aaeeiioouuNCSs!Iaaeeiioouuncsgii                                AAEEIIOOUURCSZDLaaeeiioouurcszdlAAAOyYOOPNRCSZTdaaaowyoopnrcszt ";
static char plain(u8 c) { return c >= 0x80 ? PLAIN[c - 0x80] : c < 0x20 || c == 0x7f ? ' ' : (char)c; }

// ---- The text, put together on the key thread. It comes in pieces of four characters (group 2A) or two (2B), each
// with its place; a pair of characters is the smallest. The station flips a flag when it sends another text, or just
// sends it: then three pieces in a row differ from what stands.
struct Heard {
    u32 tuned;                  // the count of resets this text belongs to
    u32 turn;                   // goes up with each new text
    u32 have;                   // a bit for each pair that came
    u32 whole;                  // a whole round brought nothing new: this is all of it
    u32 rounds;                 // how often the station began again
    u8 text[TEXT_MOST];
};
static Heard heard;
static volatile u32 writing;    // odd while `heard` changes
extern "C" volatile u32 op1f_rds_tuned OP1F_NAMED("op1f_rds_tuned");
volatile u32 op1f_rds_tuned = 1;

extern "C" void op1f_rds_text_group(u32 first, u32 second, u32 info) OP1F_NAMED("op1f_rds_text_group");
extern "C" void op1f_rds_text_group(u32 first, u32 second, u32 info) {          // blocks C and D; the low byte of block B, the kind of group above it
    enum { DIFFERENT = 3 };
    static u32 flag, flipped, fresh, news, last, run;
    const u32 now = op1f_rds_tuned, short_one = (info >> 8) & 1u, place = info & 15u, its_flag = (info >> 4) & 1u;
    u8 got[4] = { (u8)(first >> 8), (u8)first, (u8)(second >> 8), (u8)second };
    if (short_one) { got[0] = got[2]; got[1] = got[3]; }
    const u32 count = short_one ? 2 : 4, at = place * count, bits = (short_one ? 1u : 3u) << (at >> 1);

    ++writing;
    BETWEEN();
    if (heard.tuned != now) {
        heard.tuned = now;
        ++heard.turn;
        heard.have = heard.whole = heard.rounds = 0;
        flag = its_flag;
        flipped = fresh = news = last = run = 0;
    }
    if (its_flag != flag) { flag = its_flag; flipped = 1; fresh = 0; run = 0; }
    if (place < last) {                                                           // it begins again
        if (!news && (heard.have & (heard.have + 1u)) == 0) heard.whole = 1;
        news = 0;
        ++heard.rounds;
        if (flipped && ++flipped > 2) flipped = 0;                                // the flag flipped and the text is the same
    }
    last = place;
    int differs = flipped && (heard.have & bits) != bits;                         // the flag says another text, and the piece is new
    for (u32 i = 0; i < count; ++i)
        if ((heard.have >> ((at + i) >> 1) & 1u) && heard.text[at + i] != got[i]) differs = 1;
    if (differs) ++run;
    else if (heard.have & bits) { run = 0; if (!flipped) fresh = 0; }
    fresh |= bits;
    if (differs && (flipped || run >= (u32)DIFFERENT)) {                          // another text: what came since stays
        heard.have &= fresh;
        ++heard.turn;
        heard.rounds = 0;
        flipped = run = 0;
    }
    if (differs || (heard.have & bits) != bits) { news = 1; heard.whole = 0; }
    for (u32 i = 0; i < count; ++i) heard.text[at + i] = got[i];
    heard.have |= bits;
    BETWEEN();
    ++writing;
}

// ---- From here on, the display thread.
static void* picture;           // our picture, 0 until SHOW RDS is first ON
static int tried, joined;
static char name[NAME_MOST + 1];
static void* stock;             // the input screen's document the parts were found in
static void* part[PARTS];

static char line[TEXT_MOST + 1];        // the text as far as it came; what is missing after two rounds stands as dots
static int length, complete, holes;     // its characters; 1: it is all there; 1: dots stand in it
static u32 line_tuned, line_turn;
static int open;                        // the bubble shows: letters came from this station
static int shown;                       // how many of them stand in the bubble
static u32 shown_at;                    // when the last pair came in

enum { U = 32,                                  // a pixel
       VIEW = 315,                              // what the bubble shows of the text, in pixels
       PAIR_EVERY = 120, FIRST = 400, WAIT = 1500,   // milliseconds: a pair of letters, the dots alone before them, a rest before the text runs
       GAP = 5, DOTS = 3, WINDOW = 38, BEFORE = 3 };        // spaces between the text's end and its beginning again
static int place;                               // the text's column at the bubble's left edge, in 32nds of a pixel
static int running;                             // the whole text has been seen: it goes round
static u32 rest_until;
static const char HIDDEN = 'i';
static char window[WINDOW + 1];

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

// Moves a part of ours by x and y 1024ths of a pixel from where the picture has it.
static void shift(void* node, int* home, int x, int y) {
    if (node == 0) return;
    if (home[1] == NEVER) {
        const int* m = (const int*)((const char*)node + 4);
        home[0] = m[6];
        home[1] = m[7];
    }
    const int m[9] = { Q, 0, 0, 0, Q, 0, home[0] + x, home[1] + y, Q };
    op1f_move(node, m);
}

static int text_x;              // where the window's first letter stands, in 32nds from the view's left

static void draw(const Op1fFrame* now) {
    static int bubble_home[2] = { 0, NEVER }, text_home[2] = { 0, NEVER }, name_home[2] = { 0, NEVER };
    if (now->canvas == 0 || picture == 0) return;
    if (now->screen != (u32)INPUT_SCREEN || INPUT_SOURCE != (u32)SOURCE_RADIO || !on() || !find_parts()) return;
    if (visible(part[RECORDING]) || visible(part[STANDBY])) return;              // the sampler's own page
    void* const bubble = op1f_node(picture, "rp_bubble");
    void* const text = op1f_text_node(picture, "rp_text");
    void* const label = op1f_text_node(picture, "rp_station");
    if (bubble == 0 || text == 0) return;
    const int room = open && !visible(part[KEYTOREC]);                                    // the sampler's box stands where the bubble does
    op1f_show(bubble, room);
    op1f_show(text, room);
    if (label) op1f_show(label, name[0] != 0);
    // The unit lifts the icons when the sampler's box is away: ours go with them.
    const int y = down(part[INPUTS]);
    shift(bubble, bubble_home, 0, y + down(part[ICONS]));
    shift(text, text_home, text_x * (Q / U), y + down(part[ICONS]));
    if (label) {
        shift(label, name_home, 0, y + down(part[TEXTS]));
        if (*(const u32*)label == (u32)LABEL_KIND) ((u32*)label)[LABEL_COLOUR] = OCHRE;
    }
    u32 holder[16];
    for (int i = 0; i < 16; ++i) holder[i] = 0;
    holder[1] = (u32)picture;
    SCREEN_DRAW(holder);
}

// Reads the name; 1 when it changed.
static int read_name() {
    char next[NAME_MOST + 1];
    int n = 0, first = 0;
    if (RDS_VALID) {
        for (; n < NAME_MOST; ++n) {
            u8 c = RDS_NAME[n];
            if (c == 0) break;
            next[n] = plain(c);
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

static void empty_bubble() {
    shown = 0;
    running = 0;
    place = NEVER;
}

// Reads the text, its runs of spaces made one: what came without a gap, and after two rounds what came at all.
static void read_text() {
    static Heard seen;
    const u32 before = writing;
    BETWEEN();
    Heard next = heard;
    BETWEEN();
    if ((before & 1u) == 0 && before == writing) seen = next;
    const u32 tuned = op1f_rds_tuned;
    if (tuned != line_tuned) open = 0;
    if (tuned != line_tuned || seen.turn != line_turn) {
        line_tuned = tuned;
        line_turn = seen.turn;
        empty_bubble();
    }
    const int was = complete;
    length = complete = holes = 0;
    int letters = 0;
    if (seen.tuned == tuned) {
        const int patient = seen.rounds < 2;
        int i = 0;
        for (; i < TEXT_MOST && seen.have >> (i >> 1); ++i) {                     // as far as anything came
            if ((seen.have >> (i >> 1) & 1u) == 0) {
                if (patient) break;
                holes = 1;
                line[length++] = '.';
                continue;
            }
            if (seen.text[i] == 0x0d) { complete = 1; break; }
            const char c = plain(seen.text[i]);
            if (c != ' ' || (length > 0 && line[length - 1] != ' ')) line[length++] = c;
            if (c != ' ') ++letters;
        }
        if (i == TEXT_MOST || seen.whole) complete = 1;
        if (holes) complete = 0;
    }
    if (complete) while (length > 0 && line[length - 1] == ' ') --length;
    // It opens with the first letters, stays through a change of text, and goes when the station's text is blank.
    if (letters) open = 1;
    else if (complete || holes) open = 0;
    if (length == 0) complete = 0;
    line[length] = 0;
    if (shown > length) shown = length;
    if (!complete && !holes) running = 0;
    if (complete && !was) op1f_log(3, FILE_NAME, 5, "rds: text '%s'", line);
}

static int ink(const char* letters) {           // how far a few letters reach, from ink to ink, in 1024ths of a pixel
    op1f_text_set(picture, "rp_ruler", letters, 0, OP1F_LEFT);
    void* const ruler = op1f_text_node(picture, "rp_ruler");
    if (ruler == 0) return 0;
    op1f_show(ruler, 0);
    const Box box = LABEL_BOX(ruler);
    return box.x_max - box.x_min;
}

// How far letter `at` of the row pushes the one behind it. The font sets some pairs closer, so it is asked of the
// pair, between two letters that are always the same; once, until another pair stands there.
static int step(int at, char letter, char next) {
    static unsigned short pair[TEXT_MOST + GAP + DOTS + 1], far[TEXT_MOST + GAP + DOTS + 1];
    const unsigned short here = (unsigned short)((u8)letter << 8 | (u8)next);
    if (pair[at] != here) {
        const char with[5] = { HIDDEN, letter, next, HIDDEN, 0 }, without[4] = { HIDDEN, next, HIDDEN, 0 };
        const int pixels = (ink(with) - ink(without) + Q / U / 2) / (Q / U);
        far[at] = (unsigned short)(pixels > U ? pixels : U);
        pair[at] = here;
    }
    return far[at];
}

// The bubble in this frame: how many letters stand in it, where they stand, and the ones to be seen.
static void lay_text(u32 ms, u32 passed) {
    if (!open) {
        empty_bubble();
        shown_at = ms + FIRST - PAIR_EVERY;
        return;
    }
    if (shown < length && (int)(ms - shown_at) >= (int)PAIR_EVERY) {
        shown = shown + 2 < length ? shown + 2 : length;
        shown_at = ms;
    }
    const int all = (complete || holes) && shown == length, view = VIEW * U;
    char row[TEXT_MOST + GAP + DOTS + 1];
    int n = 0, width = 0;
    for (; n < shown; ++n) row[n] = line[n];
    if (!all || !complete) for (int i = 0; i < DOTS; ++i) row[n++] = '.';
    row[n] = ' ';
    for (int i = 0; i < n; ++i) width += step(i, row[i], row[i + 1]);
    const int overflow = width - view;
    if (!all || overflow <= 0) {
        running = 0;
        // Centred when it is all there or has not begun; else from the left, pushed on by what comes.
        const int aim = overflow > 0 ? overflow : all || shown == 0 ? overflow >> 1 : 0;
        if (place == NEVER) place = aim;
        int step = (aim - place) >> 1;
        if (step == 0) step = aim - place;
        place += step;
    } else {
        for (int i = 0; i < GAP; ++i, ++n) {
            row[n] = ' ';
            width += step(n, ' ', i + 1 < GAP ? ' ' : row[0]);
        }
        row[n] = row[0];
        if (!running) { running = 1; rest_until = ms + WAIT; }
        else if ((int)(ms - rest_until) >= 0) {
            place += (int)passed;                                                 // a 32nd of a pixel each millisecond
            if (place >= width) { place = 0; rest_until = ms + WAIT; }
        } else if (place > 0 && place != overflow) {                              // the dots went: the end stands at the right
            int step = (overflow - place) >> 3;
            place = step == 0 ? overflow : place + step;
        }
    }
    int x = -place, i = 0, k = 0;
    for (; i < n; ++i) {
        const int far = step(i, row[i], row[i + 1]);
        if (x + far > 0) break;
        x += far;
    }
    char next[WINDOW + 1];
    int at = x;
    if (x <= 0) {                                                                 // a label begins at its first letter's ink, which differs
        next[k++] = HIDDEN;                                                       // from letter to letter: one and the same stands in front,
        x -= BEFORE * U;                                                          // outside the view, where the picture covers it
    }
    while (k < WINDOW && at < view) {
        if (i == n) { if (!running) break; i = 0; }
        next[k++] = row[i];
        at += step(i, row[i], row[i + 1]);
        ++i;
    }
    next[k] = 0;
    text_x = x;
    int changed = 0;
    for (int j = 0; j <= k; ++j) if (window[j] != next[j]) { window[j] = next[j]; changed = 1; }
    if (changed) op1f_text_set(picture, "rp_text", window, 4096, OP1F_LEFT);
}

void radio_settings_tx_frame(const Op1fFrame* now);          // radio-settings_tx.cpp
extern "C" void radio_settings_frame(const Op1fFrame* now) OP1F_NAMED("radio_settings_frame");
extern "C" void radio_settings_frame(const Op1fFrame* now) {
    static u32 was;
    radio_settings_tx_frame(now);
    if (now->screen != (u32)INPUT_SCREEN || !on()) return;
    if (!tried) {
        tried = 1;
        if (&op1f_under_join == 0) { op1f_log(2, FILE_NAME, 1, "rds: needs base 73 or later"); return; }
        picture = op1f_picture(&op1f_card_radio_settings, "radio-rds.svg");
        empty_bubble();
        if (picture) {                                                            // the three places of text become labels, empty, before they are drawn
            ink(" ");
            op1f_text_set(picture, "rp_text", " ", 0, OP1F_LEFT);
            op1f_text_set(picture, "rp_station", " ", 0, OP1F_CENTRE);
        }
    }
    if (picture == 0) return;
    if (!joined) joined = op1f_under_join(&op1f_card_radio_settings, draw);
    if (INPUT_SOURCE != (u32)SOURCE_RADIO) return;
    if (read_name()) {
        if (name[0]) op1f_text_set(picture, "rp_station", name, 0, OP1F_CENTRE);
        op1f_log(3, FILE_NAME, 2, "rds: name '%s'", name);
    }
    u32 passed = now->ms - was;
    was = now->ms;
    if (passed > 100) passed = 100;
    read_text();
    lay_text(now->ms, passed);
}
