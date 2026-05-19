#pragma once

// ── WiFi ──────────────────────────────────────────────────────────────────────
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"

// ── LeetCode ──────────────────────────────────────────────────────────────────
#define LC_USERNAME     "your_leetcode_username"

// Optional: session cookie for private-profile fields (contest rating, etc.)
// Browser → DevTools → Application → Cookies → leetcode.com → LEETCODE_SESSION
// Leave empty for public-data-only mode.
#define LC_SESSION      ""

// ── Refresh ───────────────────────────────────────────────────────────────────
#define REFRESH_MS      (5UL * 60UL * 1000UL)   // 5 minutes
