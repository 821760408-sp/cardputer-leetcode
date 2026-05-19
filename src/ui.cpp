#include "ui.h"
#include "leetcode.h"
#include "config.h"

// 240 × 135 full-screen sprite — eliminates flicker on redraw
M5Canvas canvas(&M5Cardputer.Display);

// ── Palette (RGB565) ─────────────────────────────────────────────────────────
static const uint32_t C_BG    = 0x0000;  // black
static const uint32_t C_HDR   = 0x07FF;  // cyan
static const uint32_t C_EASY  = 0x07E0;  // green
static const uint32_t C_MED   = 0xFD20;  // orange
static const uint32_t C_HARD  = 0xF800;  // red
static const uint32_t C_TEXT  = 0xFFFF;  // white
static const uint32_t C_DIM   = 0x7BEF;  // dark grey
static const uint32_t C_BARBG = 0x2104;  // near-black bar background

// ── Primitives ────────────────────────────────────────────────────────────────

static void header(const char* left, const char* right) {
    canvas.fillRect(0, 0, 240, 12, C_HDR);
    canvas.setTextColor(C_BG, C_HDR);
    canvas.setTextSize(1);
    canvas.drawString(left, 2, 2);
    int rw = (int)strlen(right) * 6;
    canvas.drawString(right, 238 - rw, 2);
    canvas.setTextColor(C_TEXT, C_BG);
}

static void hline(int y) {
    canvas.drawFastHLine(0, y, 240, C_DIM);
}

// frac in [0,1]
static void progressBar(int x, int y, int w, int h, float frac, uint32_t col) {
    canvas.fillRect(x, y, w, h, C_BARBG);
    int fill = constrain((int)(frac * (float)w), 0, w);
    if (fill > 0) canvas.fillRect(x, y, fill, h, col);
}

static void footer(int idx, int total) {
    char buf[40];
    snprintf(buf, sizeof(buf), "[%d/%d]  ,/. nav   R refresh", idx + 1, total);
    canvas.setTextColor(C_DIM, C_BG);
    canvas.drawString(buf, 2, 127);
    canvas.setTextColor(C_TEXT, C_BG);
}

// ── Public screens ────────────────────────────────────────────────────────────

void uiInit() {
    canvas.createSprite(M5Cardputer.Display.width(),
                        M5Cardputer.Display.height());
    canvas.setFont(&fonts::Font0);  // 6×8 monospace bitmap font
}

void uiDrawLoading(const char* msg) {
    canvas.fillSprite(C_BG);
    header("ADV-LEETCODE", "...");
    canvas.setTextColor(C_TEXT, C_BG);
    canvas.setTextSize(1);
    canvas.drawString(msg, 10, 60);
    canvas.pushSprite(0, 0);
}

void uiDrawError(const char* msg) {
    canvas.fillSprite(C_BG);
    header("ADV-LEETCODE", "ERROR");
    canvas.setTextColor(C_HARD, C_BG);
    canvas.setTextSize(1);
    canvas.drawString("Failed to load:", 2, 22);
    canvas.drawString(msg, 2, 36);
    canvas.setTextColor(C_DIM, C_BG);
    canvas.drawString("Press R to retry", 2, 58);
    canvas.pushSprite(0, 0);
}

// ── Screen 1: Problems solved ─────────────────────────────────────────────────
void uiDrawStats() {
    canvas.fillSprite(C_BG);

    char title[36];
    snprintf(title, sizeof(title), "@%s", g_lc.username);
    header("ADV-LEETCODE", title);

    canvas.setTextSize(1);

    // Difficulty bars — label(40px) | bar(118px) | count text
    const int BAR_X = 42, BAR_W = 118, BAR_H = 7;

    struct Row { const char* label; int solved, total; uint32_t col; int y; };
    Row rows[] = {
        {"Easy",   g_lc.eSolved, g_lc.eTotal, C_EASY, 18},
        {"Medium", g_lc.mSolved, g_lc.mTotal, C_MED,  34},
        {"Hard",   g_lc.hSolved, g_lc.hTotal, C_HARD, 50},
    };
    for (auto& r : rows) {
        canvas.setTextColor(r.col, C_BG);
        canvas.drawString(r.label, 2, r.y);
        float frac = r.total > 0 ? (float)r.solved / (float)r.total : 0.f;
        progressBar(BAR_X, r.y, BAR_W, BAR_H, frac, r.col);
        canvas.setTextColor(C_TEXT, C_BG);
        char cnt[18];
        snprintf(cnt, sizeof(cnt), "%d/%d", r.solved, r.total);
        canvas.drawString(cnt, BAR_X + BAR_W + 4, r.y);
    }

    hline(63);

    // Total solved + global rank
    canvas.setTextColor(C_TEXT, C_BG);
    char buf[48];
    snprintf(buf, sizeof(buf), "Total: %d",
             g_lc.eSolved + g_lc.mSolved + g_lc.hSolved);
    canvas.drawString(buf, 2, 68);

    if (g_lc.globalRank > 0) {
        snprintf(buf, sizeof(buf), "Rank: #%ld", g_lc.globalRank);
        int rw = (int)strlen(buf) * 6;
        canvas.drawString(buf, 238 - rw, 68);
    }

    hline(80);

    // Streak
    canvas.setTextColor(C_MED, C_BG);
    snprintf(buf, sizeof(buf), "Streak: %d day%s",
             g_lc.streak, g_lc.streak == 1 ? "" : "s");
    canvas.drawString(buf, 2, 85);

    canvas.setTextColor(C_DIM, C_BG);
    snprintf(buf, sizeof(buf), "Active: %d", g_lc.totalActiveDays);
    int rw = (int)strlen(buf) * 6;
    canvas.drawString(buf, 238 - rw, 85);

    hline(97);
    footer(SCR_STATS, SCR_COUNT);
    canvas.pushSprite(0, 0);
}

// ── Screen 2: Recent accepted submissions ─────────────────────────────────────

static const char* langAbbrev(const char* lang) {
    if (!strcmp(lang, "python3"))    return "py3";
    if (!strcmp(lang, "python"))     return "py2";
    if (!strcmp(lang, "cpp"))        return "c++";
    if (!strcmp(lang, "java"))       return "jva";
    if (!strcmp(lang, "javascript")) return "js ";
    if (!strcmp(lang, "typescript")) return "ts ";
    if (!strcmp(lang, "golang"))     return "go ";
    if (!strcmp(lang, "rust"))       return "rs ";
    if (!strcmp(lang, "c"))          return "c  ";
    if (!strcmp(lang, "csharp"))     return "c# ";
    if (!strcmp(lang, "kotlin"))     return "kt ";
    if (!strcmp(lang, "swift"))      return "sw ";
    if (!strcmp(lang, "ruby"))       return "rb ";
    return lang;
}

void uiDrawRecent() {
    canvas.fillSprite(C_BG);

    char title[36];
    snprintf(title, sizeof(title), "@%s", g_lc.username);
    header("RECENT ACCEPTED", title);

    canvas.setTextSize(1);

    if (g_lc.recentCount == 0) {
        canvas.setTextColor(C_DIM, C_BG);
        canvas.drawString("No recent submissions", 2, 55);
    } else {
        for (int i = 0; i < g_lc.recentCount; i++) {
            int y = 16 + i * 19;
            const Submission& s = g_lc.recent[i];

            // Title — truncate to 30 chars (180 px), leaving room for lang badge
            char title_buf[32];
            strncpy(title_buf, s.title, 30);
            title_buf[30] = '\0';

            canvas.setTextColor(C_TEXT, C_BG);
            canvas.drawString(title_buf, 2, y);

            const char* ab = langAbbrev(s.lang);
            canvas.setTextColor(C_HDR, C_BG);
            int lw = (int)strlen(ab) * 6;
            canvas.drawString(ab, 238 - lw, y);

            if (i < g_lc.recentCount - 1) hline(y + 14);
        }
    }

    hline(113);
    footer(SCR_RECENT, SCR_COUNT);
    canvas.pushSprite(0, 0);
}

// ── Screen 3: Activity summary ────────────────────────────────────────────────
void uiDrawActivity() {
    canvas.fillSprite(C_BG);

    char title[36];
    snprintf(title, sizeof(title), "@%s", g_lc.username);
    header("ACTIVITY", title);

    // Large streak counter
    canvas.setTextColor(C_MED, C_BG);
    canvas.setTextSize(3);
    char big[12];
    snprintf(big, sizeof(big), "%d", g_lc.streak);
    canvas.drawString(big, 4, 16);

    int bigW = (int)strlen(big) * 18;  // textSize 3 → 18px/char
    canvas.setTextSize(1);
    canvas.setTextColor(C_DIM, C_BG);
    canvas.drawString("day streak", bigW + 8, 28);

    hline(52);

    canvas.setTextSize(1);
    canvas.setTextColor(C_TEXT, C_BG);

    int total = g_lc.eSolved + g_lc.mSolved + g_lc.hSolved;
    char buf[52];

    snprintf(buf, sizeof(buf), "Total Solved   : %d", total);
    canvas.drawString(buf, 4, 58);

    snprintf(buf, sizeof(buf), "Active Days    : %d", g_lc.totalActiveDays);
    canvas.drawString(buf, 4, 70);

    snprintf(buf, sizeof(buf), "Easy / Med / Hard");
    canvas.drawString(buf, 4, 82);
    canvas.setTextColor(C_DIM, C_BG);
    snprintf(buf, sizeof(buf), "%d / %d / %d",
             g_lc.eSolved, g_lc.mSolved, g_lc.hSolved);
    int rw = (int)strlen(buf) * 6;
    canvas.drawString(buf, 238 - rw, 82);

    if (g_lc.globalRank > 0) {
        canvas.setTextColor(C_TEXT, C_BG);
        snprintf(buf, sizeof(buf), "Global Rank    : #%ld", g_lc.globalRank);
        canvas.drawString(buf, 4, 94);
    }

    hline(108);
    footer(SCR_ACTIVITY, SCR_COUNT);
    canvas.pushSprite(0, 0);
}
