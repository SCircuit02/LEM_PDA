#pragma once
#define WIFI_OFF 0
struct WiFiMock { void mode(int) {} bool forceSleepBegin() { return true; } };
extern WiFiMock WiFi;
