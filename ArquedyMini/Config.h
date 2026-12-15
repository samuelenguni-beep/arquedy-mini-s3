#pragma once
#if __has_include("Private.h")
#include "Private.h"
#else
// Wi-Fi 2,4 GHz. Edite as aspas apenas na sua copia local.
// Se houver Private.h, os valores desse arquivo substituem este bloco.
#define ARQ_SSID ""
#define ARQ_PASSWORD ""
// VPS opcional. Descomente as duas linhas e preencha localmente.
// #define ARQ_API_URL "https://api.exemplo.com/v1/resumo"
// #define ARQ_API_TOKEN ""
#endif
#define ARQ_BLE 1
#define ARQ_LED 1
#define ARQ_WEB 1
#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ARQ_TEST_TOUCH)
#define ARQ_TOUCH 1
#else
#define ARQ_TOUCH 0
constexpr int CS_PIN=2, DC_PIN=0, RST_PIN=5, MOSI_PIN=4, CLK_PIN=3;
constexpr int KEY_A=8, KEY_B=10;
#endif
constexpr int UTC_OFFSET=-3*3600;


#ifndef ARQ_CITY
#define ARQ_CITY "Sao Paulo"
#endif
#ifndef ARQ_COORDS
#define ARQ_COORDS "latitude=-23.55&longitude=-46.63"
#endif
