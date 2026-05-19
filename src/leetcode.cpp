#include "leetcode.h"
#include "config.h"
#include "certs.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

LCData g_lc = {};

// Requests go through the Cloudflare Worker proxy (see config.h + worker/)
#define GQL_URL PROXY_URL

// Stats + ranking (no calendar — avoids the optional-year issue)
static const char* Q_STATS =
    "{\"operationName\":\"userStats\","
    "\"query\":\"query userStats($u:String!){"
    "allQuestionsCount{difficulty count}"
    "matchedUser(username:$u){profile{ranking}"
    "submitStats:submitStatsGlobal{acSubmissionNum{difficulty count}}}}\","
    "\"variables\":{\"u\":\"%s\"}}";

// Calendar: year is required by LeetCode's schema
static const char* Q_CAL =
    "{\"operationName\":\"userCal\","
    "\"query\":\"query userCal($u:String!,$y:Int){"
    "matchedUser(username:$u){userCalendar(year:$y){streak totalActiveDays}}}\","
    "\"variables\":{\"u\":\"%s\",\"year\":%d}}";

// Recent accepted submissions
static const char* Q_RECENT =
    "{\"operationName\":\"recentAc\","
    "\"query\":\"query recentAc($u:String!){"
    "recentAcSubmissionList(username:$u,limit:5){title lang timestamp}}\","
    "\"variables\":{\"u\":\"%s\"}}";

// ---------------------------------------------------------------------------

static bool gqlPost(const char* body, String& out) {
    Serial.printf("[gql] -> %s\n", body);

    WiFiClientSecure sec;
    sec.setCACert(ISRG_ROOT_X1);

    HTTPClient http;
    if (!http.begin(sec, GQL_URL)) {
        out = "http.begin failed";
        return false;
    }
    http.addHeader("Content-Type", "application/json");
    if (strlen(LC_SESSION) > 0) {
        http.addHeader("X-LC-Session", LC_SESSION);  // worker forwards this as Cookie
    }
    http.setTimeout(25000);

    int code = http.POST(body);
    out = http.getString();
    http.end();

    Serial.printf("[gql] <- %d  %s\n", code, out.c_str());
    return (code == 200);
}

// ---------------------------------------------------------------------------

bool lcFetch() {
    g_lc.hasError = false;
    strlcpy(g_lc.username, LC_USERNAME, sizeof(g_lc.username));

    // ── Query 1: stats + rank ────────────────────────────────────────────────
    {
        char body[512];
        snprintf(body, sizeof(body), Q_STATS, LC_USERNAME);
        String resp;
        if (!gqlPost(body, resp)) {
            g_lc.hasError = true;
            snprintf(g_lc.errorMsg, sizeof(g_lc.errorMsg), "stats: HTTP err");
            return false;
        }

        JsonDocument doc;
        if (deserializeJson(doc, resp) != DeserializationError::Ok) {
            g_lc.hasError = true;
            strlcpy(g_lc.errorMsg, "stats: JSON parse fail", sizeof(g_lc.errorMsg));
            return false;
        }

        JsonVariant user = doc["data"]["matchedUser"];
        if (user.isNull()) {
            g_lc.hasError = true;
            snprintf(g_lc.errorMsg, sizeof(g_lc.errorMsg),
                     "user '%s' not found", LC_USERNAME);
            return false;
        }

        for (JsonObject q : doc["data"]["allQuestionsCount"].as<JsonArray>()) {
            const char* d = q["difficulty"];
            int cnt = q["count"];
            if      (!strcmp(d, "Easy"))   g_lc.eTotal = cnt;
            else if (!strcmp(d, "Medium")) g_lc.mTotal = cnt;
            else if (!strcmp(d, "Hard"))   g_lc.hTotal = cnt;
        }

        for (JsonObject item : user["submitStats"]["acSubmissionNum"].as<JsonArray>()) {
            const char* d = item["difficulty"];
            int cnt = item["count"];
            if      (!strcmp(d, "Easy"))   g_lc.eSolved = cnt;
            else if (!strcmp(d, "Medium")) g_lc.mSolved = cnt;
            else if (!strcmp(d, "Hard"))   g_lc.hSolved = cnt;
        }

        g_lc.globalRank = user["profile"]["ranking"].as<long>();
    }

    // ── Query 2: calendar / streak (non-fatal) ───────────────────────────────
    {
        // Use current year — ESP32 has no RTC so we pass a fixed recent year;
        // LeetCode returns the active-year data regardless.
        char body[512];
        snprintf(body, sizeof(body), Q_CAL, LC_USERNAME, 2025);
        String resp;
        if (gqlPost(body, resp)) {
            JsonDocument doc;
            if (deserializeJson(doc, resp) == DeserializationError::Ok) {
                JsonVariant cal = doc["data"]["matchedUser"]["userCalendar"];
                g_lc.streak          = cal["streak"]          | 0;
                g_lc.totalActiveDays = cal["totalActiveDays"] | 0;
            }
        }
    }

    // ── Query 3: recent submissions (non-fatal) ──────────────────────────────
    {
        char body[256];
        snprintf(body, sizeof(body), Q_RECENT, LC_USERNAME);
        String resp;
        g_lc.recentCount = 0;
        if (gqlPost(body, resp)) {
            JsonDocument doc;
            if (deserializeJson(doc, resp) == DeserializationError::Ok) {
                for (JsonObject sub :
                     doc["data"]["recentAcSubmissionList"].as<JsonArray>()) {
                    if (g_lc.recentCount >= LC_MAX_RECENT) break;
                    Submission& s = g_lc.recent[g_lc.recentCount++];
                    strlcpy(s.title, sub["title"] | "", LC_TITLE_LEN);
                    strlcpy(s.lang,  sub["lang"]  | "", LC_LANG_LEN);
                    s.ts = sub["timestamp"].as<unsigned long>();
                }
            }
        }
    }

    g_lc.loaded      = true;
    g_lc.fetchedAtMs = millis();
    return true;
}
