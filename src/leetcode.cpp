#include "leetcode.h"
#include "config.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

LCData g_lc = {};

static const char* GQL_URL = "https://leetcode.com/graphql";

// One combined request: allQuestionsCount + user stats + calendar
static const char* Q_MAIN =
    "{\"query\":\"query($u:String!){allQuestionsCount{difficulty count}"
    "matchedUser(username:$u){profile{ranking}"
    "submitStats:submitStatsGlobal{acSubmissionNum{difficulty count}}"
    "userCalendar{streak totalActiveDays}}}\","
    "\"variables\":{\"username\":\"%s\"}}";

// Recent accepted submissions (limit hard-coded to 5)
static const char* Q_RECENT =
    "{\"query\":\"query($u:String!){recentAcSubmissionList(username:$u,limit:5)"
    "{title lang timestamp}}\","
    "\"variables\":{\"username\":\"%s\"}}";

// ---------------------------------------------------------------------------

static bool gqlPost(const char* queryTpl, String& out) {
    char body[512];
    snprintf(body, sizeof(body), queryTpl, LC_USERNAME);

    WiFiClientSecure sec;
    sec.setInsecure();  // skip cert verification — fine for read-only public API

    HTTPClient http;
    if (!http.begin(sec, GQL_URL)) {
        out = "http.begin failed";
        return false;
    }
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Accept",       "application/json");
    http.addHeader("Referer",      "https://leetcode.com");
    http.addHeader("User-Agent",   "Mozilla/5.0 (Cardputer)");
    if (strlen(LC_SESSION) > 0) {
        http.addHeader("Cookie", String("LEETCODE_SESSION=") + LC_SESSION);
    }
    http.setTimeout(12000);

    int code = http.POST(body);
    if (code == 200) {
        out = http.getString();
        http.end();
        return true;
    }
    out = String("HTTP ") + code;
    http.end();
    return false;
}

// ---------------------------------------------------------------------------

bool lcFetch() {
    g_lc.hasError = false;
    strlcpy(g_lc.username, LC_USERNAME, sizeof(g_lc.username));

    // ── Query 1: stats + rank + streak ──────────────────────────────────────
    String resp1;
    if (!gqlPost(Q_MAIN, resp1)) {
        g_lc.hasError = true;
        snprintf(g_lc.errorMsg, sizeof(g_lc.errorMsg), "API: %s", resp1.c_str());
        return false;
    }

    {
        JsonDocument doc;
        if (deserializeJson(doc, resp1) != DeserializationError::Ok) {
            g_lc.hasError = true;
            strlcpy(g_lc.errorMsg, "JSON parse failed (stats)", sizeof(g_lc.errorMsg));
            return false;
        }

        auto user = doc["data"]["matchedUser"];
        if (user.isNull()) {
            g_lc.hasError = true;
            snprintf(g_lc.errorMsg, sizeof(g_lc.errorMsg),
                     "User '%s' not found", LC_USERNAME);
            return false;
        }

        // Total problems per difficulty
        for (JsonObject q : doc["data"]["allQuestionsCount"].as<JsonArray>()) {
            const char* d = q["difficulty"];
            int cnt = q["count"];
            if      (!strcmp(d, "Easy"))   g_lc.eTotal = cnt;
            else if (!strcmp(d, "Medium")) g_lc.mTotal = cnt;
            else if (!strcmp(d, "Hard"))   g_lc.hTotal = cnt;
        }

        // Solved per difficulty
        for (JsonObject item : user["submitStats"]["acSubmissionNum"].as<JsonArray>()) {
            const char* d = item["difficulty"];
            int cnt = item["count"];
            if      (!strcmp(d, "Easy"))   g_lc.eSolved = cnt;
            else if (!strcmp(d, "Medium")) g_lc.mSolved = cnt;
            else if (!strcmp(d, "Hard"))   g_lc.hSolved = cnt;
        }

        g_lc.globalRank      = user["profile"]["ranking"].as<long>();
        g_lc.streak          = user["userCalendar"]["streak"]          | 0;
        g_lc.totalActiveDays = user["userCalendar"]["totalActiveDays"] | 0;
    }

    // ── Query 2: recent submissions (non-fatal if it fails) ─────────────────
    String resp2;
    g_lc.recentCount = 0;
    if (gqlPost(Q_RECENT, resp2)) {
        JsonDocument doc;
        if (deserializeJson(doc, resp2) == DeserializationError::Ok) {
            for (JsonObject sub :
                 doc["data"]["recentAcSubmissionList"].as<JsonArray>()) {
                if (g_lc.recentCount >= LC_MAX_RECENT) break;
                Submission& s = g_lc.recent[g_lc.recentCount++];
                strlcpy(s.title, sub["title"] | "",  LC_TITLE_LEN);
                strlcpy(s.lang,  sub["lang"]  | "",  LC_LANG_LEN);
                s.ts = sub["timestamp"].as<unsigned long>();
            }
        }
    }

    g_lc.loaded      = true;
    g_lc.fetchedAtMs = millis();
    return true;
}
