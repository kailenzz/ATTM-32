#pragma once

#include <WiFi.h>
#include <TFT_eSPI.h>
#include "config.h"

extern TFT_eSPI tft;

void conectarWiFi() {
  Serial.printf("[WiFi] Conectando a %s\n", WIFI_SSID);

  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  tft.setCursor(10, 10);
  tft.print("Conectando WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int intentos = 0;
  while (WiFi.status() != WL_CONNECTED && intentos < 20) {
    delay(500);
    Serial.print(".");
    intentos++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n[WiFi] Conectado. IP: %s\n", WiFi.localIP().toString().c_str());
    tft.setCursor(10, 25);
    tft.setTextColor(TFT_GREEN);
    tft.print("OK: ");
    tft.print(WiFi.localIP().toString().c_str());
    delay(1500);
    // tft.fillScreen(TFT_BLACK);
  } else {
    Serial.println("\n[WiFi] Fallo de conexion. Reiniciando...");
    tft.setCursor(10, 25);
    tft.setTextColor(TFT_RED);
    tft.print("ERROR: sin red");
    delay(3000);
    ESP.restart();
  }
}