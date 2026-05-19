#include <M5Cardputer.h>
#include <WiFi.h>
#include "config.h"
#include "leetcode.h"
#include "ui.h"

static Screen        g_screen      = SCR_STATS;
static bool          g_needRefresh = true;
static unsigned long g_lastRefresh = 0;

// ── WiFi ─────────────────────────────────────────────────────────────────────

static bool connectWiFi() {
    Serial.printf("[wifi] connecting to %s\n", WIFI_SSID);
    uiDrawLoading("Connecting to WiFi...");
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    for (int i = 0; i < 24 && WiFi.status() != WL_CONNECTED; i++) {
        delay(500);
    }
    bool ok = WiFi.status() == WL_CONNECTED;
    Serial.printf("[wifi] %s  IP=%s\n", ok ? "OK" : "FAILED",
                  ok ? WiFi.localIP().toString().c_str() : "-");
    return ok;
}

// ── Data refresh ──────────────────────────────────────────────────────────────

static void doRefresh() {
    // Reconnect if needed
    if (WiFi.status() != WL_CONNECTED) {
        if (!connectWiFi()) {
            g_lc.hasError = true;
            strlcpy(g_lc.errorMsg, "WiFi unavailable", sizeof(g_lc.errorMsg));
            g_needRefresh = false;
            return;
        }
    }
    uiDrawLoading("Fetching LeetCode data...");
    Serial.println("[lc] fetching...");
    bool ok = lcFetch();
    Serial.printf("[lc] %s  err=%s\n", ok ? "OK" : "FAIL", g_lc.errorMsg);
    g_lastRefresh = millis();
    g_needRefresh = false;
}

// ── Rendering ────────────────────────────────────────────────────────────────

static void drawScreen() {
    if (g_lc.hasError) { uiDrawError(g_lc.errorMsg); return; }
    if (!g_lc.loaded)  { uiDrawLoading("Waiting for data..."); return; }

    switch (g_screen) {
        case SCR_STATS:    uiDrawStats();    break;
        case SCR_RECENT:   uiDrawRecent();   break;
        case SCR_ACTIVITY: uiDrawActivity(); break;
        default: break;
    }
}

// ── Arduino entry points ──────────────────────────────────────────────────────

void setup() {
    // Use no-arg begin — M5Cardputer_Class configures its own peripherals
    M5Cardputer.begin();

    Serial.begin(115200);
    delay(200);  // give USB CDC time to enumerate
    Serial.println("\n=== Cardputer LeetCode boot ===");

    M5Cardputer.Display.setBrightness(128);

    // Flash red then black so we can confirm the display is alive
    M5Cardputer.Display.fillScreen(TFT_RED);
    delay(400);
    M5Cardputer.Display.fillScreen(TFT_BLACK);

    Serial.printf("[display] %d x %d\n",
                  M5Cardputer.Display.width(),
                  M5Cardputer.Display.height());

    uiInit();
    Serial.printf("[canvas]  %d x %d, ptr=%p\n",
                  canvas.width(), canvas.height(),
                  canvas.getBuffer());

    if (!connectWiFi()) {
        uiDrawError("WiFi connection failed.\nCheck WIFI_SSID / PASSWORD.");
        return;
    }

    doRefresh();
    drawScreen();
}

void loop() {
    M5Cardputer.update();

    // Auto-refresh
    if (millis() - g_lastRefresh >= REFRESH_MS) {
        g_needRefresh = true;
    }

    if (g_needRefresh) {
        doRefresh();
        drawScreen();
        return;
    }

    // Keyboard navigation
    if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
        auto keys = M5Cardputer.Keyboard.keysState();
        bool redraw = false;

        for (char c : keys.word) {
            switch (c) {
                case ',':  // previous screen
                    g_screen = (Screen)((g_screen - 1 + SCR_COUNT) % SCR_COUNT);
                    redraw = true;
                    break;
                case '.':  // next screen
                    g_screen = (Screen)((g_screen + 1) % SCR_COUNT);
                    redraw = true;
                    break;
                case 'r':
                case 'R':
                    g_needRefresh = true;
                    break;
            }
        }

        if (redraw) drawScreen();
    }

    delay(30);
}
