#pragma once
#include <M5Cardputer.h>

enum Screen : uint8_t {
    SCR_STATS    = 0,
    SCR_RECENT   = 1,
    SCR_ACTIVITY = 2,
    SCR_COUNT    = 3
};

extern M5Canvas canvas;

void uiInit();
void uiDrawLoading(const char* msg);
void uiDrawError(const char* msg);
void uiDrawStats();
void uiDrawRecent();
void uiDrawActivity();
