#pragma once

#include <TFT_eSPI.h>
#include "config.h"      // estructura Vuelo
#include "adsbdb.h"      // estructura InfoAeronave (modelo y tipo ICAO)

extern TFT_eSPI tft;

/*
 * vista_vuelo.h — pantalla de UN vuelo, con icono según el modelo
 *
 *   ┌────────────────────────┐
 *   │                        │
 *   │        ✈ icono         │  <- depende del modelo (C172, A320, EC35...)
 *   │                        │
 *   ├────────────────────────┤
 *   │        IBE3456         │  <- callsign (fuente grande)
 *   │    Airbus A320-232     │  <- modelo
 *   │ ICAO24: 3444CF         │
 *   │ Pais: Spain            │
 *   │ Altitud: 10668 m       │
 *   └────────────────────────┘
 *
 * Cómo se elige el icono (vistaElegirIcono):
 *   1. Si el código ICAO de tipo está en VISTA_TABLA, se usa su icono.
 *   2. Si no, se usa la categoría de OpenSky (Vuelo.categoria).
 *   3. Si tampoco sirve, icono de jet por defecto.
 *
 * Texto blanco sobre fondo negro. Prefijo "vista"/"VISTA_" para no chocar
 * con otros nombres del proyecto.
 */

// ─── Iconos: '#' = píxel encendido, '.' = vacío. Morro hacia la derecha ───────
// Todos miden 25 columnas x 15 filas y son simétricos arriba/abajo. Para editarlos,
// cambia los caracteres manteniendo 25 por fila y 15 filas.
enum VistaIcono {
  VISTA_ICONO_JET = 0,       // jet comercial de fuselaje estrecho (A320, B738...)
  VISTA_ICONO_JET_GRANDE,    // jet grande, con motores visibles (B777, A350...)
  VISTA_ICONO_TURBOHELICE,   // bimotor de hélice (ATR 72, Dash 8...)
  VISTA_ICONO_LIGERA,        // avioneta de un motor (Cessna 172...)
  VISTA_ICONO_HELI,          // helicóptero
  VISTA_ICONO_TOTAL          // siempre el último: es el número de iconos
};

#define VISTA_ICONO_W 25
#define VISTA_ICONO_H 15
#define VISTA_ESCALA  4     // cada píxel del dibujo = 4x4 reales -> 100x60 px
                            // (con 5 serían 125x75 px, también caben)

// El orden de las filas debe coincidir con el del enum
static const char* const VISTA_ICONOS[VISTA_ICONO_TOTAL][VISTA_ICONO_H] = {
  // VISTA_ICONO_JET (jet de fuselaje estrecho)
  {
    ".........................",
    "......####...............",
    ".......####..............",
    "........####.............",
    "..##.....####............",
    "...####...#####..........",
    "....###################..",
    "..#######################",
    "....###################..",
    "...####...#####..........",
    "..##.....####............",
    "........####.............",
    ".......####..............",
    "......####...............",
    "........................."
  },
  // VISTA_ICONO_JET_GRANDE (fuselaje ancho, motores en las alas)
  {
    ".....####................",
    "......####...............",
    ".......####..............",
    "........#######..........",
    ".##......######..........",
    ".#####################...",
    "..######################.",
    "#########################",
    "..######################.",
    ".#####################...",
    ".##......######..........",
    "........#######..........",
    ".......####..............",
    "......####...............",
    ".....####................"
  },
  // VISTA_ICONO_TURBOHELICE (ala recta, dos hélices)
  {
    ".........................",
    ".........####............",
    ".........####............",
    ".........####...#........",
    "..##..###########........",
    "..###....####...#........",
    "...####################..",
    "..#######################",
    "...####################..",
    "..###....####...#........",
    "..##..###########........",
    ".........####...#........",
    ".........####............",
    ".........####............",
    "........................."
  },
  // VISTA_ICONO_LIGERA (avioneta de un motor)
  {
    ".........................",
    ".........................",
    ".........####............",
    ".........####............",
    ".........####...........#",
    ".###.....####...........#",
    ".###.#################..#",
    "#########################",
    ".###.#################..#",
    ".###.....####...........#",
    ".........####...........#",
    ".........####............",
    ".........####............",
    ".........................",
    "........................."
  },
  // VISTA_ICONO_HELI (rotor en X, cuerpo y rotor de cola)
  {
    ".......#.............#...",
    "........#...........#....",
    ".........#.........#.....",
    "..........#.......#......",
    "...........#.....#.......",
    "#...........######.......",
    "#..........########......",
    "#####################....",
    "#..........########......",
    "#...........######.......",
    "...........#.....#.......",
    "..........#.......#......",
    ".........#.........#.....",
    "........#...........#....",
    ".......#.............#..."
  }
};

// ─── Tabla: código ICAO de tipo -> icono ──────────────────────────────────────
// Son ejemplos de los modelos más habituales. Si un avión de tu zona sale con
// el icono por defecto, mira en el monitor serie el mensaje "[ICONO] ..." y
// añade aquí su código.
struct VistaTipoIcono {
  const char* tipo;
  VistaIcono  icono;
};

static const VistaTipoIcono VISTA_TABLA[] = {
  // Jets de fuselaje estrecho y regionales
  {"A318", VISTA_ICONO_JET}, {"A319", VISTA_ICONO_JET}, {"A320", VISTA_ICONO_JET},
  {"A321", VISTA_ICONO_JET}, {"A20N", VISTA_ICONO_JET}, {"A21N", VISTA_ICONO_JET},
  {"B736", VISTA_ICONO_JET}, {"B737", VISTA_ICONO_JET}, {"B738", VISTA_ICONO_JET},
  {"B739", VISTA_ICONO_JET}, {"B38M", VISTA_ICONO_JET}, {"B39M", VISTA_ICONO_JET},
  {"B752", VISTA_ICONO_JET}, {"B753", VISTA_ICONO_JET},
  {"E170", VISTA_ICONO_JET}, {"E175", VISTA_ICONO_JET}, {"E190", VISTA_ICONO_JET},
  {"E195", VISTA_ICONO_JET}, {"CRJ2", VISTA_ICONO_JET}, {"CRJ7", VISTA_ICONO_JET},
  {"CRJ9", VISTA_ICONO_JET}, {"BCS1", VISTA_ICONO_JET}, {"BCS3", VISTA_ICONO_JET},
  // Jets ejecutivos
  {"C25A", VISTA_ICONO_JET}, {"C56X", VISTA_ICONO_JET}, {"C680", VISTA_ICONO_JET},
  {"GLF4", VISTA_ICONO_JET}, {"GLF5", VISTA_ICONO_JET}, {"FA7X", VISTA_ICONO_JET},
  {"E55P", VISTA_ICONO_JET},

  // Jets grandes (doble pasillo y cuatro motores)
  {"A332", VISTA_ICONO_JET_GRANDE}, {"A333", VISTA_ICONO_JET_GRANDE},
  {"A339", VISTA_ICONO_JET_GRANDE}, {"A343", VISTA_ICONO_JET_GRANDE},
  {"A346", VISTA_ICONO_JET_GRANDE}, {"A359", VISTA_ICONO_JET_GRANDE},
  {"A35K", VISTA_ICONO_JET_GRANDE}, {"A388", VISTA_ICONO_JET_GRANDE},
  {"B744", VISTA_ICONO_JET_GRANDE}, {"B748", VISTA_ICONO_JET_GRANDE},
  {"B762", VISTA_ICONO_JET_GRANDE}, {"B763", VISTA_ICONO_JET_GRANDE},
  {"B772", VISTA_ICONO_JET_GRANDE}, {"B773", VISTA_ICONO_JET_GRANDE},
  {"B77L", VISTA_ICONO_JET_GRANDE}, {"B77W", VISTA_ICONO_JET_GRANDE},
  {"B788", VISTA_ICONO_JET_GRANDE}, {"B789", VISTA_ICONO_JET_GRANDE},
  {"B78X", VISTA_ICONO_JET_GRANDE},

  // Turbohélices
  {"AT72", VISTA_ICONO_TURBOHELICE}, {"AT76", VISTA_ICONO_TURBOHELICE},
  {"DH8D", VISTA_ICONO_TURBOHELICE}, {"DH8C", VISTA_ICONO_TURBOHELICE},
  {"SF34", VISTA_ICONO_TURBOHELICE}, {"B190", VISTA_ICONO_TURBOHELICE},
  {"DHC6", VISTA_ICONO_TURBOHELICE},

  // Avionetas
  {"C150", VISTA_ICONO_LIGERA}, {"C152", VISTA_ICONO_LIGERA},
  {"C172", VISTA_ICONO_LIGERA}, {"C182", VISTA_ICONO_LIGERA},
  {"C206", VISTA_ICONO_LIGERA}, {"C208", VISTA_ICONO_LIGERA},
  {"PA28", VISTA_ICONO_LIGERA}, {"PA32", VISTA_ICONO_LIGERA},
  {"PA34", VISTA_ICONO_LIGERA}, {"SR20", VISTA_ICONO_LIGERA},
  {"SR22", VISTA_ICONO_LIGERA}, {"DA40", VISTA_ICONO_LIGERA},
  {"DA42", VISTA_ICONO_LIGERA}, {"TB20", VISTA_ICONO_LIGERA},

  // Helicópteros
  {"R22",  VISTA_ICONO_HELI}, {"R44",  VISTA_ICONO_HELI}, {"R66",  VISTA_ICONO_HELI},
  {"B06",  VISTA_ICONO_HELI}, {"B407", VISTA_ICONO_HELI}, {"B412", VISTA_ICONO_HELI},
  {"EC30", VISTA_ICONO_HELI}, {"EC35", VISTA_ICONO_HELI}, {"EC45", VISTA_ICONO_HELI},
  {"AS50", VISTA_ICONO_HELI}, {"AS55", VISTA_ICONO_HELI}, {"AS65", VISTA_ICONO_HELI},
  {"A109", VISTA_ICONO_HELI}, {"A139", VISTA_ICONO_HELI}, {"S76",  VISTA_ICONO_HELI}
};
static const int VISTA_TABLA_N = sizeof(VISTA_TABLA) / sizeof(VISTA_TABLA[0]);

// ─── Elige el icono para un avión ─────────────────────────────────────────────
//   tipoIcao  = código ICAO de tipo de adsbdb ("C172"), vacío si no se conoce
//   categoria = categoría de OpenSky (campo [17]), 0 si no hay
inline VistaIcono vistaElegirIcono(const char* tipoIcao, uint8_t categoria) {
  // 1. Por modelo
  if (tipoIcao != nullptr && tipoIcao[0] != '\0') {
    for (int i = 0; i < VISTA_TABLA_N; i++) {
      if (strcmp(VISTA_TABLA[i].tipo, tipoIcao) == 0) return VISTA_TABLA[i].icono;
    }
    Serial.printf("[ICONO] Tipo %s sin icono propio, se usa la categoria\n", tipoIcao);
  }

  // 2. Por categoría de OpenSky
  switch (categoria) {
    case 2:
    case 12: return VISTA_ICONO_LIGERA;
    case 6:  return VISTA_ICONO_JET_GRANDE;
    case 8:  return VISTA_ICONO_HELI;
    default: return VISTA_ICONO_JET;          // 3. por defecto
  }
}

// ─── Dibuja un icono con su esquina superior izquierda en (x, y) ──────────────
inline void vistaDibujarIcono(int x, int y, VistaIcono icono, uint16_t color) {
  for (int fila = 0; fila < VISTA_ICONO_H; fila++) {
    const char* linea = VISTA_ICONOS[icono][fila];
    int col = 0;
    while (col < VISTA_ICONO_W) {
      if (linea[col] != '#') { col++; continue; }

      // Junta los '#' consecutivos en un solo rectángulo (menos llamadas SPI)
      int inicio = col;
      while (col < VISTA_ICONO_W && linea[col] == '#') col++;

      tft.fillRect(x + inicio * VISTA_ESCALA,
                   y + fila   * VISTA_ESCALA,
                   (col - inicio) * VISTA_ESCALA,
                   VISTA_ESCALA,
                   color);
    }
  }
}

// Alto de la zona del icono. Los datos empiezan justo debajo.
#define VISTA_ZONA_ICONO_H 100

// ─── Pinta la pantalla completa para un vuelo ─────────────────────────────────
void vistaPintarVuelo(const Vuelo& v, const InfoAeronave& info,
                     int posicion = 0, int total = 0) {
  const int ancho = tft.width();

  tft.fillScreen(TFT_BLACK);

  // Zona superior: icono centrado horizontal y verticalmente
  VistaIcono icono = vistaElegirIcono(info.tipoIcao, v.categoria);
  int iconoX = (ancho - VISTA_ICONO_W * VISTA_ESCALA) / 2;
  int iconoY = (VISTA_ZONA_ICONO_H - VISTA_ICONO_H * VISTA_ESCALA) / 2;
  vistaDibujarIcono(iconoX, iconoY, icono, TFT_WHITE);

  // Línea que separa las dos zonas
  tft.drawFastHLine(10, VISTA_ZONA_ICONO_H, ancho - 20, TFT_DARKGREY);

  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(TC_DATUM);                  // referencia: arriba-centro del texto

  // Callsign: fuente grande
  tft.setTextFont(4);
  tft.drawString(v.callsign, ancho / 2, VISTA_ZONA_ICONO_H + 6);

  // Modelo, debajo del callsign (recortado a 26 caracteres para que quepa)
  tft.setTextFont(2);
  char linea[40];
  if (info.conocido && info.modelo[0] != '\0') {
    snprintf(linea, sizeof(linea), "%.26s", info.modelo);
  } else {
    snprintf(linea, sizeof(linea), "Modelo desconocido");
  }
  tft.drawString(linea, ancho / 2, VISTA_ZONA_ICONO_H + 34);

  // Resto de datos: alineados a la izquierda
  tft.setTextDatum(TL_DATUM);
  int y = VISTA_ZONA_ICONO_H + 60;

  snprintf(linea, sizeof(linea), "ICAO24: %s", v.icao24);
  tft.drawString(linea, 20, y);
  y += 22;

  snprintf(linea, sizeof(linea), "Pais: %.20s", v.pais);
  tft.drawString(linea, 20, y);
  y += 22;

  snprintf(linea, sizeof(linea), "Altitud: %.0f m", v.altitud);
  tft.drawString(linea, 20, y);

  // Contador "2/4" arriba a la derecha (solo si hay más de un vuelo)
  if (total > 1) {
    snprintf(linea, sizeof(linea), "%d/%d", posicion, total);
    tft.setTextDatum(TR_DATUM);
    tft.drawString(linea, ancho - 6, 4);
    tft.setTextDatum(TL_DATUM);
  }
}

// ─── Mensaje centrado (por ejemplo "Sin vuelos cerca") ────────────────────────
void vistaPintarMensaje(const char* texto) {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextFont(2);
  tft.setTextDatum(MC_DATUM);                  // referencia: centro del texto
  tft.drawString(texto, tft.width() / 2, tft.height() / 2);
  tft.setTextDatum(TL_DATUM);
}

// ─── Punto arriba a la izquierda: "estoy consultando la API" ──────────────────
// Se enciende antes de la consulta (que bloquea unos segundos). No hace falta
// apagarlo: al terminar se repinta la pantalla entera.
inline void vistaIndicadorActualizando(bool activo) {
  tft.fillRect(6, 6, 8, 8, activo ? TFT_WHITE : TFT_BLACK);
}

// ─── Prueba con datos inventados (no usa WiFi ni gasta créditos) ──────────────

// Rellena un Vuelo y su InfoAeronave sin depender del orden de los campos
static void vistaRellenarDemo(Vuelo& v, InfoAeronave& info,
                              const char* callsign, const char* icao24,
                              float altitud, const char* pais,
                              const char* tipoIcao, const char* modelo) {
  memset(&v, 0, sizeof(v));
  snprintf(v.callsign, sizeof(v.callsign), "%s", callsign);
  snprintf(v.icao24,   sizeof(v.icao24),   "%s", icao24);
  snprintf(v.pais,     sizeof(v.pais),     "%s", pais);
  v.altitud = altitud;

  info = InfoAeronave();
  snprintf(info.tipoIcao, sizeof(info.tipoIcao), "%s", tipoIcao);
  snprintf(info.modelo,   sizeof(info.modelo),   "%s", modelo);
  info.conocido = (tipoIcao[0] != '\0');
}

// Enseña 6 vuelos falsos, 3 segundos cada uno: uno por cada icono, más un caso
// de modelo desconocido. Se puede borrar cuando ya funcione con datos reales.
void vistaPrueba() {
  Vuelo demo;
  InfoAeronave info;

  vistaRellenarDemo(demo, info, "IBE3456", "3444CF", 10668.0f, "Spain",
                    "A320", "Airbus A320-232");
  vistaPintarVuelo(demo, info);
  delay(3000);

  vistaRellenarDemo(demo, info, "UAE123", "896123", 11200.0f, "United Arab Emirates",
                    "B77W", "Boeing 777-300ER");
  vistaPintarVuelo(demo, info);
  delay(3000);

  vistaRellenarDemo(demo, info, "ANE8201", "3444A1", 6100.0f, "Spain",
                    "AT72", "ATR 72-600");
  vistaPintarVuelo(demo, info);
  delay(3000);

  vistaRellenarDemo(demo, info, "N13293", "A0864E", 1200.0f, "United States",
                    "C172", "Cessna 172M");
  vistaPintarVuelo(demo, info);
  delay(3000);

  vistaRellenarDemo(demo, info, "HELIMED", "34C0DE", 450.0f, "Spain",
                    "EC35", "Eurocopter EC135");
  vistaPintarVuelo(demo, info);
  delay(3000);

  // Sin datos de modelo: debe salir "Modelo desconocido" y el icono por defecto
  vistaRellenarDemo(demo, info, "------", "4B1805", 0.0f, "Switzerland", "", "");
  vistaPintarVuelo(demo, info);
  delay(3000);
}