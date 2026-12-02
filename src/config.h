#pragma once
#include "secrets.h"


// ─── Pines de la pantalla ST7789 ──────────────────────────────────────────────
#define TFT_ROTATION 0 //rotacion de la pantalla
#define TFT_MOSI 23 // CABLE BLANCO
#define TFT_SCLK 18 //CABLE AMARILLO
#define TFT_CS   5 //CABLE VERDE
#define TFT_DC   2 //CABLE VERDE
#define TFT_RST  4 //CABLE VERDE

// ─── Bounding box geográfico ──────────────────────────────────────────────────
#define LAMIN  40.0f
#define LAMAX  40.7f
#define LOMIN  -3.9f
#define LOMAX  -3.3f

// ─── Intervalo de consulta ────────────────────────────────────────────────────
#define INTERVALO_MS 60000
#define MAX_VUELOS   4

// ─── Estructura de vuelo ──────────────────────────────────────────────────────
struct Vuelo {
  uint8_t categoria;
  char callsign[9];
  char icao24[7];
  float altitud;
  char pais[32];
  char modelo[32];
};