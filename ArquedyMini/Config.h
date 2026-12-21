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
#if ARQ_TOUCH
// Bateria pelo divisor 2:1 da placa (BAT_ADC no GPIO 9). ARQ_BATTERY 0 desliga a leitura;
// ARQ_BATTERY_DIVISOR calibra (tensao da bateria / tensao no pino).
#ifndef ARQ_BATTERY
#define ARQ_BATTERY 1
#endif
#ifndef ARQ_BATTERY_PIN
#define ARQ_BATTERY_PIN 9
#endif
#ifndef ARQ_BATTERY_DIVISOR
#define ARQ_BATTERY_DIVISOR 2.0
#endif
#else
#define ARQ_BATTERY 0
#endif
// Protecao pela bateria (aviso, pet com sono, OTA bloqueada e hibernacao no nivel critico).
// Desligada por padrao no S3: o terminal BAT pode mostrar tensao sem celula, e uma leitura
// baixa faria a placa hibernar logo ao ligar. Ligue (1) depois de conferir a tensao em Sistema.
#ifndef ARQ_BATTERY_GUARD
#define ARQ_BATTERY_GUARD 0
#endif
constexpr int UTC_OFFSET=-3*3600;


#ifndef ARQ_CITY
#define ARQ_CITY "Sao Paulo"
#endif
#ifndef ARQ_COORDS
#define ARQ_COORDS "latitude=-23.55&longitude=-46.63"
#endif
