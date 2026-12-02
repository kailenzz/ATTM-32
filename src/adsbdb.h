#pragma once

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

/*
 * adsbdb.h — modelo de una aeronave a partir de su icao24
 *
 * Usa la API pública y gratuita adsbdb.com (sin registro, no gasta créditos
 * de OpenSky):  GET https://api.adsbdb.com/v0/aircraft/{icao24}
 *
 * De la respuesta se guardan solo tres campos:
 *   icao_type    -> "C172", "A320"...  (sirve para elegir el icono)
 *   manufacturer -> "Cessna"
 *   type         -> "172M"             (se junta con el fabricante: "Cessna 172M")
 *
 * Caché: un mismo icao24 es siempre el mismo avión, así que el resultado se
 * guarda en RAM y no se vuelve a preguntar. También se guardan los "desconocido"
 * (404), pero NO los fallos de red, que se reintentarán en la siguiente consulta.
 *
 * No toca la estructura Vuelo ni ningún otro archivo del proyecto.
 */

// ─── Resultado de una búsqueda ────────────────────────────────────────────────
struct InfoAeronave {
  bool conocido    = false;   // true si adsbdb tiene datos de este avión
  char tipoIcao[5] = {0};     // código ICAO de tipo: "C172"
  char modelo[32]  = {0};     // texto para mostrar: "Cessna 172M"
};

// ─── Caché en RAM (16 aeronaves, se reutilizan las más antiguas) ──────────────
#define ADSBDB_CACHE_N 16

struct EntradaCache {
  bool usada       = false;
  char icao24[7]   = {0};
  InfoAeronave info;
};

static EntradaCache cacheAeronaves[ADSBDB_CACHE_N];
static int cacheSiguiente = 0;      // próxima posición a (re)escribir

static void guardarEnCache(const char* hex, const InfoAeronave& info) {
  EntradaCache& e = cacheAeronaves[cacheSiguiente];
  cacheSiguiente = (cacheSiguiente + 1) % ADSBDB_CACHE_N;

  e.usada = true;
  snprintf(e.icao24, sizeof(e.icao24), "%s", hex);
  e.info = info;
}

// ─── Búsqueda ─────────────────────────────────────────────────────────────────
/*
 * Devuelve:
 *   true  -> hay una respuesta definitiva. Mira info.conocido:
 *              true  = datos válidos en info
 *              false = adsbdb no conoce ese avión (404)
 *   false -> no se pudo saber (sin WiFi, timeout, error del servidor...).
 *            Se puede volver a intentar más tarde.
 */
bool buscarAeronave(const char* icao24, InfoAeronave& info) {
  info = InfoAeronave();                      // empieza limpio

  // 1. Normaliza la clave: 6 caracteres hexadecimales en mayúsculas
  if (icao24 == nullptr || strlen(icao24) != 6) return false;

  char hex[7];
  snprintf(hex, sizeof(hex), "%s", icao24);
  for (char* p = hex; *p; p++) *p = toupper((unsigned char)*p);

  // 2. ¿Ya lo sabemos?
  for (int i = 0; i < ADSBDB_CACHE_N; i++) {
    if (cacheAeronaves[i].usada && strcmp(cacheAeronaves[i].icao24, hex) == 0) {
      info = cacheAeronaves[i].info;
      Serial.printf("[ADSBDB] %s: en cache\n", hex);
      return true;
    }
  }

  // 3. Petición a la API
  if (WiFi.status() != WL_CONNECTED) return false;

  char url[80];
  snprintf(url, sizeof(url), "https://api.adsbdb.com/v0/aircraft/%s", hex);
  Serial.printf("[ADSBDB] GET %s\n", url);

  WiFiClientSecure client;
  client.setInsecure();                       // prototipo: no valida el certificado

  HTTPClient http;
  http.begin(client, url);
  http.useHTTP10(true);                       // evita respuesta "chunked"
  http.setTimeout(6000);

  int codigo = http.GET();

  // 404 = la API responde bien, pero no conoce ese avión: se guarda como desconocido
  if (codigo == 404) {
    http.end();
    Serial.printf("[ADSBDB] %s: desconocido\n", hex);
    guardarEnCache(hex, info);                // info.conocido sigue en false
    return true;
  }

  // Cualquier otro fallo: no se guarda, para reintentar luego
  if (codigo != HTTP_CODE_OK) {
    Serial.printf("[ADSBDB] Error HTTP: %d\n", codigo);
    http.end();
    return false;
  }

  // 4. Parseo con filtro: solo se guardan los 3 campos que necesitamos
  JsonDocument filtro;
  filtro["response"]["aircraft"]["icao_type"]    = true;
  filtro["response"]["aircraft"]["type"]         = true;
  filtro["response"]["aircraft"]["manufacturer"] = true;

  JsonDocument doc;
  DeserializationError error =
      deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filtro));
  http.end();

  if (error) {
    Serial.printf("[ADSBDB] JSON invalido: %s\n", error.c_str());
    return false;
  }

  JsonObject av = doc["response"]["aircraft"];
  const char* tipoIcao   = av["icao_type"]    | "";
  const char* tipo       = av["type"]         | "";
  const char* fabricante = av["manufacturer"] | "";

  snprintf(info.tipoIcao, sizeof(info.tipoIcao), "%s", tipoIcao);

  if (fabricante[0] != '\0') {
    snprintf(info.modelo, sizeof(info.modelo), "%s %s", fabricante, tipo);
  } else {
    snprintf(info.modelo, sizeof(info.modelo), "%s", tipo);
  }

  info.conocido = (info.tipoIcao[0] != '\0' || info.modelo[0] != '\0');

  Serial.printf("[ADSBDB] %s: %s (%s)\n", hex, info.modelo, info.tipoIcao);
  guardarEnCache(hex, info);
  return true;
}

// ─── Prueba (se puede borrar después) ─────────────────────────────────────────
// Busca el avión que salió en tu prueba del PC (A0864E, una Cessna 172).
// Se pide en minúsculas a propósito, como llega desde OpenSky.
// La segunda llamada debe salir de la caché, sin petición de red.
void probarAdsbdb() {
  InfoAeronave info;

  for (int i = 1; i <= 2; i++) {
    Serial.printf("--- Intento %d ---\n", i);
    bool ok = buscarAeronave("a0864e", info);
    Serial.printf("respuesta=%d conocido=%d tipoIcao=%s modelo=%s\n",
                  ok, info.conocido, info.tipoIcao, info.modelo);
  }
}
