#pragma once

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"

/*
 * opensky.h — consulta de vuelos a OpenSky Network
 *
 * Flujo de cada consulta:
 *   1. asegurarToken()      -> OAuth2 client credentials (el token dura 30 min)
 *   2. GET /states/all      -> vuelos dentro del bounding box, con extended=1
 *   3. Se guardan callsign, icao24, pais, altitud y categoria de cada vuelo
 *
 * Coste: 1 credito por consulta mientras el bounding box sea <= 25 grados
 * cuadrados. Ya NO se hace una peticion extra por vuelo.
 */

// ─── Estado interno (no hace falta tocarlo desde fuera) ───────────────────────
static String tokenOpenSky           = "";   // Bearer token actual
static unsigned long tokenCaducaMs   = 0;    // cuando hay que renovarlo (millis)
static unsigned long bloqueadoHastaMs = 0;   // espera impuesta tras un error 429

// Cabeceras que queremos leer de la respuesta (deben vivir hasta el GET)
static const char* CABECERAS_CREDITOS[] = {
  "X-Rate-Limit-Remaining",
  "X-Rate-Limit-Retry-After-Seconds"
};

// ─── Utilidades ───────────────────────────────────────────────────────────────

// Copia texto a un array de tamano fijo sin desbordarlo
static void copiarTexto(char* destino, size_t tam, const char* origen) {
  snprintf(destino, tam, "%s", origen);
}

// Convierte el codigo de categoria de OpenSky (campo [17]) en texto
inline const char* nombreCategoria(uint8_t c) {
  switch (c) {
    case 2:  return "Ligera";
    case 3:  return "Pequena";
    case 4:  return "Grande";
    case 5:  return "Grande (B757)";
    case 6:  return "Pesada";
    case 7:  return "Alto rendim.";
    case 8:  return "Helicoptero";
    case 9:  return "Planeador";
    case 14: return "Dron";
    default: return "Desconocida";
  }
}

// ─── OAuth2: obtener y renovar el token ───────────────────────────────────────

static bool renovarToken() {
  WiFiClientSecure client;
  client.setInsecure();   // prototipo: no valida el certificado del servidor

  HTTPClient http;
  http.begin(client,
    "https://auth.opensky-network.org/auth/realms/opensky-network/protocol/openid-connect/token");
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  String cuerpo = String("grant_type=client_credentials&client_id=") + OPENSKY_CLIENT_ID +
                  "&client_secret=" + OPENSKY_CLIENT_SECRET;

  int codigo = http.POST(cuerpo);
  if (codigo != HTTP_CODE_OK) {
    Serial.printf("[AUTH] Error al pedir token: %d\n", codigo);
    http.end();
    return false;
  }

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, http.getString());
  http.end();

  if (error) {
    Serial.printf("[AUTH] JSON invalido: %s\n", error.c_str());
    return false;
  }

  tokenOpenSky = (const char*)(doc["access_token"] | "");
  int expiraEn = doc["expires_in"] | 1800;   // segundos (la doc indica 30 min)

  // Se renueva 60 s antes de que caduque
  tokenCaducaMs = millis() + (unsigned long)(expiraEn - 60) * 1000UL;

  if (tokenOpenSky.length() == 0) {
    Serial.println("[AUTH] La respuesta no traia access_token.");
    return false;
  }

  Serial.println("[AUTH] Token obtenido.");
  return true;
}

// Devuelve true si hay un token valido (lo renueva si hace falta)
static bool asegurarToken() {
  bool vigente = tokenOpenSky.length() > 0 && (long)(tokenCaducaMs - millis()) > 0;
  if (vigente) return true;
  return renovarToken();
}

// ─── Consulta principal ───────────────────────────────────────────────────────
/*
 * Indices del array "states" que usamos:
 *   [0]  icao24          [1]  callsign        [2]  origin_country
 *   [7]  baro_altitude   [8]  on_ground       [17] category (solo con extended=1)
 *
 * Devuelve true si OpenSky dio una respuesta valida (aunque no haya vuelos) y
 * false si algo fallo (sin WiFi, token, timeout, 429...). Cuando falla NO se
 * borran los vuelos anteriores: totalVuelos solo pasa a 0 si la API responde
 * que no hay ninguno.
 */
bool consultarOpenSky(Vuelo vuelos[], int& totalVuelos) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[API] Sin WiFi, saltando consulta.");
    return false;
  }

  // Si OpenSky nos pidio esperar (429), no insistimos
  if ((long)(bloqueadoHastaMs - millis()) > 0) {
    Serial.println("[API] En espera por limite de creditos.");
    return false;
  }

  if (!asegurarToken()) return false;   // se conservan los vuelos anteriores

  char url[220];
  snprintf(url, sizeof(url),
    "https://opensky-network.org/api/states/all"
    "?lamin=%.4f&lomin=%.4f&lamax=%.4f&lomax=%.4f&extended=1",
    LAMIN, LOMIN, LAMAX, LOMAX);

  Serial.printf("[API] GET %s\n", url);

  WiFiClientSecure client;
  client.setInsecure();   // prototipo: no valida el certificado

  HTTPClient http;
  http.begin(client, url);
  http.useHTTP10(true);   // evita respuesta "chunked", que rompe el parseo en stream
  http.collectHeaders(CABECERAS_CREDITOS, 2);
  http.addHeader("Authorization", "Bearer " + tokenOpenSky);
  http.setTimeout(15000);   // OpenSky a veces tarda en responder

  int httpCode = http.GET();

  // Muestra los creditos que quedan (sirve para medir el coste real)
  Serial.printf("[API] Creditos restantes: %s\n",
                http.header("X-Rate-Limit-Remaining").c_str());

  if (httpCode == 429) {
    long espera = http.header("X-Rate-Limit-Retry-After-Seconds").toInt();
    if (espera <= 0) espera = 600;   // valor de seguridad si no llega la cabecera
    bloqueadoHastaMs = millis() + (unsigned long)espera * 1000UL;
    Serial.printf("[API] Creditos agotados. Reintento en %ld s.\n", espera);
    http.end();
    return false;   // se conservan los vuelos anteriores en pantalla
  }

  if (httpCode == 401) {
    Serial.println("[API] Token rechazado, se renovara en la proxima consulta.");
    tokenOpenSky = "";
    http.end();
    return false;
  }

  if (httpCode != HTTP_CODE_OK) {
    // Los codigos negativos son errores de conexion (-11 = tiempo de espera agotado)
    Serial.printf("[API] Error HTTP: %d (%s)\n", httpCode,
                  HTTPClient::errorToString(httpCode).c_str());
    http.end();
    return false;   // se conservan los vuelos anteriores
  }

  // Parseo directo desde el stream (sin guardar la respuesta en un String)
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, http.getStream());
  http.end();

  if (error) {
    Serial.printf("[JSON] Error: %s\n", error.c_str());
    return false;
  }

  JsonArray estados = doc["states"].as<JsonArray>();
  if (estados.isNull()) {
    Serial.println("[API] Sin vuelos en la zona.");   // respuesta valida, simplemente vacia
    totalVuelos = 0;
    return true;
  }

  totalVuelos = 0;
  for (JsonArray v : estados) {
    if (totalVuelos >= MAX_VUELOS) break;

    // Ignora aeronaves en tierra (cerca de un aeropuerto ocuparian todos los huecos).
    // Borra esta linea si quieres verlas tambien.
    if (v[8] | false) continue;

    Vuelo& f = vuelos[totalVuelos];

    copiarTexto(f.icao24,   sizeof(f.icao24),   v[0] | "");
    copiarTexto(f.callsign, sizeof(f.callsign), v[1] | "------");
    copiarTexto(f.pais,     sizeof(f.pais),     v[2] | "???");
    f.altitud   = v[7]  | 0.0f;   // metros; null -> 0
    f.categoria = v[17] | 0;      // 0 = sin informacion

    // El callsign llega con espacios al final ("IBE1234 "): se recortan
    for (int i = strlen(f.callsign) - 1; i >= 0 && f.callsign[i] == ' '; i--) {
      f.callsign[i] = '\0';
    }
    if (f.callsign[0] == '\0') copiarTexto(f.callsign, sizeof(f.callsign), "------");

    totalVuelos++;
  }

  Serial.printf("[API] Vuelos encontrados: %d\n", totalVuelos);
  for (int i = 0; i < totalVuelos; i++) {
    Serial.printf("  %s | %.0f m | %s | %s\n",
                  vuelos[i].callsign, vuelos[i].altitud,
                  nombreCategoria(vuelos[i].categoria), vuelos[i].pais);
  }
  return true;
}