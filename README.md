# ATTM-32p · Rastreador de tráfico aéreo con ESP32

Pequeño dispositivo que muestra en una pantalla los **aviones que están volando cerca de ti**: indicativo, modelo, país, altitud y un icono que cambia según el tipo de aeronave. Funciona con una placa ESP32, una pantalla ST7789 y dos APIs gratuitas.

> **Estado:** prototipo (v1). Funciona, pero tiene limitaciones conocidas (ver [más abajo](#limitaciones-conocidas)).
> **Uso:** personal y no comercial (ver [Licencia y datos](#licencia-y-datos)).

---

## Qué hace

1. Se conecta a tu WiFi.
2. Cada 60 segundos pregunta a **OpenSky Network** qué vuelos hay dentro de un rectángulo geográfico que tú defines.
3. Para cada vuelo pregunta a **adsbdb** el modelo de la aeronave (con caché, para no repetir consultas).
4. Muestra los vuelos de uno en uno en la pantalla, rotando cada pocos segundos (o con un pulsador opcional).

```
 ┌────────────────────────┐
 │                        │
 │        ✈ icono         │   El icono depende del modelo
 │                        │   (jet, jet grande, turbohélice,
 ├────────────────────────┤    avioneta o helicóptero)
 │        IBE3456         │
 │    Airbus A320-232     │
 │ ICAO24: 3444CF         │
 │ Pais: Spain            │
 │ Altitud: 10668 m       │
 └────────────────────────┘
```

Texto blanco sobre fondo negro. Arriba a la derecha aparece un contador (`2/4`) y arriba a la izquierda un punto blanco mientras se consultan las APIs.

---

## Hardware

| Componente | Detalle |
|---|---|
| Placa | ESP32 DevKit (`esp32dev`), alimentada por USB-C a 5 V |
| Pantalla | ST7789, SPI, **240×240** |
| Pulsador (opcional) | Entre un GPIO y GND, sin resistencia externa |

### Cableado

| Pantalla | ESP32 |
|---|---|
| GND | GND |
| VCC | 3V3 |
| SCL / SCK | GPIO 18 |
| SDA / MOSI | GPIO 23 |
| RES / RST | GPIO 4 |
| DC | GPIO 2 |
| CS | GPIO 5 |
| BLK / BL (luz de fondo) | 3V3 (siempre encendida) |

Los nombres de los pines varían entre fabricantes de módulos; guíate por la función, no por la etiqueta.

> **Importante:** los pines reales los lee la librería TFT_eSPI de los `build_flags` de `platformio.ini`. Los `#define` de `src/config.h` son informativos. Si cambias un pin, cámbialo en **los dos sitios**.

---

## Software necesario

- [Visual Studio Code](https://code.visualstudio.com/) con la extensión [PlatformIO IDE](https://platformio.org/install/ide?install=vscode)
- Una cuenta gratuita en [OpenSky Network](https://opensky-network.org)

Las librerías (`TFT_eSPI` y `ArduinoJson` 7.x) se descargan solas al compilar.

---

## Instalación

### 1. Clonar el repositorio

```bash
git clone https://github.com/TU_USUARIO/ATTM-32.git
cd ATTM-32
```

### 2. Crear tus credenciales

Copia la plantilla y rellénala:

```bash
cp src/secrets.h.example src/secrets.h
```

Edita `src/secrets.h` con tu WiFi y las credenciales de OpenSky:

```cpp
#define WIFI_SSID      "nombre_de_tu_red"
#define WIFI_PASSWORD  "contraseña_de_tu_red"
#define OPENSKY_CLIENT_ID      "tu_client_id"
#define OPENSKY_CLIENT_SECRET  "tu_client_secret"
```

Para conseguir las credenciales de OpenSky, crea un **API client** en la sección *Account* de tu cuenta. Te descargará un `credentials.json` con el identificador y el secreto. El archivo `src/secrets.h` está en el `.gitignore` y no se sube a GitHub.

> OpenSky ya no acepta usuario y contraseña en la API. Hace falta un API client (OAuth2).

### 3. Elegir tu zona

En `src/config.h`, define el rectángulo geográfico (por defecto, alrededor de Madrid):

```cpp
#define LAMIN  40.0f   // latitud mínima
#define LAMAX  40.7f   // latitud máxima
#define LOMIN  -3.9f   // longitud mínima
#define LOMAX  -3.3f   // longitud máxima
```

Con un rectángulo de **25 grados cuadrados o menos**, cada consulta cuesta 1 crédito de OpenSky. Si lo haces mayor, cuesta más.

### 4. Compilar y subir

```bash
pio run -t upload
pio device monitor
```

En el monitor serie verás el progreso (`[WiFi]`, `[AUTH]`, `[API]`, `[ADSBDB]`). Si la subida falla con *Wrong boot mode*, mantén pulsado el botón **BOOT** de la placa mientras empieza a subir.

---

## Configuración

| Constante | Archivo | Por defecto | Qué hace |
|---|---|---|---|
| `TFT_ROTATION` | `config.h` | `0` | Orientación de la pantalla (0 a 3) |
| `INTERVALO_MS` | `config.h` | `60000` | Tiempo entre consultas a las APIs |
| `MAX_VUELOS` | `config.h` | `4` | Máximo de vuelos que se guardan |
| `TIEMPO_POR_VUELO` | `main.cpp` | `6000` | Milisegundos que se muestra cada vuelo |
| `REINTENTO_MS` | `main.cpp` | `30000` | Cuándo reintentar si una consulta falla |
| `PIN_BOTON` | `main.cpp` | `-1` | GPIO del pulsador (`-1` = sin botón) |

### Pulsador opcional

Conecta un pulsador entre un GPIO y GND y pon ese número en `PIN_BOTON`. Al pulsarlo pasa al siguiente vuelo. Los GPIO 27, 14 y 33 son opciones seguras. Evita los pines de arranque (0, 2, 12, 15) y los solo-entrada (34 a 39).

### Configuración de TFT_eSPI

El archivo `platformio.ini` define la pantalla mediante `build_flags`: el controlador (`ST7789_DRIVER`), el tamaño (240×240), los pines SPI, las fuentes (`LOAD_GLCD`, `LOAD_FONT2`, `LOAD_FONT4`...) y `USER_SETUP_LOADED`, que hace que la librería ignore sus archivos de configuración internos. Sin las fuentes definidas, los colores se ven pero **el texto no aparece**.

---

## Cómo funciona

```
setup()
  └─ WiFi ─► primera consulta
loop()
  ├─ ¿WiFi caído?  ──► reconectar
  ├─ ¿toca consultar? ─► OpenSky (vuelos) ─► adsbdb (modelo de cada uno)
  └─ ¿toca cambiar de vuelo? ─► repintar pantalla
```

| Archivo | Qué contiene |
|---|---|
| `src/main.cpp` | Flujo principal: estado, rotación de vuelos, botón |
| `src/config.h` | Constantes (pines, zona, intervalos) y la estructura `Vuelo` |
| `src/secrets.h` | **Tus credenciales (no se sube a GitHub)** |
| `src/secrets.h.example` | Plantilla de credenciales |
| `src/wifi_manager.h` | Conexión WiFi con reintentos |
| `src/opensky.h` | Token OAuth2 y consulta de vuelos a OpenSky |
| `src/adsbdb.h` | Consulta del modelo a adsbdb, con caché de 16 aeronaves |
| `src/vista_vuelo.h` | Pantalla de un vuelo, iconos y tabla modelo → icono |
| `src/display.h` | Pantalla de presentación (ahora mismo no se llama desde `main.cpp`) |

### Iconos

Los iconos están dibujados con píxeles, sin imágenes: cada uno es una cuadrícula de texto de 25×15 (`#` = píxel encendido). Hay cinco: jet de fuselaje estrecho, jet grande, turbohélice, avioneta y helicóptero.

El icono se elige así:

1. Por el **código ICAO de tipo** del modelo (`A320`, `C172`...), con la tabla `VISTA_TABLA`.
2. Si no está en la tabla, por la **categoría** que da OpenSky (ligera, pesada, helicóptero).
3. Si tampoco sirve, un jet por defecto.

Para añadir un modelo, mira en el monitor serie el mensaje `[ICONO] Tipo XXXX sin icono propio` y añade ese código a `VISTA_TABLA` en `vista_vuelo.h`.

### Modo demo (sin WiFi ni APIs)

`vistaPrueba()` (en `vista_vuelo.h`) enseña 6 vuelos inventados, uno por cada icono. Sirve para probar la pantalla sin gastar créditos: llámala desde `loop()` en lugar de la lógica normal.

---

## Las APIs

### OpenSky Network

- Endpoint: `GET /api/states/all` con el rectángulo geográfico y `extended=1` (para obtener la categoría de la aeronave).
- Autenticación: OAuth2 *client credentials*. El token dura unos 30 minutos y el código lo renueva solo.
- Créditos diarios: 400 sin cuenta, 4000 con cuenta, 8000 si aportas datos con un receptor ADS-B propio. Cada consulta con el rectángulo pequeño cuesta 1 crédito. Con un intervalo de 60 s son unos 1440 al día.
- Si se agotan los créditos (error 429), el código espera el tiempo que indica la API y sigue enseñando los últimos vuelos.

### adsbdb

- Endpoint: `GET https://api.adsbdb.com/v0/aircraft/{icao24}`
- Gratuita y sin registro. Da el fabricante, el tipo y el código ICAO de tipo.
- Los resultados se guardan en RAM: un mismo avión solo se consulta una vez (también los que no conoce).

---

## Solución de problemas

| Síntoma | Causa probable y solución |
|---|---|
| `Failed to connect: Wrong boot mode (0x13)` al subir | La placa no está en modo descarga. Mantén pulsado **BOOT** al empezar a subir. Prueba también otro cable USB (algunos solo cargan). |
| La pantalla parpadea en blanco | Configuración de pantalla incorrecta en `platformio.ini`. Comprueba el controlador, los pines y el tamaño, y haz `pio run -t clean`. |
| Se ven los colores pero **no el texto** | Faltan los `LOAD_FONT*` en los `build_flags`. |
| VS Code muestra muchos errores rojos pero `pio run` compila | Es IntelliSense. Ejecuta *PlatformIO: Rebuild IntelliSense Index* y reinicia VS Code. Manda lo que dice `pio run`. |
| `[AUTH] Error al pedir token: 401` | Credenciales de OpenSky incorrectas. Revisa `secrets.h`; el valor `invalid_client` significa que el par ID/secreto no coincide. |
| `[API] Error HTTP: -11` | Tiempo de espera agotado: OpenSky no respondió a tiempo. Suele ser pasajero. El código reintenta a los 30 s. |
| `[API] Creditos agotados` (429) | Superaste tu cuota diaria. Sube `INTERVALO_MS`. |
| La pantalla dice "Sin vuelos cerca" | OpenSky respondió bien pero no hay aviones en tu zona (o están en tierra). Amplía el rectángulo. |
| La pantalla dice "OpenSky no responde" | La consulta falló y no había datos anteriores. Mira el error en el monitor serie. |
| Un avión sale con el icono por defecto | Su modelo no está en la tabla. Añádelo (ver [Iconos](#iconos)). |
| Países con símbolos raros | Las fuentes integradas de TFT_eSPI solo tienen caracteres ASCII. |

### Probar las credenciales desde el PC

Si el token falla, comprueba si el problema son las credenciales o el código. En PowerShell, con comillas simples:

```powershell
$id     = 'TU_CLIENT_ID'
$secret = 'TU_CLIENT_SECRET'
Invoke-RestMethod -Method Post `
  -Uri "https://auth.opensky-network.org/auth/realms/opensky-network/protocol/openid-connect/token" `
  -Body @{ grant_type = "client_credentials"; client_id = $id; client_secret = $secret }
```

Si devuelve un `access_token`, las credenciales son correctas.

---

## Limitaciones conocidas

- **Las consultas bloquean el programa** unos segundos (la conexión TLS y las descargas). Durante ese tiempo la pantalla no se actualiza y el botón no responde.
- **Se muestran los 4 primeros vuelos de la lista**, que no son necesariamente los más cercanos. Los aviones en tierra se ignoran.
- **Sin origen ni destino.** OpenSky no los da en tiempo real.
- **Conexión TLS sin validar el certificado** (`setInsecure()`). Vale para un prototipo en casa, pero no protege frente a un atacante en tu red.
- **Los iconos son por tipo de aeronave**, no un dibujo por modelo.
- Los códigos de la tabla de modelos están escritos a mano y no son exhaustivos.

---

## Ideas para el futuro

- Origen y destino del vuelo (consulta por indicativo).
- Ordenar los vuelos por cercanía.
- Consultas en una tarea aparte (FreeRTOS) para que la pantalla no se congele.
- Validar el certificado TLS.
- Foto de la aeronave en lugar del icono, cuando exista.
- Ajustes (zona, WiFi) sin recompilar.

---

## Licencia y datos

**El código** de este repositorio se publica con licencia [MIT](LICENSE).

**Los datos** tienen sus propias condiciones, que son distintas de la licencia del código:

- **OpenSky Network:** su API en vivo está pensada para investigación y usos **no comerciales**; para usos comerciales hay que contactar con ellos. Al usarla aceptas sus [condiciones de uso](https://opensky-network.org/about/terms-of-use). Por eso este proyecto está pensado para uso personal y no comercial.
- **adsbdb:** consulta las condiciones en su [repositorio](https://github.com/mrjackwills/adsbdb).

Si publicas resultados o usas los datos en un trabajo, OpenSky pide citarlos como *The OpenSky Network, https://opensky-network.org*.

## Créditos

- Datos de vuelo: [OpenSky Network](https://opensky-network.org)
- Modelos de aeronave: [adsbdb](https://github.com/mrjackwills/adsbdb)
- Pantalla: [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) de Bodmer
- JSON: [ArduinoJson](https://arduinojson.org) de Benoît Blanchon
