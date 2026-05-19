#pragma once
#include <Arduino.h>

#define LC_MAX_RECENT   5
#define LC_TITLE_LEN    48
#define LC_LANG_LEN     14

struct Submission {
    char title[LC_TITLE_LEN];
    char lang[LC_LANG_LEN];
    unsigned long ts;
};

struct LCData {
    char username[32];

    // Solved / total per difficulty
    int eSolved, mSolved, hSolved;
    int eTotal,  mTotal,  hTotal;

    long globalRank;

    // Calendar-derived
    int streak;
    int totalActiveDays;

    // Recent accepted submissions
    Submission recent[LC_MAX_RECENT];
    int recentCount;

    bool loaded;
    bool hasError;
    char errorMsg[72];
    unsigned long fetchedAtMs;
};

extern LCData g_lc;

// Fetch all data from LeetCode GraphQL. Returns true on success.
bool lcFetch();
