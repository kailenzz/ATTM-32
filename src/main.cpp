/*
 * ATTM-32p Firmware
 * Licencia: MIT License (https://opensource.org/licenses/MIT)
 * Autor: KailenZ
 * Descripcion: Modulo de seguimiento de trafico aereo.
 *
 * Flujo:
 *   1. Conecta a WiFi.
 *   2. Cada INTERVALO_MS (config.h): pide los vuelos a OpenSky y, para cada uno,
 *      el modelo a adsbdb (solo se pregunta por los aviones nuevos: hay caché).
 *   3. Entre consulta y consulta, rota por los vuelos cada TIEMPO_POR_VUELO ms,
 *      o al pulsar el botón (si se activa).
 */

#include <TFT_eSPI.h>
#include "config.h"
#include "wifi_manager.h"
#include "opensky.h"
#include "adsbdb.h"
#include "vista_vuelo.h"

// ─── Ajustes de esta pantalla ─────────────────────────────────────────────────
#define TIEMPO_POR_VUELO 6000   // ms que se muestra cada vuelo antes de pasar al siguiente
#define REINTENTO_MS     30000  // si una consulta falla, se reintenta a los 30 s (no a los 60)

// Pin del pulsador (entre el pin y GND). -1 = sin botón.
// Opciones seguras: 27, 14, 33. Evita 0, 2, 4, 5, 12, 15, 18, 23 y 34-39.
#define PIN_BOTON -1

// ─── Estado ───────────────────────────────────────────────────────────────────
TFT_eSPI tft = TFT_eSPI();

Vuelo        vuelos[MAX_VUELOS];   // datos de OpenSky
InfoAeronave infos[MAX_VUELOS];    // modelo de cada vuelo (adsbdb), mismo índice
int totalVuelos  = 0;
int indiceActual = 0;              // vuelo que se está mostrando

unsigned long ultimaConsulta = 0;
unsigned long ultimoCambio   = 0;

// ─── Botón con antirrebote ────────────────────────────────────────────────────
#if PIN_BOTON >= 0
// Devuelve true una sola vez por pulsación
bool botonPulsado() {
  static bool anterior = HIGH;                 // en reposo, INPUT_PULLUP lee HIGH
  static unsigned long ultimoCambioBoton = 0;

  bool actual = digitalRead(PIN_BOTON);
  if (actual != anterior && millis() - ultimoCambioBoton > 50) {   // 50 ms antirrebote
    ultimoCambioBoton = millis();
    anterior = actual;
    if (actual == LOW) return true;            // flanco de bajada = pulsación
  }
  return false;
}
#endif

// ─── Pantalla ─────────────────────────────────────────────────────────────────
void mostrarActual() {
  if (totalVuelos == 0) {
    vistaPintarMensaje("Sin vuelos cerca");
    return;
  }
  vistaPintarVuelo(vuelos[indiceActual], infos[indiceActual],
                   indiceActual + 1, totalVuelos);
}

// ─── Consulta completa: OpenSky + adsbdb ──────────────────────────────────────
// Bloquea unos segundos. Durante ese tiempo la pantalla muestra el punto de
// "actualizando" sobre el último vuelo y el botón no responde.
bool actualizarDatos() {
  vistaIndicadorActualizando(true);

  bool ok = consultarOpenSky(vuelos, totalVuelos);

  // Modelo de cada vuelo. Los ya conocidos salen de la caché sin petición de red.
  for (int i = 0; i < totalVuelos; i++) {
    buscarAeronave(vuelos[i].icao24, infos[i]);
  }

  if (indiceActual >= totalVuelos) indiceActual = 0;   // por si ahora hay menos vuelos
  ultimoCambio = millis();

  if (!ok && totalVuelos == 0) {
    vistaPintarMensaje("OpenSky no responde");         // no hay datos anteriores que enseñar
  } else {
    mostrarActual();                                   // repinta todo (borra el punto)
  }
  return ok;
}

// ─── setup() ──────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);

  tft.init();
  tft.setRotation(TFT_ROTATION);
  tft.fillScreen(TFT_BLACK);

#if PIN_BOTON >= 0
  pinMode(PIN_BOTON, INPUT_PULLUP);
#endif

  conectarWiFi();

  vistaPintarMensaje("Buscando vuelos...");
  bool ok = actualizarDatos();
  // Si falla, la próxima consulta llega antes (REINTENTO_MS) en vez de esperar el intervalo completo
  ultimaConsulta = millis() - (ok ? 0 : (INTERVALO_MS - REINTENTO_MS));
}

// ─── loop() ───────────────────────────────────────────────────────────────────
void loop() {
  // 1. Si se cae el WiFi, reconecta y recupera la pantalla
  if (WiFi.status() != WL_CONNECTED) {
    conectarWiFi();
    mostrarActual();
  }

  unsigned long ahora = millis();

  // 2. Toca consultar las APIs
  if (ahora - ultimaConsulta >= INTERVALO_MS) {
    bool ok = actualizarDatos();
    ultimaConsulta = millis() - (ok ? 0 : (INTERVALO_MS - REINTENTO_MS));   // cuenta desde que termina
    return;
  }

  // 3. Pasar al siguiente vuelo (por tiempo o por botón)
  bool cambiar = (totalVuelos > 1) && (ahora - ultimoCambio >= TIEMPO_POR_VUELO);

#if PIN_BOTON >= 0
  if (botonPulsado() && totalVuelos > 1) cambiar = true;
#endif

  if (cambiar) {
    indiceActual = (indiceActual + 1) % totalVuelos;
    ultimoCambio = millis();
    mostrarActual();
  }
}