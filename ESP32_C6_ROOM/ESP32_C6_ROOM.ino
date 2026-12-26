// ESP32-C6 ROOM v3.26 — 26 dec 2026 — zonder Matter
// Zarlar thuisautomatisering — Room controller, één sketch voor alle kamers (verschillen = /settings, NVS)
// Filip Delannoy — Zarlardinge (BE) — repo FidelDworp/ESP32C6_ROOMS
//
// ARDUINO IDE: Board ESP32C6 Dev Module · Flash 16 MB · USB CDC On Boot = **Disabled** · partitions.csv in de
//   schetsmap (Custom: nvs 20 KB, otadata 8 KB, app0/app1 6 MB, spiffs ~4 MB). Seriële monitor en eerste flash via de
//   USB-C-poort "UART" (115200 baud); de poort "USB" (IO12/IO13) wordt niet gebruikt. Daarna alles via OTA (/update).
//
// v3.26 (26dec26): SLIMME STOPCONTACTEN PER LAMP (FiDel 26/12, zoals VAKANTIEHUIZEN). /settings: per gewone pixel veld
//                 "Stopcontacten" = "ip:naam,ip:naam" (max. 3 per pixel, 12 samen), Shelly of, met "E" voor het IP,
//                 Edimax SP-2101W. Ze volgen de lamp: aan = aan, uit = uit (dimmen telt niet). Versturen in een eigen
//                 taak (plugTask), zodat lampen en verwarming niet wachten; mislukt = na 5 s en daarna elke 30 s opnieuw.
//                 Na een herstart wordt de stand eenmaal verstuurd. /advanced toont per stopcontact de laatste
//                 opdracht. NVS plug_N (ook in het configbestand). Live toe te passen. /json ongewijzigd.
// v3.25 (17dec26): OUDE PIXEL-RESTJES IN NVS OPRUIMEN (to-do 2e). Bij de opstart enkel pixel_nick_N voor de gewone
//                 pixels aanmaken (was altijd 0-29) en wissen: pixel_nick_N en pixel_user_on_N vanaf het aantal pixels,
//                 pixel_on_N boven FXI. pixel_on_<FXI> blijft (aan/uit van de effectstrook). Meer pixels instellen geeft
//                 de nieuwe gewoon een standaardnaam. Een teruggezet configbestand met restjes wordt bij de volgende
//                 opstart ook opgekuist.
// v3.24 (17dec26): BRON DAG/NACHT VOOR HET NACHTLAMPJE (FiDel 17/12, zoals ACCESS v0.3.11). Instelling "dn_src":
//                 0 = LDR (kamer, = vroeger, standaard), 1 = zonklok (NOAA Zarlardinge 50,78 N 3,84 O, zenit 90,833°,
//                 marge "sun_marge" min; klok uit de Date-header van http://www.google.com/generate_204, bij de start en
//                 elke 6 u, geldig 48 u; geen SNTP), 2 = ACCESS "dn_peer" (elke 60 s /json, "nt" enkel als "lb" = 0;
//                 geldig 3 min; anders zonklok). Geen werkende bron: nacht. Enkel het NACHTLAMPJE volgt de bron
//                 (lampNight); MOV-pixels blijven op LDR-donker (is_dark). Overgang van de bron wist de handmatige tik
//                 op nachtlampjes. /settings: keuze, IP, marge en de actieve bron met de zontijden; landingspagina: bron
//                 in de voet. Live toe te passen (v3.23). /json ongewijzigd ("o" = LDR-donker). Nieuwe NVS: dn_src, dn_peer,
//                 sun_marge (ook in het configbestand).
// v3.23 (17dec26): OPSLAAN ZONDER HERSTART WAAR HET KAN (FiDel 17/12). /save_settings vergelijkt eerst: verandert
//                 kamernaam, Wi-Fi, vast IP, aantal pixels, SCD41/MOV2/thermostaat/ADC aan-uit of een SCD41-instelling,
//                 dan bewaren en herstarten zoals voorheen (de melding noemt wat). Anders bewaren en meteen toepassen in
//                 loop() (applyLiveSettings): pixelmodi, eigen kleuren, W, namen, standaardkleur, LDR-drempel, verwarming,
//                 dauwpunt, CO2-grenzen, ADC-naam/factor, serieel, DS18B20-namen en kamersensor. kWh-teller wordt niet
//                 herladen (loadPixelModes laadt hem niet meer; setup doet kwhLoad apart). Velden met herstart: label
//                 "(herstart nodig)". Eigen kleur per pixel: vakjes R/G/B (0-255) naast de kleurkiezer. Geen nieuwe sleutels.
// v3.22 (12dec26): DS18B20 op adres, met rol (zoals VAKANTIEHUIZEN v1.23). Naam en rol horen bij het ROM-adres:
//                 Rescan houdt bekende sensoren op hun nummer, nieuwe komen achteraan, ontbrekende blijven staan
//                 ("geen antwoord", knop "vergeten", niet voor de kamersensor). Rollen: kamer (precies één, stuurt de
//                 verwarming) en meetpunt (tonen en loggen). /json: f = kamer, ah..ao = meetpunten in vaste volgorde
//                 (fout weg: bij kamer ≠ sensor 1 stond één sensor dubbel en ontbrak een andere). Config terugzetten
//                 koppelt namen en kamersensor via het adres. /settings: DS-sectie als tabel per sensor. Geen nieuwe sleutels.
// v3.21 (12dec26): OTA aanvaardt enkel ROOM-firmware: herkenningstekst ROOM_FW_ID in de firmware; /update zoekt die
//                 tijdens het opladen en breekt af (Update.abort, vóór Update.end) als hij ontbreekt. Aanleiding:
//                 11/12 per vergissing de VAKANTIEHUIZEN-sketch op de B&B. Geen /json-wijziging.
// v3.20 (5dec26):  kWh-teller (zoals VAKANTIEHUIZEN v1.19): elke s W × tijd per lamp opgeteld; NVS (kwh_px, kwh_rst) om
//                 het kwartier en vóór elke geplande herstart; knop "Op 0" op /advanced (datum van de browser).
//                 /json: nieuwe sleutels pw (W nu, totaal) en kwh (sinds reset), na p. /watt: "W;kWh" per lamp.
// v3.19 (5dec26):  vermogen live op /advanced: nieuw adres /watt ("W0,W1,…|totaal", lege waarde = geen W ingevuld),
//                 elke 3 s opgehaald samen met /json. Geen /json-wijziging.
// v3.18 (5dec26):  vermogen per lamp: /settings "W" per pixel (bij vol aan) en voor de effectstrook (vol wit), NVS-blob
//                 px_watt (31 × 0,1 W, laatste = strook, ook in config-export). /advanced: per lamp vermogen nu
//                 (W × hoogste kanaal/255, strook = gemiddelde van het beeld) en totaal. Geen /json-wijziging.
// v3.17 (5dec26):  /json in groepsvolgorde (identiteit · temperaturen · vocht/lucht · verwarming · licht/beweging ·
//                 verlichting · in/uitgangen · diagnose); zelfde sleutels en waarden. Sheet: Apps Script v1.8.
// v3.16 (5dec26):  /advanced geordend (zoals VAKANTIEHUIZEN v1.18b): VERWARMING EN VENTILATIE (bediening, regeling) ·
//                 VERLICHTING · METINGEN (één tabel Temp/Vocht/CO2/Status: Regeling, DHT22, SCD41, elke DS18B20,
//                 dauwpunt; live via id/data-k) · LICHT EN BEWEGING (LDR, MOV1/MOV2 met triggers/min, GP3) · CONTROLLER.
//                 Blokken "Alle temperatuursensoren" en "Beweging" vervallen. Geen /json-wijziging.
// v3.15 (5dec26):  OTA-beveiliging (zoals VAKANTIEHUIZEN v1.18c): /update weigert een bestand met VOLLEDIG, merged,
//                 bootloader of partitions in de naam, en elk bestand zonder app-beschrijving (byte 0 = 0xE9, byte 32 =
//                 magic 0xABCD5432). Geweigerd vóór Update.begin: er wordt niets overschreven. Geen /json-wijziging.
// v3.14 (28nov26): oude NVS-sleutel sun_en (zonlichtsensor, weg sinds v3.5) wordt bij de opstart gewist; kop
//                 ingekort. Geen /json-wijziging.
// v3.13 (28nov26): netwerklessen (DNS-reserve + regel DNS, setup enkel AP, nood-AP pauzeert bij bezoeker, geen SNTP).
//
// Alle versies: docs/VERSIEGESCHIEDENIS.md · techniek en /json: docs/TECHNIEK.md


// v2.9 FIX: Verplicht voor ESP32-C6 (RISC-V) in Arduino IDE — zonder dit werkt Serial niet correct
#define Serial Serial0

#include <WiFi.h>
#include <DNSServer.h>        // Toegevoegd om captive portal toe te voegen
#include <ESPmDNS.h>          // v3.6: mDNS terug (<kamer>.local)
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Update.h>           // Voor OTA update
#include <HTTPClient.h>       // v3.24: klok (Date-header) en dag/nacht van een ACCESS
#include "esp_cpu.h"          // v3.4.4: klokteller voor de DHT22-uitlezing
#include "driver/gpio.h"     // v3.4.4: gpio_get_level
#include "nvs.h"             // v3.4.4: NVS-bezetting in Diagnose
struct NvsNs { char name[16]; size_t used; };   // v3.4.5: hier bovenaan (vóór de automatische prototypes)
struct Plug {              // v3.26: slim stopcontact dat een lamp volgt
  uint8_t  px;             // gewone pixel
  bool     edi;            // true = Edimax, false = Shelly
  bool     want;           // gewenste stand (loop)
  int8_t   sent;           // laatst bevestigde stand, -1 = nog geen
  uint8_t  fails;          // mislukte pogingen na elkaar
  uint32_t next_ms;        // vroegste volgende poging na een fout
  char     ip[16];
  char     name[24];
};

// v3.12: labels voor config-export en -terugzetten, in de volgorde van /settings. Sleutel op '*' = reeks
// (sleutel + volgnummer, label met %d). kind: 's' gewoon, 'x' geheim (***), 'f' float (blob van 4 bytes).
// rt (terugzetten): 'b' bool, 'i' int, 'c' uchar, 'L' ulong, 'f' float, 's' tekst, 'h' blob (hex), '-' niet.
struct CfgLabel { const char* key; const char* label; char kind; char rt; };
const CfgLabel CFG_LABELS[] = {
  {"room_id",         "Kamernaam", 's', 's'},
  {"wifi_ssid",       "WiFi SSID", 's', '-'},
  {"wifi_password",   "WiFi wachtwoord", 'x', '-'},
  {"static_ip",       "Vast IP (leeg = DHCP)", 's', 's'},
  {"heat_setpoint",   "Verwarming: standaard-setpoint (graden C)", 's', 'i'},
  {"vent_request",    "Ventilatie: standaardvraag (%)", 's', 'i'},
  {"dew_en",          "Dauwpuntbeveiliging (1 = aan)", 's', 'b'},
  {"dew_margin",      "Dauwpuntmarge (graden C)", 'f', 'f'},
  {"hyst",            "Hysterese (graden C)", 'f', 'f'},
  {"sp_min",          "Minimum setpoint (graden C)", 's', 'i'},
  {"co2_lo",          "CO2 voor 0 % ventilatie (ppm)", 's', 'i'},
  {"co2_hi",          "CO2 voor 100 % ventilatie (ppm)", 's', 'i'},
  {"home_mode",       "Thuis/weg-modus (instelling)", 's', 'i'},
  {"ldr_dark",        "LDR donker-drempel", 's', 'i'},
  {"dn_src",          "Nachtlampje: bron dag/nacht (0 LDR, 1 zonklok, 2 ACCESS)", 's', 'c'},
  {"dn_peer",         "Nachtlampje: IP van de ACCESS", 's', 's'},
  {"sun_marge",       "Zonklok: marge (min, nacht = onder + marge .. op - marge)", 's', 'i'},
  {"ldr_inv",         "LDR-drempel al op de nieuwe schaal (1 = ja)", 's', 'b'},
  {"light_thresh",    "Lichtdrempel", 's', 'i'},
  {"mov_window",      "Bewegingsvenster (ms)", 's', 'L'},
  {"pixels_num",      "Aantal gewone pixels", 's', 'i'},
  {"neo_r",           "Standaardkleur rood (0-255)", 's', 'c'},
  {"neo_g",           "Standaardkleur groen (0-255)", 's', 'c'},
  {"neo_b",           "Standaardkleur blauw (0-255)", 's', 'c'},
  {"pixel_nick_*",    "Pixel %d: naam", 's', 's'},
  {"px_modes",        "Pixelmodi (per pixel 0 manueel, 1 MOV1, 2 MOV2, 3 nachtlampje)", 's', 's'},
  {"px_cols",         "Pixelkleuren (per pixel: aan + R G B, hex)", 's', 'h'},
  {"px_watt",         "Vermogen per lamp bij vol aan (0,1 W per pixel, laatste = strook, hex)", 's', 'h'},   // v3.18
  {"plug_*",          "Pixel %d: stopcontacten (ip:naam, E voor het ip = Edimax)", 's', 's'},   // v3.26
  {"kwh_px",          "Teller: verbruik per lamp (Wh als float, hex) - niet teruggezet", 's', '-'},   // v3.20
  {"kwh_rst",         "Teller: laatste reset (s sinds 1970, tijd van de browser) - niet teruggezet", 's', '-'},
  {"co2_en",          "SCD41 (CO2) aanwezig (1 = ja)", 's', 'b'},
  {"mov2_en",         "MOV2 aanwezig (1 = ja)", 's', 'b'},
  {"tstat_en",        "Hardware-thermostaat aanwezig (1 = ja)", 's', 'b'},
  {"adc_en",          "Generic ADC (GP3) aan (1 = ja)", 's', 'b'},
  {"adc_name",        "Generic ADC: naam", 's', 's'},
  {"adc_fac",         "Generic ADC: factor spanningsdeler", 'f', 'f'},
  {"scd_asc",         "SCD41 automatische kalibratie (1 = aan)", 's', 'b'},
  {"scd_toff",        "SCD41 temperatuuroffset (graden C)", 'f', 'f'},
  {"scd_ref",         "SCD41 CO2 buitenlucht (ppm)", 's', 'i'},
  {"serial_verbose",  "Seriele statusrapporten (1 = aan)", 's', 'b'},
  {"serial_intv",     "Seriele statusrapporten: interval (s)", 's', 'i'},
  {"ds_count",        "DS18B20: aantal geregistreerd", 's', '-'},
  {"ds_addr_*",       "DS18B20 %d: adres (0 = sensor 1)", 's', '-'},
  {"ds_nick_*",       "DS18B20 %d: naam", 's', 's'},
  {"ds_primary",      "Kamersensor (DS18B20), nummer (0 = sensor 1)", 's', 'i'},
  {"fx",              "Effectstrook: instellingen (hex)", 's', 'h'},
  {"curr_setpoint",   "Bediening: gekozen temperatuur (graden C)", 's', 'i'},
  {"home_mode_state", "Bediening: thuis (1) / uit (0)", 's', 'i'},
  {"pixel_mode_0",    "Bediening: pixel MOV1 AUTO/MANUEEL", 's', 'i'},
  {"pixel_mode_1",    "Bediening: pixel MOV2 AUTO/MANUEEL", 's', 'i'},
  {"pixel_on_*",      "Bediening: pixel %d aan", 's', 'b'},
  {"pixel_user_on_*", "Bediening: pixel %d aan (gebruiker)", 's', 'b'},
  {"px_ovr",          "Bediening: pixels tijdelijk overschreven", 's', 's'},
  {"bed_state",       "Bediening: bed-modus aan", 's', 'b'},
  {"fade_duration",   "Bediening: dim-snelheid (s)", 's', 'i'},
  {"light_on_min",    "Bediening: licht-aan tijd (min)", 's', 'i'},
};
const int CFG_LABELS_N = sizeof(CFG_LABELS) / sizeof(CFG_LABELS[0]);
// v3.8b: effectstrook (één NVS-blob "fx"); hier bovenaan vóór de automatische prototypes
struct FxCfgV38 {          // v3.8b-indeling (31 bytes), enkel voor de migratie
  int8_t from, to; uint8_t mode, eff, col_en, r, g, b, speed, bri; char name[21];
};
struct FxCfg {             // v3.10: strook = N pixels na de gewone pixels
  uint16_t len;            // aantal strookpixels (0 = geen strook, max. 300)
  uint8_t mode;            // 0 manueel, 1 MOV1, 2 MOV2, 3 nachtlampje
  uint8_t eff;             // 0 vast, 1 samen ademen, 2 één voor één ademen, 3 looplicht, 4 regenboog, 5 kleurwissel
  uint8_t col_en, r, g, b; // eigen kleur
  uint8_t speed;           // seconden per golf (2–60, v3.11)
  uint8_t bri;             // max. helderheid % (5–100)
  uint8_t maxA;            // v3.10: max. stroom in A (1–20)
  char    name[21];
};
#define MAX_PIXELS 20      // v3.10: gewone pixels/Powerpixels
#define FX_MAX_LEN 300     // v3.10: max. strookpixels
#include <OneWireNg_CurrentPlatform.h>  // C6 compatibel (vervangt OneWire + DallasTemperature)

#include <Adafruit_NeoPixel.h>
#include <time.h>
#include <math.h>            // Voor sin() in dimmer engine
#include <Preferences.h>     // NVS library voor Preferences
#include <string.h>          // Voor memset()
#include <nvs.h>
#include <nvs_flash.h>
#include "landing.h"     // v3.1: landingspagina "/"
#include <esp_system.h>      // v3.2: esp_reset_reason()
#include <esp_attr.h>        // v3.3: RTC_NOINIT_ATTR voor "laatste stap"
#include <Wire.h>             // v3.4: I2C voor de SCD41
#include <SensirionI2cScd4x.h> // v3.4: bibliotheek "Sensirion I2C SCD4x" (+ "Sensirion Core")
#include "hal/usb_serial_jtag_ll.h"  // v3.4.2: USB-functie van IO12/IO13 uitschakelen

// v3.4.2: IO12/IO13 (USB D-/D+) zijn op het shield gewone pinnen (IO13 = I2C SDA). Met USB CDC aan kan dat niet.
#if ARDUINO_USB_CDC_ON_BOOT
#error "ROOM v3.4.2+: zet in de Arduino IDE Tools -> USB CDC On Boot op Disabled (seriele monitor via de poort UART)"
#endif

// v3.4.2: maak IO12/IO13 los van de ingebouwde USB-PHY (pad uit, interne pull-ups uit)
void releaseUsbPins() {
  usb_serial_jtag_pull_override_vals_t none = {};   // dp_pu = dp_pd = dm_pu = dm_pd = false
  usb_serial_jtag_ll_phy_enable_pull_override(&none);
  usb_serial_jtag_ll_phy_enable_pad(false);
}

#define ROOM_VERSION "v3.26"  // v3.2: enige plaats met het versienummer
// v3.21: herkenningstekst — zit in elke ROOM-firmware; /update weigert een bestand zonder (andere sketch)
const char ROOM_FW_ID[] = "ZARLAR-ROOM-FW-ID";
static bool   ota_id_found = false;
static uint8_t ota_id_tail[sizeof(ROOM_FW_ID)];   // laatste bytes van het vorige stuk (tekst over twee stukken)
static size_t ota_id_tail_len = 0;
static bool otaFindId(const uint8_t* b, size_t n) {
  const size_t L = sizeof(ROOM_FW_ID) - 1;
  for (size_t i = 0; i + L <= n; i++) if (b[i] == 'Z' && memcmp(b + i, ROOM_FW_ID, L) == 0) return true;
  return false;
}
static void otaScanId(const uint8_t* data, size_t len) {
  if (ota_id_found || len == 0) return;
  const size_t T = sizeof(ROOM_FW_ID) - 2;                    // staart = lengte tekst - 1
  uint8_t join[2 * sizeof(ROOM_FW_ID)];                       // staart van vorig stuk + begin van dit stuk
  size_t m = min(len, T);
  memcpy(join, ota_id_tail, ota_id_tail_len); memcpy(join + ota_id_tail_len, data, m);
  if (otaFindId(join, ota_id_tail_len + m) || otaFindId(data, len)) { ota_id_found = true; return; }
  if (len >= T) { memcpy(ota_id_tail, data + len - T, T); ota_id_tail_len = T; }
  else {                                                      // kort stuk: oude staart aanvullen
    size_t keep = min(ota_id_tail_len, T - len);
    memmove(ota_id_tail, ota_id_tail + ota_id_tail_len - keep, keep);
    memcpy(ota_id_tail + keep, data, len); ota_id_tail_len = keep + len;
  }
}

// v3.2: reden van de laatste herstart, leesbaar
esp_reset_reason_t boot_reason = ESP_RST_UNKNOWN;
uint32_t boot_count = 0;
const char* resetReasonText(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "Stroom aangezet";
    case ESP_RST_EXT:       return "Reset-knop / extern";
    case ESP_RST_SW:        return "Software (OTA, instellingen of serieel R)";
    case ESP_RST_PANIC:     return "CRASH (fout in de software)";
    case ESP_RST_INT_WDT:   return "Watchdog (interrupt)";
    case ESP_RST_TASK_WDT:  return "Watchdog (taak hing vast)";
    case ESP_RST_WDT:       return "Watchdog (andere)";
    case ESP_RST_DEEPSLEEP: return "Uit diepe slaap";
    case ESP_RST_BROWNOUT:  return "Spanningsdip (brown-out)";
    case ESP_RST_SDIO:      return "SDIO";
    default:                return "Onbekend";
  }
}

// v3.3: "LAATSTE STAP" — overleeft watchdog, crash en software-herstart (niet stroom uit).
// Twee sporen: de loop-taak en de webserver-taak (AsyncTCP) lopen apart.
enum CrumbLoop : uint8_t {
  CL_NONE = 0, CL_SETUP, CL_WIFI, CL_SERIAL, CL_FADE, CL_PIR, CL_PIXLOGIC, CL_HEAT,
  CL_DSSCAN, CL_IDLE, CL_NVS, CL_DHT, CL_DS, CL_LDR, CL_ADC, CL_CO2, CL_REST, CL_WIFILOST, CL_COUNT
};
const char* const CRUMB_LOOP_TXT[CL_COUNT] = {
  "onbekend", "opstarten (setup)", "WiFi-controle", "seriële commando's", "pixels dimmen/tonen",
  "PIR lezen", "pixel-logica", "verwarmingslogica", "DS18B20 opnieuw zoeken", "wachten (rust)",
  "NVS schrijven (heap-log)", "DHT22 lezen", "DS18B20 lezen", "LDR lezen", "Generic ADC lezen (GP3)",
  "SCD41 lezen (I2C)", "berekeningen", "WiFi weg > 15 min (herstart)"
};
enum CrumbWeb : uint8_t {
  CW_NONE = 0, CW_LANDING, CW_ADVANCED, CW_JSON, CW_CAPS, CW_SETTINGS, CW_SAVE, CW_OTA,
  CW_PIXEL, CW_COLOR, CW_HOME, CW_SETPOINT, CW_OTHER, CW_COUNT
};
const char* const CRUMB_WEB_TXT[CW_COUNT] = {
  "geen", "/ (landingspagina)", "/advanced", "/json", "/capabilities", "/settings", "/save_settings",
  "/update (OTA)", "pixel aan/uit", "kleur", "thuis/weg", "setpoint", "andere opdracht"
};
#define CRUMB_MAGIC 0x5A524D33UL   // "ZRM3"
RTC_NOINIT_ATTR uint32_t crumb_magic;
RTC_NOINIT_ATTR uint8_t  crumb_loop;     // huidige stap in loop()
RTC_NOINIT_ATTR uint8_t  crumb_web;      // laatste webopdracht
RTC_NOINIT_ATTR uint32_t crumb_web_s;    // uptime (s) van die webopdracht
RTC_NOINIT_ATTR uint32_t crumb_up_s;     // laatst gekende uptime (s)
static inline void crumbL(uint8_t c) { crumb_loop = c; }
static inline void crumbW(uint8_t c) { crumb_web = c; crumb_web_s = millis() / 1000; }
char prev_step[96] = "";   // v3.3: laatste stap vóór deze herstart (voor /settings)
Preferences preferences;     // Globale Preferences instantie


// ============== PIN DEFINITIONS (ESP32-C6 via Photon Shield) ==============
#define DHT_PIN        6   // IO6  - DHT22 data         (was GPIO18)
#define ONE_WIRE_PIN   3   // IO3  - DS18B20 OneWire     (was GPIO4)
#define PIR_MOV1       5   // IO5  - MOV1 PIR            (was GPIO17)
#define PIR_MOV2      19   // IO19 - MOV2 PIR            (was GPIO26)
#define FREE_IO12     12   // v3.5.2: vrij (was Sharp stof-LED) — gewone ingang
#define FREE_IO7       7   // v3.5.2: vrij (was Sharp stof analoog) — gewone ingang
#define LDR_ANALOG     1   // IO1  - LDR1 analog         (was GPIO33, 10k pull-up naar 3V3!)
// IO18 vrij sinds v3.4 (was CO2 PWM) — gepland voor GP4 (v3.9)
#define I2C_SDA       13   // v3.4: IO13 - I2C SDA (SCD41)
#define I2C_SCL       11   // v3.4: IO11 - I2C SCL (SCD41)
#define TSTAT_PIN     10   // IO10 - TSTAT switch        (was GPIO27)
#define GP3_ADC_PIN    2   // IO2  - GP3: Generic ADC (v3.5.2; was beam/LDR2, GPIO14)
#define NEOPIXEL_PIN   4   // IO4  - Pixels data         (was GPIO16)

// ============== SENSOR HEALTH THRESHOLDS (v2.8) ==============
// Aanpasbaar per kamer — gebruikt in sensorWarn() C++ + sw() JavaScript
#define SENSOR_TEMP_MIN  -10.0f  // °C  — onder = sensor defect (rood). v3.5: was 5 °C (gaf valse "defect" en eindeloos verwarmen)
#define SENSOR_TEMP_MAX   40.0f  // °C  — boven = sensor defect (rood)
#define SENSOR_HUMI_MIN   10     // %   — onder = sensor defect (rood)
#define SENSOR_HUMI_MAX   99     // %   — boven = sensor defect (rood)
#define SENSOR_RSSI_WARN  (-75)  // dBm — zwak signaal (oranje)
#define SENSOR_RSSI_CRIT  (-85)  // dBm — kritiek signaal (rood)


// NVS keys (const voor netheid en veiligheid)
const char* NVS_ROOM_ID             = "room_id";
const char* NVS_WIFI_SSID           = "wifi_ssid";
const char* NVS_WIFI_PASS           = "wifi_password";
const char* NVS_STATIC_IP           = "static_ip";
const char* NVS_HEATING_SETPOINT    = "heat_setpoint";
const char* NVS_VENT_REQUEST        = "vent_request";
const char* NVS_CO2_LO               = "co2_lo";          // v3.4.3: ppm voor 0 % ventilatie
const char* NVS_CO2_HI               = "co2_hi";          // v3.4.3: ppm voor 100 % ventilatie
const char* NVS_DEW_MARGIN          = "dew_margin";
const char* NVS_DEW_EN              = "dew_en";          // v3.8: dauwpuntbeveiliging aan/uit (standaard aan)
const char* NVS_HYST                = "hyst";            // v3.8: hysterese °C (standaard 1,0)
const char* NVS_SP_MIN              = "sp_min";          // v3.8: minimum setpoint °C (standaard 10)
const char* NVS_HOME_MODE           = "home_mode";
const char* NVS_LIGHT_THRESHOLD     = "light_thresh";
const char* NVS_MOV_WINDOW          = "mov_window";
const char* NVS_LDR_DARK            = "ldr_dark";
const char* NVS_LDR_INV             = "ldr_inv";         // v3.5.3: drempel al omgerekend naar de nieuwe schaal
const char* NVS_CO2_ENABLED         = "co2_en";          // v3.4: = SCD41 aan/uit
const char* NVS_SCD_ASC             = "scd_asc";         // v3.4: bool, automatische kalibratie (standaard aan)
const char* NVS_SCD_TOFF            = "scd_toff";        // v3.4: float, temperatuuroffset °C (standaard 4,0)
const char* NVS_SCD_REF             = "scd_ref";         // v3.6.3: int, CO2 buitenlucht ppm (ASC-doel + FRC, standaard 420)
const char* NVS_MOV2_ENABLED        = "mov2_en";
const char* NVS_TSTAT_ENABLED       = "tstat_en";
const char* NVS_ADC_ENABLED         = "adc_en";          // v3.5.2: Generic ADC (GP3) aan/uit
const char* NVS_ADC_NAME            = "adc_name";        // v3.5.2: bijnaam
const char* NVS_ADC_FACTOR          = "adc_fac";         // v3.5.2: factor spanningsdeler
const char* NVS_NEO_R               = "neo_r";
const char* NVS_NEO_G               = "neo_g";
const char* NVS_NEO_B               = "neo_b";
const char* NVS_PIXELS_NUM          = "pixels_num";
const char* NVS_BED_STATE           = "bed_state";       // bool: bed AAN/UIT
const char* NVS_SERIAL_VERBOSE      = "serial_verbose";  // bool: statusrapport aan/uit
const char* NVS_SERIAL_INTERVAL     = "serial_intv";     // int: interval serial rapport in seconden
const char* NVS_CURRENT_SETPOINT    = "curr_setpoint";   // int: huidige gekozen temperatuur
const char* NVS_FADE_DURATION       = "fade_duration";   // int: dim-snelheid in seconden (1-10)
const char* NVS_LIGHT_ON_MIN        = "light_on_min";    // int: licht-aan tijd in minuten (0-30, default 0=5s)
const char* NVS_HOME_MODE_STATE     = "home_mode_state"; // int: 0 = Uit, 1 = Thuis
const char* NVS_PIXEL_NICK_BASE     = "pixel_nick_";     // Pixel nicknames: keys "pixel_nick_0" t/m "pixel_nick_29"
const char* NVS_PIXEL_ON_BASE       = "pixel_on_";       // Voor pixel_on[0..29]
const char* NVS_PIXEL_USER_ON_BASE  = "pixel_user_on_";  // Voor pixel_user_on[0..29]
const char* NVS_PIXEL_MODE_0        = "pixel_mode_0";    // AUTO/MANUEEL voor MOV1
const char* NVS_PIXEL_MODE_1        = "pixel_mode_1";    // AUTO/MANUEEL voor MOV2 (alleen als mov2_enabled)
// DS18B20 multi-sensor (v1.3)
const char* NVS_DS_COUNT            = "ds_count";        // Aantal gevonden sensoren
const char* NVS_DS_PRIMARY          = "ds_primary";      // Index van primaire sensor (room_temp)



// Initialize libraries
// v3.4.4: eigen DHT22-uitlezing (zie changelog)
uint32_t dht_reads = 0, dht_fails = 0;   // sinds de opstart
bool hist_write_failed = false;          // v3.4.4: bewaren herstartgeschiedenis mislukt
volatile bool nvs_cleanup_requested = false;  // v3.4.5: via /nvs_cleanup, uitgevoerd in loop()
// v3.5.1: veilige OTA
char ota_err[112] = "";                       // eerste fout van de lopende/laatste upload ("" = geen)
char ota_last_fail[112] = "";                  // reden van de laatste mislukte upload (voor Diagnose)
bool ota_done = false;                        // laatste upload correct afgerond (Update.end(true) OK)
uint32_t ota_fail_count = 0;                  // mislukte uploads sinds de opstart
volatile unsigned long restart_at = 0;        // millis() waarop loop() herstart (0 = geen)
volatile uint8_t restart_cause = 0;           // v3.5.2: CrumbWeb-code van wie de herstart vroeg

// v3.4.5: naamruimtes die deze sketch (of het systeem) gebruikt — die blijven altijd staan
bool nvsKeepNamespace(const char* ns) {
  return !strcmp(ns, "room-config") || !strcmp(ns, "crash-log") ||
         !strncmp(ns, "nvs.", 4) || !strcmp(ns, "phy") || !strcmp(ns, "misc");
}

// v3.4.5: overzicht van de naamruimtes in NVS (naam + gebruikte vakjes). Geeft het aantal terug.
int nvsListNamespaces(NvsNs* out, int max) {
  int n = 0;
  nvs_iterator_t it = NULL;
  esp_err_t res = nvs_entry_find(NVS_DEFAULT_PART_NAME, NULL, NVS_TYPE_ANY, &it);
  while (res == ESP_OK) {
    nvs_entry_info_t info;
    nvs_entry_info(it, &info);
    bool seen = false;
    for (int i = 0; i < n; i++) if (!strcmp(out[i].name, info.namespace_name)) { seen = true; break; }
    if (!seen && n < max) { strlcpy(out[n].name, info.namespace_name, sizeof(out[n].name)); out[n].used = 0; n++; }
    res = nvs_entry_next(&it);
  }
  nvs_release_iterator(it);
  for (int i = 0; i < n; i++) {
    nvs_handle_t h;
    if (nvs_open(out[i].name, NVS_READONLY, &h) == ESP_OK) { nvs_get_used_entry_count(h, &out[i].used); nvs_close(h); }
  }
  return n;
}

// v3.4.5: wis alle naamruimtes die niet van deze sketch zijn (zie nvsKeepNamespace)
void nvsCleanup() {
  NvsNs ns[24];
  int n = nvsListNamespaces(ns, 24);
  for (int i = 0; i < n; i++) {
    if (nvsKeepNamespace(ns[i].name)) continue;
    nvs_handle_t h;
    if (nvs_open(ns[i].name, NVS_READWRITE, &h) == ESP_OK) {
      nvs_erase_all(h); nvs_commit(h); nvs_close(h);
      Serial.printf("[NVS] gewist: %s (%u vakjes)\n", ns[i].name, (unsigned)ns[i].used);
    }
  }
}

// Wacht zolang de lijn op 'level' staat, max. max_us. Geeft de duur in µs terug, of -1 bij time-out.
static inline int32_t dhtWait(int level, uint32_t max_us, uint32_t cyc_per_us) {
  uint32_t start = esp_cpu_get_cycle_count();
  uint32_t limit = max_us * cyc_per_us;
  while (gpio_get_level((gpio_num_t)DHT_PIN) == level) {
    if (esp_cpu_get_cycle_count() - start > limit) return -1;
  }
  return (int32_t)((esp_cpu_get_cycle_count() - start) / cyc_per_us);
}

// Lees de DHT22: true + t (°C) en h (%) bij een geldige meting, anders false en NaN.
bool dhtRead22(float &t, float &h) {
  t = NAN; h = NAN;
  dht_reads++;
  uint8_t d[5] = {0, 0, 0, 0, 0};
  uint32_t cpu = getCpuFrequencyMhz();
  // Startsignaal: 1,1 ms laag (DHT22 vraagt ≥ 1 ms), dan loslaten (pull-up)
  pinMode(DHT_PIN, OUTPUT);
  digitalWrite(DHT_PIN, LOW);
  delayMicroseconds(1100);
  pinMode(DHT_PIN, INPUT_PULLUP);
  bool ok = true;
  noInterrupts();                                    // tijdkritisch: hooguit ±5 ms
  if (dhtWait(1, 200, cpu) < 0) ok = false;          // sensor trekt laag na 20–40 µs
  if (ok && dhtWait(0, 100, cpu) < 0) ok = false;    // antwoord laag ±80 µs
  if (ok && dhtWait(1, 100, cpu) < 0) ok = false;    // antwoord hoog ±80 µs
  for (int i = 0; ok && i < 40; i++) {
    if (dhtWait(0, 100, cpu) < 0) { ok = false; break; }       // ±50 µs laag
    int32_t hi = dhtWait(1, 100, cpu);                          // 26–28 µs = 0, ±70 µs = 1
    if (hi < 0) { ok = false; break; }
    d[i / 8] <<= 1;
    if (hi > 40) d[i / 8] |= 1;
  }
  interrupts();
  if (!ok || (uint8_t)(d[0] + d[1] + d[2] + d[3]) != d[4]) { dht_fails++; return false; }
  h = ((d[0] << 8) | d[1]) * 0.1f;
  float tt = (((d[2] & 0x7F) << 8) | d[3]) * 0.1f;
  t = (d[2] & 0x80) ? -tt : tt;
  return true;
}
OneWireNg_CurrentPlatform ow(ONE_WIRE_PIN, false);  // C6 compatibel 1-Wire
Adafruit_NeoPixel pixels(1, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);  // Tijdelijk 1, lengte wordt in setup() gezet
AsyncWebServer server(80);




// Room-specifieke instellingen (worden uit NVS geladen)
// v2.10: String → char[] (BSS i.p.v. heap) — patroon uit HVAC v1.11
char room_id[32]           = "Testroom";      // Default bij eerste flash
// mdns_name verwijderd (v2.10) — ongebruikt na MDNS.begin() verwijdering in v2.9
char wifi_ssid[64]         = "netwerknaam";
char wifi_pass[64]         = "paswoord";
char static_ip_str[20]     = "192.168.xx.xx"; // Wordt omgezet naar IPAddress
char pixel_nicknames[30][32];                  // v2.10: char[30][32] i.p.v. String[30] — ~1.5KB heap bespaard
char mac_address[20]       = "";              // Voor display in settings



// Configureerbare defaults
int heating_setpoint_default = 20;
int vent_request_default     = 25;  // v2.21: default 0→25%
int co2_vent_lo              = 600;   // v3.4.3: ppm → 0 % ventilatie
int co2_vent_hi              = 1200;  // v3.4.3: ppm → 100 % ventilatie
float dew_safety_margin      = 2.0;
bool  dew_prot_en            = true;   // v3.8
float heat_hyst              = 1.0f;   // v3.8
int   sp_min                 = 10;     // v3.8
float eff_setpoint           = 20.0f;  // v3.8: effectief setpoint (ak)
bool  dew_raises             = false;  // v3.8: dauwpunt trekt het doel op
int home_mode_default        = 0;              // 0 = Weg
int light_dark_threshold     = 50;
unsigned long mov_window_ms  = 60000;
int ldr_dark_threshold       = 50;



// Optionele feature enables (default 1 = aan)
bool co2_enabled   = false;  // v1.7: default false. v3.4: = SCD41 aan/uit
// v3.4: SCD41
SensirionI2cScd4x scd;
bool  scd_asc        = true;    // automatische zelfkalibratie
float scd_toff       = 4.0f;    // temperatuuroffset (°C), Sensirion-standaard
int   scd_ref        = 420;     // v3.6.3: CO2 buitenlucht (ppm): ASC-streefwaarde en FRC-waarde
bool  scd_ok         = false;   // sensor antwoordt en meet
uint64_t scd_serial  = 0;
uint32_t scd_errors  = 0;       // leesfouten sinds de opstart
uint8_t  scd_err_run = 0;       // fouten op rij
unsigned long scd_started_ms = 0;  // start van de periodieke meting
unsigned long scd_last_ok_ms = 0;  // laatste geldige meting
unsigned long scd_last_poll  = 0;
unsigned long scd_last_try   = 0;  // laatste init-poging
volatile bool scd_frc_requested = false;  // kalibratie gevraagd via /scd_frc, uitgevoerd in loop()
char  scd_frc_result[64] = "";
char  scd_diag[160] = "";        // v3.4.1: stap + foutmelding + I2C-scan bij "ontbreekt"
float scd_temp = 0.0f;          // al
int   scd_humi = 0;             // am
bool mov2_enabled  = true;
bool tstat_enabled = true;
bool  adc_enabled  = false;     // v3.5.2: Generic ADC op GP3 (IO2)
char  adc_name[21] = "";        // v3.5.2: bijnaam ("" = "Generic ADC")
float adc_factor   = 1.0f;      // v3.5.2: spanningsdeler (gemeten V × factor)
float adc_volt     = NAN;       // v3.5.2: laatste waarde in V (NAN = uit)
bool serial_verbose = true;   // Statusrapport elke 15s via serial
int  serial_interval = 15;   // v1.8: interval serial rapport in seconden (instelbaar in /settings, 5-30s)
int pixels_num     = 8;     // Default. Configureerbaar via NVS (1-30)
int num_mov_pixels = 2;     // Wordt in setup() aangepast op basis van mov2_enabled


// AP mode (Access Point)
bool ap_mode_active = false;  // Track of we in AP fallback zitten
DNSServer dnsServer;
const byte DNS_PORT = 53;

// v3.6: WiFi-bewaking en mDNS
bool wifi_configured = false;               // er is een echte SSID ingesteld
bool ap_rescue = false;                     // nood-AP actief (SSID ingesteld, router onbereikbaar)
bool rescue_paused = false;                 // v3.13: nood-AP met bezoeker -> niet naar de router zoeken
bool static_ip_used = false;                // v3.13: vast IP ingesteld (DNS dan zelf zetten)
IPAddress static_gw;                        // v3.13: router = eerste DNS bij een vast IP
volatile uint32_t wifi_drops = 0;           // verbinding weggevallen sinds de opstart
volatile uint8_t  wifi_last_reason = 0;     // laatste reden (wifi_err_reason_t)
volatile bool     wifi_got_ip = false;      // vlag: (opnieuw) een IP gekregen → mDNS herstarten in loop()
unsigned long wifi_connected_since = 0;     // millis() van de huidige verbinding (0 = niet verbonden)
unsigned long wifi_lost_since = 0;          // millis() sinds de verbinding weg is (0 = verbonden)
unsigned long wifi_last_try = 0;            // laatste herverbindingspoging
#define WIFI_RETRY_MS    30000UL            // elke 30 s opnieuw proberen
#define WIFI_RESTART_MS  (15UL * 60000UL)   // na 15 min zonder WiFi → herstart
char mdns_host[32] = "room";
bool mdns_ok = false;

// v3.6: mDNS-naam uit de kamernaam: kleine letters, a-z/0-9/streepje
void makeMdnsHost() {
  int n = 0;
  for (const char* c = room_id; *c && n < (int)sizeof(mdns_host) - 1; c++) {
    char ch = tolower((unsigned char)*c);
    if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')) mdns_host[n++] = ch;
    else if (n > 0 && mdns_host[n - 1] != '-') mdns_host[n++] = '-';
  }
  while (n > 0 && mdns_host[n - 1] == '-') n--;
  mdns_host[n] = 0;
  if (n == 0) strcpy(mdns_host, "room");
}

const char* wifiReasonText(uint8_t r) {
  switch (r) {
    case 0:   return "geen";
    case WIFI_REASON_BEACON_TIMEOUT:        return "signaal weg (router uit of te ver)";
    case WIFI_REASON_NO_AP_FOUND:           return "netwerk niet gevonden (router uit?)";
    case WIFI_REASON_AUTH_FAIL:             return "aanmelden mislukt (wachtwoord?)";
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:     return "wachtwoord fout of zwak signaal";
    case WIFI_REASON_ASSOC_LEAVE:           return "zelf afgemeld";
    case WIFI_REASON_AUTH_EXPIRE:
    case WIFI_REASON_ASSOC_EXPIRE:          return "router reageerde niet meer";
    case WIFI_REASON_CONNECTION_FAIL:       return "verbinden mislukt";
    default: return WiFi.disconnectReasonName((wifi_err_reason_t)r);
  }
}

// v3.6: WiFi-gebeurtenissen (lopen in de WiFi-taak: enkel tellers en vlaggen zetten)
void onWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
  if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    wifi_last_reason = info.wifi_sta_disconnected.reason;
    if (wifi_connected_since) { wifi_drops++; wifi_connected_since = 0; }
  } else if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
    wifi_connected_since = millis();
    wifi_got_ip = true;
  }
}

void startMdns() {
  MDNS.end();
  mdns_ok = MDNS.begin(mdns_host);
  if (mdns_ok) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("[mDNS] actief: http://%s.local/\n", mdns_host);
  } else {
    Serial.println("[mDNS] starten mislukt");
  }
}
bool rescan_ds_requested = false;  // v2.4 FIX 5: vlag voor async-safe rescan vanuit loop()
volatile int ds_forget_req = -1;   // v3.22: /ds_forget → loop() (de loop leest de DS-tabellen)
volatile bool settings_apply_req = false;   // v3.23: /save_settings zonder herstart → applyLiveSettings() in loop()



// HVAC Variabelen
float room_temp = NAN;      // Berekende kamertemp: DS18B20 → DHT22 → SCD41 (v3.5); NAN = geen geldige temperatuur
bool  room_temp_ok = false; // v3.5: er is een geldige kamertemperatuur
const char* room_temp_src = "";  // v3.5: bron (DS18B20, DHT22, SCD41)
#define FROST_ON_MIN 15     // v3.5: vorstbeveiliging — minuten per uur verwarming aan
#define FROST_GRACE_MS 180000UL      // v3.8.1: eerste 3 min na de opstart geen vorstbeveiliging
unsigned long frost_since = 0;       // v3.8.1: begin van de huidige periode zonder geldige temperatuur (0 = er is er één)
char temp_melding[48] = ""; // v2.7: char[] i.p.v. String — geen heap-alloc in 60s-gate
int heating_setpoint = 20;  // aa: Gewenste temp (integer, default 20)
int heating_on = 0;         // b: Verwarming aan (0/1)
int vent_percent = 0;       // g: Ventilatie % (0-100)
// v2.21: heating_mode + vent_mode verwijderd — verwarming altijd AUTO, ventilatie altijd via slider of CO2
int home_mode = 1;          // 1 = Thuis (hardware thermostaat prioriteit), 0 = Uit (ESP regelt met anti-condens)


// Sensor variabelen
float temp_dht = NAN, temp_ds = NAN, humi = 0, dew = 0;  // v3.5: NAN tot de eerste geldige meting
int light_ldr = 0, co2 = 0;  // v3.5.2: sun_light en dust weg
int tstat_on = 0, mov1_triggers = 0, mov2_triggers = 0;
int mov1_light = 0, mov2_light = 0;
unsigned long uptime_sec = 0;
int dew_alert = 0;       // Voor k: DewAlert (temp_ds < dew ? 1 : 0)  
int night = 0;           // o: nacht (v3.9: = is_dark, met hysterese en 10 s stabiliteit)
bool is_dark = false;          // v3.9: donker volgens de LDR (hysterese + 10 s stabiel)
float ldr_avg = -1.0f;         // v3.9: uitgevlakte LDR (−1 = nog geen meting)
unsigned long ldr_last_ms = 0, dark_cand_since = 0;
int bed = 0;             // Voor r: Bed switch (0/1, hardcoded initieel 0, later togglebaar)  
uint8_t neo_r = 255;       // Voor s: R waarde (hardcoded 255)  
uint8_t neo_g = 255;       // Voor t: G waarde (hardcoded 255)  
uint8_t neo_b = 255;       // Voor u: B waarde (hardcoded 255)  

// DS18B20 multi-sensor (v1.3) - v3.7: max 6 sensors op 1 bus
#define DS_MAX_SENSORS 6
int ds_count = 0;                          // Aantal gevonden sensoren
OneWireNg::Id ds_addrs[DS_MAX_SENSORS];    // 8-byte adressen
float temp_ds_arr[DS_MAX_SENSORS];         // Temperaturen per sensor (v3.5: NAN = geen geldige meting)
unsigned long ds_last_ok_ms[DS_MAX_SENSORS];  // v3.5: tijdstip laatste geldige meting per sensor
#define DS_STALE_MS 180000UL                // v3.5: 3 min zonder geldige meting = ongeldig
char ds_nicknames[DS_MAX_SENSORS][48];     // v2.10: char[4][48] i.p.v. String[4]
int ds_primary = 0;                        // Index van primaire sensor → room_temp
uint8_t  ds_err_run[DS_MAX_SENSORS];       // v3.7: fouten op rij per sensor
uint32_t ds_err_total[DS_MAX_SENSORS];     // v3.7: fouten totaal sinds de opstart
#define DS_ERR_MISSING 3                   // v3.7: 3 fouten op rij → "ontbreekt"
// v3.7: /json-sleutels DS18B20; v3.22: [0] = kamer, [1..5] = meetpunten (zie dsJsonKey)
const char* const DS_JSON_KEY[DS_MAX_SENSORS] = { "f", "ah", "ai", "aj", "an", "ao" };
// v3.7: DHT22 — laatste geldige meting blijft 5 min bruikbaar
float dht_t_last = NAN, dht_h_last = NAN;
unsigned long dht_last_ok_ms = 0;
uint32_t dht_err_run = 0;
#define DHT_STALE_MS 300000UL
const char* humi_src = "";                 // v3.7: bron van het vocht (DHT22 / SCD41)
bool humi_ok = false;


// Pixel specifieke arrays
// v3.8a: pixelmodi per pixel
#define PXM_MAN   0   // manueel aan/uit
#define PXM_MOV1  1   // beweging MOV1
#define PXM_MOV2  2   // beweging MOV2
#define PXM_NIGHT 3   // nachtlampje
uint8_t px_mode[30];          // modus per pixel
uint8_t px_ovr[30];           // 1 = altijd aan (beweging, persistent) / handmatig omgeschakeld (nachtlampje)
bool    px_ovr_on[30];        // nachtlampje: gewenste stand tijdens handmatige omschakeling
bool    px_col_en[30];        // eigen kleur aan
uint8_t px_col[30][3];        // eigen kleur RGB
int     last_dark_state = -1; // nachtlampje: overgang dag/nacht wist de handmatige omschakeling (v3.24: van lampNight)
// v3.24: bron dag/nacht voor het nachtlampje
uint8_t  dn_src = 0;           // 0 LDR (kamer), 1 zonklok, 2 ACCESS
char     dn_peer[16] = "";     // IP van de ACCESS
int      sun_marge = 0;        // min
uint32_t clk_epoch = 0, clk_ms = 0, clk_try = 0;   // UTC-tijd op millis() clk_ms
bool     clk_tried = false;
uint32_t peer_ok_ms = 0, peer_try = 0; bool peer_nt = true;
// v3.8b: effectstrook
FxCfg   fx = { 0, 0, 2, 0, 255, 255, 255, 6, 100, 4, "Effectstrook" };
uint8_t fx_ovr = 0;           // nachtlampje: handmatig omgeschakeld (beweging "altijd aan" staat in px_ovr[FXI])
bool    fx_ovr_on = false;    // nachtlampje: gewenste stand tijdens handmatige omschakeling
bool    fx_on = false;        // strook hoort te branden
float   fx_level = 0.0f;      // 0..1, zacht aan/uit
FxCfg   fx_new;               // v3.8b.1: nieuwe instellingen uit /set_fx, toegepast in loop()
// v3.10: de strook is één "lamp" met index FXI (= aantal gewone pixels) in t, u, tegels en tik
#define FXI pixels_num
volatile bool fx_apply_req = false;
// v3.8b: DS18B20 niet-blokkerend
bool    ds_conv_pending = false;
unsigned long ds_conv_ms = 0;
bool pixel_on[30] = {false}; // Voor alle pixels
bool pixel_user_on[30] = {false};   // Manuele intentie (persistent)
uint16_t px_watt[31] = {0};         // v3.18: vermogen bij vol aan, in 0,1 W; [30] = effectstrook (vol wit)
// v3.20: kWh-teller — Wh per lamp ([30] = strook), bewaard om het kwartier en vóór een geplande herstart
float   kwh_wh[31] = {0};
long    kwh_reset_t = 0;              // lokale tijd (s sinds 1970) van de laatste reset, van de browser; 0 = onbekend
volatile long kwh_reset_req = -1;     // gevraagd door /kwh_reset (waarde = tijd van de browser)
unsigned long kwh_last_ms = 0, kwh_save_ms = 0;
#define KWH_SAVE_MS (15UL * 60000UL)
// v3.26: slimme stopcontacten. plugs[] wordt gelezen en geschreven onder plug_mux; plug_gen telt elke herlading.
#define MAX_PLUGS        12
#define MAX_PLUGS_PER_PX 3
#define PLUG_CFG_LEN     110
#define EDIMAX_USER "admin"      // fabriekslogin (enkel lokaal netwerk)
#define EDIMAX_PASS "1234"
Plug     plugs[MAX_PLUGS];
int      plugs_n = 0;
uint32_t plug_gen = 0;
SemaphoreHandle_t plug_mux = NULL;
TaskHandle_t      plug_task = NULL;


uint8_t currR[30], currG[30], currB[30];
uint8_t targetR[30], targetG[30], targetB[30];
uint8_t startR[30], startG[30], startB[30];
float fade_progress[30] = {0.0};


// PIR op 3.3V: beweging = LOW
unsigned long mov1_off_time = 0;
unsigned long mov2_off_time = 0;
// v2.16: licht-aan tijd instelbaar (0-30 min + 5s overtime). Default 0 = 5s.
int light_on_min = 0;
inline unsigned long lightOnDuration() {
  return (unsigned long)light_on_min * 60000UL + 5000UL;
}
int LDR_DARK_THRESHOLD = 40;  // Wordt overschreven door NVS waarde
unsigned long MOV_WINDOW_MS = 60000;  // Wordt overschreven door NVS (in ms)


#define MOV_BUF_SIZE 20  // v2.10: 50→20 — 20 triggers/min is ruim voldoende, spaart 240 bytes BSS
unsigned long mov1Times[MOV_BUF_SIZE] = {0};
unsigned long mov2Times[MOV_BUF_SIZE] = {0};


// Pixel Fade engine
unsigned long lastFadeStep = 0;
unsigned long fade_interval_ms = 15;        // Dynamische interval, initieel 15 ms (wordt herberekend)
int fade_duration = 2;                      // Dimsnelheid in seconden (1-10, default 2)
const int FADE_NUM_STEPS = 20;              // 20 stappen = heel smooth, maar nog snel genoeg


void initFadeEngine() {
  for (int i = 0; i < pixels_num; i++) {
    uint32_t c = pixels.getPixelColor(i);
    currR[i] = (c >> 16) & 0xFF;
    currG[i] = (c >> 8)  & 0xFF;
    currB[i] = c & 0xFF;
    targetR[i] = currR[i]; targetG[i] = currG[i]; targetB[i] = currB[i];
    startR[i] = currR[i]; startG[i] = currG[i]; startB[i] = currB[i];  // Toegevoegd
  }
}


void setTargetColor(int idx, uint8_t r, uint8_t g, uint8_t b) {
  if (idx < 0 || idx >= pixels_num) return;
  if (targetR[idx] != r || targetG[idx] != g || targetB[idx] != b) {
    targetR[idx] = r;
    targetG[idx] = g;
    targetB[idx] = b;
    startR[idx] = currR[idx];
    startG[idx] = currG[idx];
    startB[idx] = currB[idx];
    fade_progress[idx] = 0.0;  // Altijd resetten bij verandering
  }
}


void updateFades() {
  unsigned long now = millis();
  if (now - lastFadeStep < fade_interval_ms) return;
  lastFadeStep = now;
  bool changed = false;

  for (int i = 0; i < pixels_num; i++) {
    if (inFx(i)) continue;   // v3.8b: strookpixels via updateEffect()
    // Skip als fade al klaar is
    if (fade_progress[i] >= 1.0f && 
        currR[i] == targetR[i] && 
        currG[i] == targetG[i] && 
        currB[i] == targetB[i]) {
      continue;
    }

    // Verhoog progress
    fade_progress[i] += 1.0f / FADE_NUM_STEPS;
    if (fade_progress[i] > 1.0f) fade_progress[i] = 1.0f;

    float ease = sin(fade_progress[i] * PI / 2.0f);  // 0.0 → 1.0 smooth accel

    int newR = startR[i] + (int)round((targetR[i] - startR[i]) * ease);
    int newG = startG[i] + (int)round((targetG[i] - startG[i]) * ease);
    int newB = startB[i] + (int)round((targetB[i] - startB[i]) * ease);

    currR[i] = constrain(newR, 0, 255);
    currG[i] = constrain(newG, 0, 255);
    currB[i] = constrain(newB, 0, 255);

    // Belangrijk: forceer exacte target bij einde (wegens mogelijke afrondingsfout)
    if (fade_progress[i] >= 1.0f) {
      currR[i] = targetR[i];
      currG[i] = targetG[i];
      currB[i] = targetB[i];
    }

    pixels.setPixelColor(i, currR[i], currG[i], currB[i]);
    changed = true;
  }

  if (changed) pixels.show();
}



// Dynamische aanpassing van updateinterval (sneller dimmen)
void updateFadeInterval() {
  fade_duration = constrain(fade_duration, 1, 10);              // Clamp 1-10 s
  fade_interval_ms = (fade_duration * 1000UL) / FADE_NUM_STEPS; // ms per stap, voor fixed aantal
  if (fade_interval_ms < 10) fade_interval_ms = 10;             // Veilig minimum, voorkomt CPU-overload
}

// Helpers (identiek, untouched)
void pushEvent(unsigned long *buf, int size) {
  unsigned long now = millis();
  for (int i = 0; i < size; i++) {
    if (buf[i] == 0 || (now - buf[i] > MOV_WINDOW_MS)) { buf[i] = now; return; }
  }
  int oldest = 0; unsigned long old = buf[0];
  for (int i = 1; i < size; i++) if (buf[i] < old) { old = buf[i]; oldest = i; }
  buf[oldest] = now;
}

int countRecent(unsigned long *buf, int size) {
  unsigned long now = millis(); int c = 0;
  for (int i = 0; i < size; i++) if (buf[i] && (now - buf[i] <= MOV_WINDOW_MS)) c++;
  return c;
}

// v3.5: geldige temperatuur = geen NaN en binnen SENSOR_TEMP_MIN…MAX
bool tempValid(float t) { return !isnan(t) && t >= SENSOR_TEMP_MIN && t <= SENSOR_TEMP_MAX; }

// v3.5: temperatuur als JSON-waarde: "21.3", of "null" als ongeldig
const char* jsonTemp(float t, char* buf) {
  if (tempValid(t)) snprintf(buf, 12, "%.1f", t); else strcpy(buf, "null");
  return buf;
}

float calculateDewPoint(float t, float h) { return isnan(t) || isnan(h) ? 0 : t - ((100 - h) / 5.0); } // Berekening dauwpunt met DHT22 data

// v3.8a: effectieve modus (MOV2-pixel zonder MOV2 = manueel) en kleur per pixel
uint8_t pxEff(int i) {
  uint8_t m = px_mode[i];
  if (m == PXM_MOV2 && !mov2_enabled) return PXM_MAN;
  return m;
}
void pxRGB(int i, uint8_t &r, uint8_t &g, uint8_t &b) {
  if (px_col_en[i]) { r = px_col[i][0]; g = px_col[i][1]; b = px_col[i][2]; }
  else { r = neo_r; g = neo_g; b = neo_b; }
}
void savePxOvr() {   // enkel de "altijd aan" van bewegingspixels is persistent
  char o[31];
  for (int i = 0; i < 30; i++) {
    uint8_t m = inFx(i) ? fx.mode : px_mode[i];   // v3.8b/v3.10: strook bewaart in index FXI
    o[i] = ((m == PXM_MOV1 || m == PXM_MOV2) && px_ovr[i]) ? '1' : '0';
  }
  o[30] = 0;
  preferences.putString("px_ovr", o);
}
// ── v3.24: KLOK, ZON EN DAG/NACHT VAN EEN ACCESS (overgenomen uit ACCESS v0.3.11) ──
uint32_t parseHttpDate(const char* d) {   // "Sun, 06 Dec 2026 19:15:00 GMT" → UTC-epoch (0 = fout)
  static const char* M = "JanFebMarAprMayJunJulAugSepOctNovDec";
  int dd, yy, hh, mi, ss; char mon[4];
  if (sscanf(d, "%*3s, %d %3s %d %d:%d:%d", &dd, mon, &yy, &hh, &mi, &ss) != 6) return 0;
  const char* f = strstr(M, mon); if (!f || yy < 2024) return 0;
  int mo = (f - M) / 3 + 1;
  int y = yy - (mo <= 2), era = y / 400, yoe = y - era * 400;
  int doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + dd - 1;
  int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  long days = (long)era * 146097 + doe - 719468;
  return (uint32_t)(days * 86400L + hh * 3600L + mi * 60L + ss);
}
bool clockOk() { return clk_epoch && millis() - clk_ms < 48UL * 3600000UL; }
uint32_t nowUtc() { return clk_epoch + (millis() - clk_ms) / 1000; }
void syncClock() {
  clk_try = millis(); clk_tried = true;
  if (ap_mode_active || WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  const char* keys[] = { "Date" };
  http.setConnectTimeout(3000); http.setTimeout(3000);
  if (!http.begin("http://www.google.com/generate_204")) return;
  http.collectHeaders(keys, 1);
  int c = http.GET();
  uint32_t e = c > 0 ? parseHttpDate(http.header("Date").c_str()) : 0;
  http.end();
  if (e) { clk_epoch = e; clk_ms = millis(); Serial.printf("[Klok] %lu (UTC)\n", (unsigned long)e); }
  else Serial.printf("[Klok] mislukt (HTTP %d)\n", c);
}
// Zonsopgang/-ondergang (NOAA, zenit 90,833°) in minuten na middernacht UTC; false = geen
bool sunTimes(uint32_t epoch, int& rise, int& set) {
  const float LAT = 50.78f, LON = 3.84f, R = 0.0174533f;
  long d1970 = epoch / 86400UL;
  long z = d1970 + 719468, era = z / 146097, doe = z - era * 146097;
  long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  long doy0 = doe - (365 * yoe + yoe / 4 - yoe / 100);
  long mp = (5 * doy0 + 2) / 153, mo = mp < 10 ? mp + 3 : mp - 9;
  long y = yoe + era * 400 + (mo <= 2);
  bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
  long doy = mo >= 3 ? doy0 + 60 + (leap ? 1 : 0) : doy0 - 305;
  float g = 2.0f * PI / (leap ? 366 : 365) * (doy - 1);
  float eqt = 229.18f * (0.000075f + 0.001868f * cosf(g) - 0.032077f * sinf(g) - 0.014615f * cosf(2 * g) - 0.040849f * sinf(2 * g));
  float decl = 0.006918f - 0.399912f * cosf(g) + 0.070257f * sinf(g) - 0.006758f * cosf(2 * g) + 0.000907f * sinf(2 * g)
             - 0.002697f * cosf(3 * g) + 0.00148f * sinf(3 * g);
  float c = cosf(90.833f * R) / (cosf(LAT * R) * cosf(decl)) - tanf(LAT * R) * tanf(decl);
  if (c < -1 || c > 1) return false;
  float ha = acosf(c) / R;
  rise = (int)lroundf(720 - 4 * (LON + ha) - eqt);
  set  = (int)lroundf(720 - 4 * (LON - ha) - eqt);
  return true;
}
bool sunNight() {
  int r, st; uint32_t e = nowUtc();
  if (!sunTimes(e, r, st)) return true;
  int m = (e % 86400UL) / 60;
  return m >= st + sun_marge || m < r - sun_marge;
}
int beOffsetMin(uint32_t e) {   // Belgische tijd (CET/CEST: laatste zondag maart/oktober 01:00 UTC)
  long d = e / 86400L, z = d + 719468, era = z / 146097, doe = z - era * 146097;
  long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, y = yoe + era * 400;
  long doy0 = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy0 + 2) / 153, mo = mp < 10 ? mp + 3 : mp - 9;
  if (mo <= 2) y++;
  auto lastSun = [](long yr, int m) -> uint32_t {
    long yy = yr - (m <= 2), er = yy / 400, ye = yy - er * 400;
    int dom = (m == 3 || m == 10) ? 31 : 30;
    long dy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dom - 1;
    long de = ye * 365 + ye / 4 - ye / 100 + dy, days = er * 146097 + de - 719468;
    long wd = (days + 4) % 7;
    return (uint32_t)((days - wd) * 86400L + 3600L);
  };
  return (e >= lastSun(y, 3) && e < lastSun(y, 10)) ? 120 : 60;
}
void pollPeer() {
  if (!dn_peer[0] || !strcmp(dn_peer, static_ip_str) || ap_mode_active || WiFi.status() != WL_CONNECTED) return;
  if (peer_try && millis() - peer_try < 60000UL) return;
  peer_try = millis();
  HTTPClient http;
  char url[40]; snprintf(url, sizeof(url), "http://%s/json", dn_peer);
  http.setConnectTimeout(1500); http.setTimeout(1500);
  if (!http.begin(url)) return;
  if (http.GET() == 200) {
    String b = http.getString();
    const char* lb = strstr(b.c_str(), "\"lb\":");
    const char* nt = strstr(b.c_str(), "\"nt\":");
    if (lb && nt && atoi(lb + 5) == 0) { peer_nt = atoi(nt + 5) != 0; peer_ok_ms = millis(); }
  }
  http.end();
}
bool peerOk() { return peer_ok_ms && millis() - peer_ok_ms < 180000UL; }
void handleDayNightSources() {   // vanuit loop(); niets bij bron LDR
  if (dn_src == 0 || ap_mode_active) return;
  if (dn_src == 2) pollPeer();
  uint32_t wait = clockOk() ? 6UL * 3600000UL : 300000UL;
  if (!clk_tried || millis() - clk_try >= wait) syncClock();
}
// nacht voor het nachtlampje
bool lampNight() {
  if (dn_src == 0) return is_dark;
  if (dn_src == 2 && peerOk()) return peer_nt;
  if (clockOk()) return sunNight();
  return true;
}
// actieve bron in woorden (UTF-8, zonder HTML-entiteiten: ook voor de landingspagina)
void dnBronText(char* b, size_t n) {
  if (dn_src == 0) { snprintf(b, n, "LDR (kamer)"); return; }
  if (dn_src == 2 && peerOk()) { snprintf(b, n, "ACCESS %s", dn_peer); return; }
  if (clockOk()) {
    uint32_t e = nowUtc(); int off = beOffsetMin(e), r, st;
    const char* via = (dn_src == 2) ? " – ACCESS niet bereikbaar" : "";
    if (sunTimes(e, r, st)) snprintf(b, n, "zonklok (op %02d:%02d · onder %02d:%02d)%s",
                                     ((r + off) / 60) % 24, (r + off) % 60, ((st + off) / 60) % 24, (st + off) % 60, via);
    else snprintf(b, n, "zonklok%s", via);
    return;
  }
  snprintf(b, n, "vast: nacht (nog geen klok)");
}

// v3.24: bron dag/nacht uit NVS; een ander IP begint opnieuw te vragen
void loadDayNight() {
  dn_src    = constrain((int)preferences.getUChar("dn_src", 0), 0, 2);
  sun_marge = constrain(preferences.getInt("sun_marge", 0), -120, 120);
  String ip = preferences.getString("dn_peer", "");
  if (strcmp(ip.c_str(), dn_peer)) { strlcpy(dn_peer, ip.c_str(), sizeof(dn_peer)); peer_ok_ms = 0; peer_try = 0; }
}

// v3.23: instellingen die geen herstart vragen opnieuw uit NVS lezen en meteen toepassen (enkel vanuit loop())
// ============== v3.26: SLIMME STOPCONTACTEN ==============
// "ip:naam,ip:naam" van pixel px toevoegen aan t[]; ongeldige stukken overslaan. Geeft het nieuwe aantal.
int plugParse(const char* cfg, int px, Plug* t, int n) {
  char buf[PLUG_CFG_LEN]; strlcpy(buf, cfg, sizeof(buf));
  int here = 0; char* sp = nullptr;
  for (char* e = strtok_r(buf, ",", &sp); e && n < MAX_PLUGS && here < MAX_PLUGS_PER_PX; e = strtok_r(nullptr, ",", &sp)) {
    while (*e == ' ') e++;
    bool edi = (*e == 'E' || *e == 'e');
    if (edi) e++;
    char* c = strchr(e, ':');
    if (c) *c = 0;
    for (int k = strlen(e); k > 0 && e[k - 1] == ' '; k--) e[k - 1] = 0;
    IPAddress a;
    if (strlen(e) > 15 || !a.fromString(e)) continue;
    Plug& q = t[n];
    memset(&q, 0, sizeof(q));
    q.px = px; q.edi = edi; q.sent = -1;
    strlcpy(q.ip, e, sizeof(q.ip));
    strlcpy(q.name, (c && c[1]) ? c + 1 : e, sizeof(q.name));
    n++; here++;
  }
  return n;
}
// Uit NVS laden (setup en na Opslaan). Een ongewijzigd stopcontact houdt zijn bevestigde stand.
void loadPlugs() {
  static Plug t[MAX_PLUGS];   // enkel vanuit setup/loop
  int n = 0;
  for (int i = 0; i < pixels_num; i++) {
    char k[12]; snprintf(k, sizeof(k), "plug_%d", i);
    if (!preferences.isKey(k)) continue;
    n = plugParse(preferences.getString(k, "").c_str(), i, t, n);
  }
  if (!plug_mux) plug_mux = xSemaphoreCreateMutex();
  if (!plug_mux) return;
  xSemaphoreTake(plug_mux, portMAX_DELAY);
  for (int i = 0; i < n; i++) t[i].want = pixel_on[t[i].px];
  for (int i = 0; i < n; i++)
    for (int j = 0; j < plugs_n; j++)
      if (t[i].px == plugs[j].px && t[i].edi == plugs[j].edi && !strcmp(t[i].ip, plugs[j].ip)) {
        t[i].want = plugs[j].want; t[i].sent = plugs[j].sent;
      }
  memcpy(plugs, t, sizeof(plugs));
  plugs_n = n; plug_gen++;
  xSemaphoreGive(plug_mux);
  Serial.printf("[STOPCONTACT] %d ingesteld\n", n);
}
bool plugHttp(Plug& q, bool on) {   // in plugTask
  WiFiClient client; HTTPClient http;
  char url[64];
  http.setConnectTimeout(1500); http.setTimeout(3000);
  if (q.edi) {   // XML via POST, getest op firmware 1.03
    snprintf(url, sizeof(url), "http://%s:10000/smartplug.cgi", q.ip);
    if (!http.begin(client, url)) return false;
    http.setAuthorization(EDIMAX_USER, EDIMAX_PASS);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    int c = http.POST(on
      ? "<?xml version=\"1.0\" encoding=\"UTF8\"?><SMARTPLUG id=\"edimax\"><CMD id=\"setup\"><Device.System.Power.State>ON</Device.System.Power.State></CMD></SMARTPLUG>"
      : "<?xml version=\"1.0\" encoding=\"UTF8\"?><SMARTPLUG id=\"edimax\"><CMD id=\"setup\"><Device.System.Power.State>OFF</Device.System.Power.State></CMD></SMARTPLUG>");
    bool ok = (c == 200) && http.getString().indexOf(">OK<") >= 0;
    http.end();
    return ok;
  }
  snprintf(url, sizeof(url), "http://%s/relay/0?turn=%s", q.ip, on ? "on" : "off");   // Shelly, alle generaties
  if (!http.begin(client, url)) return false;
  int c = http.GET(); http.end();
  if (c == 404) {   // geen /relay: de RPC-weg van Gen2 en nieuwer
    snprintf(url, sizeof(url), "http://%s/rpc/Switch.Set?id=0&on=%s", q.ip, on ? "true" : "false");
    if (!http.begin(client, url)) return false;
    c = http.GET(); http.end();
  }
  return c == 200;
}
// Eén ronde: elk stopcontact waarvan de stand niet klopt één keer proberen.
void plugRound() {
  for (int i = 0; i < MAX_PLUGS; i++) {
    Plug q; uint32_t gen; bool doit = false;
    xSemaphoreTake(plug_mux, portMAX_DELAY);
    gen = plug_gen;
    if (i < plugs_n) { q = plugs[i]; doit = (q.sent != (int8_t)q.want) && (q.fails == 0 || (int32_t)(millis() - q.next_ms) >= 0); }
    xSemaphoreGive(plug_mux);
    if (!doit) continue;
    bool ok = plugHttp(q, q.want);
    Serial.printf("[STOPCONTACT] %s (%s) %s -> %s\n", q.name, q.ip, q.want ? "aan" : "uit", ok ? "OK" : "mislukt");
    xSemaphoreTake(plug_mux, portMAX_DELAY);
    if (gen == plug_gen) {   // intussen niet herladen
      if (ok) { plugs[i].sent = q.want; plugs[i].fails = 0; }
      else { plugs[i].sent = -1; plugs[i].next_ms = millis() + (q.fails == 0 ? 5000UL : 30000UL);
             if (plugs[i].fails < 255) plugs[i].fails++; }
    }
    xSemaphoreGive(plug_mux);
  }
}
void plugTaskFn(void*) {
  for (;;) {
    if (WiFi.status() == WL_CONNECTED && !ap_mode_active) plugRound();
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}
// In loop(), na de pixellogica: gewenste stand doorgeven; de taak start pas als er een stopcontact is.
void plugFollow() {
  if (plugs_n == 0 || !plug_mux) return;
  xSemaphoreTake(plug_mux, portMAX_DELAY);
  for (int i = 0; i < plugs_n; i++) {
    bool w = pixel_on[plugs[i].px];
    if (w != plugs[i].want) { plugs[i].want = w; plugs[i].fails = 0; }   // nieuwe opdracht: meteen proberen
  }
  xSemaphoreGive(plug_mux);
  if (!plug_task && xTaskCreate(plugTaskFn, "plugs", 6144, NULL, 1, &plug_task) != pdPASS) plug_task = NULL;
}
int plugCount(int px) { int c = 0; for (int i = 0; i < plugs_n; i++) if (plugs[i].px == px) c++; return c; }
// Regel per stopcontact onder de lamp op /advanced
void plugStatusHtml(Print* p, int px) {
  if (!plug_mux) return;
  for (int i = 0; i < MAX_PLUGS; i++) {
    Plug q; bool have = false;
    xSemaphoreTake(plug_mux, portMAX_DELAY);
    if (i < plugs_n && plugs[i].px == px) { q = plugs[i]; have = true; }
    xSemaphoreGive(plug_mux);
    if (!have) continue;
    p->print(F("<br><small style=\"font-weight:normal;color:"));
    p->print(q.fails ? F("#c00") : F("#888"));
    p->print(F("\">&rarr; "));
    printEsc(p, q.name);
    p->print(q.fails ? F(": geen antwoord") : q.sent < 0 ? F(": &hellip;") : q.sent ? F(": aan") : F(": uit"));
    p->print(F("</small>"));
  }
}

void applyLiveSettings() {
  heating_setpoint_default = preferences.getInt(NVS_HEATING_SETPOINT, 20);
  vent_request_default     = preferences.getInt(NVS_VENT_REQUEST, 25);
  co2_vent_lo              = constrain(preferences.getInt(NVS_CO2_LO, 600), 400, 2000);
  co2_vent_hi              = constrain(preferences.getInt(NVS_CO2_HI, 1200), 500, 5000);
  if (co2_vent_hi < co2_vent_lo + 100) co2_vent_hi = co2_vent_lo + 100;
  dew_safety_margin        = constrain(preferences.getFloat(NVS_DEW_MARGIN, 2.0), -10.0f, 10.0f);
  dew_prot_en              = preferences.getBool(NVS_DEW_EN, true);
  heat_hyst                = constrain(preferences.getFloat(NVS_HYST, 1.0f), 0.2f, 5.0f);
  sp_min                   = constrain(preferences.getInt(NVS_SP_MIN, 10), 2, 25);
  home_mode_default        = preferences.getInt(NVS_HOME_MODE, 0);
  ldr_dark_threshold       = preferences.getInt(NVS_LDR_DARK, 50);
  LDR_DARK_THRESHOLD       = ldr_dark_threshold;
  loadDayNight();   // v3.24
  { String tmp = preferences.getString(NVS_ADC_NAME, ""); strlcpy(adc_name, tmp.c_str(), sizeof(adc_name)); }
  adc_factor               = constrain(preferences.getFloat(NVS_ADC_FACTOR, 1.0f), 0.01f, 100.0f);
  serial_verbose           = preferences.getBool(NVS_SERIAL_VERBOSE, true);
  serial_interval          = constrain(preferences.getInt(NVS_SERIAL_INTERVAL, 15), 5, 30);
  neo_r = preferences.getUChar(NVS_NEO_R, 255);
  neo_g = preferences.getUChar(NVS_NEO_G, 255);
  neo_b = preferences.getUChar(NVS_NEO_B, 255);
  loadPixelModes();   // modi, "altijd aan", eigen kleuren, W (niet de kWh-teller); loop() zet de pixels zacht om
  loadPlugs();        // v3.26
  if (ds_count > 0) {
    ds_primary = constrain(preferences.getInt(NVS_DS_PRIMARY, 0), 0, ds_count - 1);
    temp_ds = temp_ds_arr[ds_primary];
  }
  Serial.println("[SETTINGS] toegepast zonder herstart");
}

void loadPixelModes() {
  String m = preferences.getString("px_modes", "");
  String o = preferences.getString("px_ovr", "");
  for (int i = 0; i < 30; i++) {
    if (i < (int)m.length()) px_mode[i] = constrain(m[i] - '0', 0, 3);
    else px_mode[i] = (i == 0) ? PXM_MOV1 : (i == 1 && mov2_enabled) ? PXM_MOV2 : PXM_MAN;
    px_ovr[i] = (i < (int)o.length() && o[i] == '1') ? 1 : 0;
    if (px_mode[i] == PXM_NIGHT) px_ovr[i] = 0;
    px_ovr_on[i] = false;
    px_col_en[i] = false; px_col[i][0] = px_col[i][1] = px_col[i][2] = 255;
  }
  if (m.length() == 0) {   // migratie van v3.8 en ouder: pixel_mode_0/1 = "altijd aan"
    px_ovr[0] = preferences.getInt(NVS_PIXEL_MODE_0, 0) == 1 ? 1 : 0;
    px_ovr[1] = (mov2_enabled && preferences.getInt(NVS_PIXEL_MODE_1, 0) == 1) ? 1 : 0;
  }
  memset(px_watt, 0, sizeof(px_watt));   // v3.18
  if (preferences.getBytesLength("px_watt") == sizeof(px_watt)) preferences.getBytes("px_watt", px_watt, sizeof(px_watt));
  // v3.23: kwhLoad() niet meer hier (setup roept hem apart; live toepassen mag de teller niet terugzetten)
  uint8_t buf[120];
  if (preferences.getBytesLength("px_cols") == sizeof(buf) && preferences.getBytes("px_cols", buf, sizeof(buf)) == sizeof(buf)) {
    for (int i = 0; i < 30; i++) {
      px_col_en[i] = buf[i * 4] == 1;
      px_col[i][0] = buf[i * 4 + 1]; px_col[i][1] = buf[i * 4 + 2]; px_col[i][2] = buf[i * 4 + 3];
    }
  }
}
// tik op een pixel (landingspagina, /advanced, Portal): gedrag volgens de modus
void pxTap(int i) {
  if (inFx(i)) {   // v3.8b: tik op de strook
    uint8_t m = fxEff();
    if (m == PXM_MOV1 || m == PXM_MOV2) { px_ovr[FXI] = !px_ovr[FXI]; savePxOvr(); }
    else if (m == PXM_NIGHT) { if (fx_ovr) fx_ovr = 0; else { fx_ovr = 1; fx_ovr_on = !fx_on; } }
    else { pixel_on[FXI] = !pixel_on[FXI];
           char pokey[24]; snprintf(pokey, sizeof(pokey), "%s%d", NVS_PIXEL_ON_BASE, FXI);
           preferences.putBool(pokey, pixel_on[FXI]); }
    return;
  }
  uint8_t m = pxEff(i);
  if (m == PXM_MOV1 || m == PXM_MOV2) {
    px_ovr[i] = !px_ovr[i];
    savePxOvr();
  } else if (m == PXM_NIGHT) {
    if (px_ovr[i]) px_ovr[i] = 0;
    else { px_ovr[i] = 1; px_ovr_on[i] = !pixel_on[i]; }
  } else {
    pixel_on[i] = !pixel_on[i];
    char pokey[24]; snprintf(pokey, sizeof(pokey), "%s%d", NVS_PIXEL_ON_BASE, i);
    preferences.putBool(pokey, pixel_on[i]);
  }
}
// v3.18: vermogen nu (W) van lamp i = vermogen bij vol aan × hoogste kanaal / 255; strook: gemiddelde over het beeld
float pxWattNow(int i) {
  if (inFx(i)) {
    if (px_watt[30] == 0 || fx.len == 0) return 0;
    uint32_t som = 0;
    for (int k = 0; k < fx.len; k++) {
      uint32_t c = pixels.getPixelColor(pixels_num + k);
      som += max(max((c >> 16) & 0xFF, (c >> 8) & 0xFF), c & 0xFF);
    }
    return px_watt[30] / 10.0f * som / (255.0f * fx.len);
  }
  if (i < 0 || i >= 30 || px_watt[i] == 0) return 0;
  return px_watt[i] / 10.0f * max(max(currR[i], currG[i]), currB[i]) / 255.0f;
}
float pxWattMax(int i) { return (inFx(i) ? px_watt[30] : (i >= 0 && i < 30 ? px_watt[i] : 0)) / 10.0f; }
// v3.20: kWh-teller
int  kwhSlot(int i) { return inFx(i) ? 30 : i; }   // strook altijd in vak 30
float kwhTotal() { double t = 0; for (int i = 0; i < 31; i++) t += kwh_wh[i]; return (float)(t / 1000.0); }
float pwTotal() { float t = 0; for (int i = 0; i < pixels_num + (hasFx() ? 1 : 0); i++) if (pxWattMax(i) > 0) t += pxWattNow(i); return t; }
void kwhSave() {
  preferences.putBytes("kwh_px", kwh_wh, sizeof(kwh_wh));
  Serial.printf("[KWH] bewaard: %.3f kWh\n", kwhTotal());
}
void kwhLoad() {
  memset(kwh_wh, 0, sizeof(kwh_wh));
  if (preferences.getBytesLength("kwh_px") == sizeof(kwh_wh)) preferences.getBytes("kwh_px", kwh_wh, sizeof(kwh_wh));
  for (int i = 0; i < 31; i++) if (isnan(kwh_wh[i]) || kwh_wh[i] < 0) kwh_wh[i] = 0;
  kwh_reset_t = preferences.getLong("kwh_rst", 0);
}
void kwhTick() {
  unsigned long now = millis();
  if (kwh_last_ms == 0) { kwh_last_ms = now; kwh_save_ms = now; }
  if (kwh_reset_req >= 0) {
    kwh_reset_t = kwh_reset_req; kwh_reset_req = -1;
    memset(kwh_wh, 0, sizeof(kwh_wh));
    preferences.putLong("kwh_rst", kwh_reset_t);
    kwhSave();
    Serial.println("[KWH] teller op 0");
  }
  unsigned long dt = now - kwh_last_ms;
  if (dt >= 1000UL) {
    float h = dt / 3600000.0f;
    for (int i = 0; i < pixels_num + (hasFx() ? 1 : 0); i++)
      if (pxWattMax(i) > 0) kwh_wh[kwhSlot(i)] += pxWattNow(i) * h;
    kwh_last_ms = now;
  }
  if (now - kwh_save_ms >= KWH_SAVE_MS) { kwh_save_ms = now; kwhSave(); }
}
// v3.8b: effectstrook
bool hasFx() { return fx.len > 0; }
bool inFx(int i) { return hasFx() && i == FXI; }   // index van de strook als lamp
uint8_t fxEff() { return (fx.mode == PXM_MOV2 && !mov2_enabled) ? PXM_MAN : fx.mode; }
const char* fxEffName(uint8_t e) {
  switch (e) { case 1: return "samen ademen"; case 2: return "één voor één ademen"; case 3: return "looplicht";
               case 4: return "regenboog"; case 5: return "kleurwissel"; default: return "vast"; }
}
void loadFx() {
  FxCfg t;
  size_t L = preferences.getBytesLength("fx");
  if (L == sizeof(t) && preferences.getBytes("fx", &t, sizeof(t)) == sizeof(t)) fx = t;
  else if (L == sizeof(FxCfgV38)) {   // migratie van v3.8b/v3.9
    FxCfgV38 o;
    preferences.getBytes("fx", &o, sizeof(o));
    fx.len = (o.from >= 0 && o.to >= o.from) ? (o.to - o.from + 1) : 0;
    fx.mode = o.mode; fx.eff = o.eff; fx.col_en = o.col_en; fx.r = o.r; fx.g = o.g; fx.b = o.b;
    fx.speed = o.speed; fx.bri = o.bri; fx.maxA = 4;
    memcpy(fx.name, o.name, sizeof(fx.name));
    if (fx.len > 0 && o.from < pixels_num) {   // strook stond achteraan de gewone pixels
      pixels_num = max(1, (int)o.from);
      preferences.putInt(NVS_PIXELS_NUM, pixels_num);
    }
    preferences.putBytes("fx", &fx, sizeof(fx));
    Serial.printf("[FX] omgezet: %d gewone pixels + strook van %u\n", pixels_num, fx.len);
  }
  fx.name[sizeof(fx.name) - 1] = 0;
  if (fx.len > FX_MAX_LEN) fx.len = FX_MAX_LEN;
  fx.mode = min<uint8_t>(fx.mode, 3); fx.eff = min<uint8_t>(fx.eff, 5);
  fx.maxA = constrain(fx.maxA, 1, 20);
  if (hasFx()) {   // v3.10: manuele stand van de strook (index FXI) herstellen
    char pokey[24]; snprintf(pokey, sizeof(pokey), "%s%d", NVS_PIXEL_ON_BASE, FXI);
    pixel_on[FXI] = preferences.getBool(pokey, false);
  }
  fx.speed = constrain(fx.speed, 2, 60); fx.bri = constrain(fx.bri, 5, 100);
}
// ±40 beelden/s: enkel de strookpixels; aan/uit zacht met de dimtijd
void updateEffect() {
  static unsigned long last = 0;
  static bool dark_drawn = false;
  if (!hasFx()) return;
  unsigned long now = millis();
  if (now - last < (fx.len > 100 ? 40UL : 25UL)) return;   // v3.10: lange strook 25 beelden/s
  float dt = (now - last) / 1000.0f;
  last = now;
  float step = dt / (float)max(fade_duration, 1);
  if (fx_on) fx_level = min(1.0f, fx_level + step); else fx_level = max(0.0f, fx_level - step);
  int n = fx.len;
  int first = pixels_num;   // v3.10: strook begint na de gewone pixels
  if (fx_level <= 0.0f) {
    if (!dark_drawn) { for (int k = 0; k < n; k++) pixels.setPixelColor(first + k, 0); pixels.show(); dark_drawn = true; }
    return;
  }
  dark_drawn = false;
  uint8_t r = fx.col_en ? fx.r : neo_r, g = fx.col_en ? fx.g : neo_g, b = fx.col_en ? fx.b : neo_b;
  static float iscale = 1.0f;   // v3.10: stroomgrens (geschat op het vorige beeld)
  float base = fx_level * fx.bri / 100.0f * iscale;
  float sum_ma = 0.0f;
  float phase = (float)(now % (fx.speed * 1000UL)) / (fx.speed * 1000.0f);   // 0..1
  for (int k = 0; k < n; k++) {
    int i = first + k;
    float f = 1.0f;
    if (fx.eff == 4 || fx.eff == 5) {        // v3.10: regenboog (loopt over de strook) / kleurwissel (hele strook)
      float h = (fx.eff == 4) ? fmodf((float)k / n + phase, 1.0f) : phase;
      uint32_t c = pixels.gamma32(pixels.ColorHSV((uint16_t)(h * 65535.0f), 255, (uint8_t)(255.0f * base)));
      pixels.setPixelColor(i, c);
      sum_ma += (((c >> 16) & 0xFF) + ((c >> 8) & 0xFF) + (c & 0xFF)) * (20.0f / 255.0f);
      continue;
    }
    if (fx.eff == 1) {                       // samen ademen
      f = 0.05f + 0.95f * (0.5f - 0.5f * cosf(2.0f * PI * phase));
    } else if (fx.eff == 2 || fx.eff == 3) { // één voor één ademen (breed, overlappend) / looplicht (smal)
      float w = (fx.eff == 2) ? 2.0f / n : 1.0f / n;
      float c = (k + 0.5f) / n;
      float d = fabsf(phase - c); if (d > 0.5f) d = 1.0f - d;   // cirkelvormig: golf begint opnieuw
      f = (d < w) ? 0.5f + 0.5f * cosf(PI * d / w) : 0.0f;
    }
    f = f * f;                               // eenvoudige gammacorrectie: zachter ademen
    uint8_t cr = (uint8_t)(r * base * f), cg = (uint8_t)(g * base * f), cb = (uint8_t)(b * base * f);
    pixels.setPixelColor(i, cr, cg, cb);
    sum_ma += (cr + cg + cb) * (20.0f / 255.0f);   // ±20 mA per kanaal bij vol
  }
  pixels.show();
  // v3.10: stroomgrens — volgend beeld afzwakken als de geschatte stroom boven max. stroom ligt
  float unscaled = (iscale > 0.001f) ? sum_ma / iscale : sum_ma;
  float limit = fx.maxA * 1000.0f;
  iscale = (unscaled > limit) ? limit / unscaled : 1.0f;
}

const char* pxModeName(uint8_t m) {
  switch (m) { case PXM_MOV1: return "beweging MOV1"; case PXM_MOV2: return "beweging MOV2";
               case PXM_NIGHT: return "nachtlampje"; default: return "manueel"; }
}

// v3.9: LDR elke 2 s, uitgevlakt; donker met hysterese en 10 s stabiliteit
void updateLdr() {
  if (ldr_avg >= 0.0f && millis() - ldr_last_ms < 2000) return;
  ldr_last_ms = millis();
  int v = scaleLDR(analogRead(LDR_ANALOG));
  bool first = ldr_avg < 0.0f;
  ldr_avg = first ? v : ldr_avg * 0.6f + v * 0.4f;
  light_ldr = (int)(ldr_avg + 0.5f);
  bool want = is_dark ? (light_ldr < LDR_DARK_THRESHOLD + 5) : (light_ldr < LDR_DARK_THRESHOLD);
  if (first) { is_dark = want; dark_cand_since = 0; }
  else if (want != is_dark) {
    if (dark_cand_since == 0) dark_cand_since = millis();
    if (millis() - dark_cand_since >= 10000UL) { is_dark = want; dark_cand_since = 0; }
  } else dark_cand_since = 0;
  night = is_dark ? 1 : 0;
}

int scaleLDR(int r) { return map(constrain(r, 100, 3800), 100, 3800, 0, 100); }   // v3.5.3: 100 = licht, 0 = donker (was omgekeerd)

// v3.5.2: Generic ADC — gemiddelde van 8 metingen in mV (gekalibreerd), × factor → V
float readGenericAdc() {
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(GP3_ADC_PIN);
  return (mv / 8.0f) / 1000.0f * adc_factor;
}
// v3.5.2: tekst veilig in HTML (en tussen dubbele aanhalingstekens in JS) afdrukken
void printEsc(Print* p, const char* s) {
  for (; *s; s++) {
    if      (*s == '<')  p->print(F("&lt;"));
    else if (*s == '>')  p->print(F("&gt;"));
    else if (*s == '&')  p->print(F("&amp;"));
    else if (*s == '"')  p->print(F("&quot;"));
    else if (*s == '\\') p->print(F("&#92;"));
    else                 p->print(*s);
  }
}

// ============== DS18B20 MULTI-SENSOR (v1.3) ==============

// v3.22: bekende sensoren (adres in NVS) houden hun nummer, naam en rol; nieuwe komen achteraan; een ontbrekende
// blijft staan met status "geen antwoord" (knop "vergeten" in /settings). Vroeger: alles hernummerd in busvolgorde.
void scanDS18B20() {
  Serial.println("DS18B20: scanning 1-Wire bus...");
  OneWireNg::Id found[DS_MAX_SENSORS + 4];
  int nfound = 0;
  OneWireNg::Id id;
  ow.searchReset();
  while (nfound < DS_MAX_SENSORS + 4) {
    if (ow.search(id) != OneWireNg::EC_SUCCESS) break;
    if (id[0] != 0x28) continue;
    memcpy(found[nfound], id, 8);
    Serial.print("  Op de bus: ");
    for (int j = 0; j < 8; j++) Serial.printf("%02X ", id[j]);
    Serial.println();
    nfound++;
  }
  int old = constrain(preferences.getInt(NVS_DS_COUNT, 0), 0, DS_MAX_SENSORS);
  bool seen[DS_MAX_SENSORS + 4] = {false};
  ds_count = 0;
  for (int i = 0; i < old; i++) {   // 1. bekende sensoren op hun nummer
    char akey[16]; snprintf(akey, sizeof(akey), "ds_addr_%d", i);
    if (preferences.getBytes(akey, ds_addrs[i], 8) != 8) break;
    bool present = false;
    for (int f = 0; f < nfound; f++) if (!seen[f] && memcmp(found[f], ds_addrs[i], 8) == 0) { seen[f] = true; present = true; break; }
    char nkey[16]; snprintf(nkey, sizeof(nkey), "ds_nick_%d", i);
    char defnick[48]; snprintf(defnick, sizeof(defnick), "%s DS %d", room_id, i + 1);
    String nick = preferences.getString(nkey, defnick);
    strlcpy(ds_nicknames[i], nick.c_str(), sizeof(ds_nicknames[i]));
    temp_ds_arr[i] = NAN; ds_last_ok_ms[i] = 0; ds_err_total[i] = 0;
    ds_err_run[i] = present ? 0 : DS_ERR_MISSING;   // ontbreekt: meteen "geen antwoord"
    if (!present) Serial.printf("  Sensor %d (%s) niet gevonden: blijft staan\n", i + 1, ds_nicknames[i]);
    ds_count++;
  }
  for (int f = 0; f < nfound && ds_count < DS_MAX_SENSORS; f++) {   // 2. nieuwe sensoren achteraan
    if (seen[f]) continue;
    int i = ds_count;
    memcpy(ds_addrs[i], found[f], 8);
    char akey[16]; snprintf(akey, sizeof(akey), "ds_addr_%d", i);
    preferences.putBytes(akey, ds_addrs[i], 8);
    char nkey[16]; snprintf(nkey, sizeof(nkey), "ds_nick_%d", i);
    char defnick[48]; snprintf(defnick, sizeof(defnick), "%s DS %d", room_id, i + 1);
    preferences.putString(nkey, defnick);
    strlcpy(ds_nicknames[i], defnick, sizeof(ds_nicknames[i]));
    temp_ds_arr[i] = NAN; ds_last_ok_ms[i] = 0; ds_err_run[i] = 0; ds_err_total[i] = 0;
    Serial.printf("  Nieuwe sensor %d\n", i + 1);
    ds_count++;
  }
  Serial.printf("DS18B20: %d op de bus, %d geregistreerd\n", nfound, ds_count);
  preferences.putInt(NVS_DS_COUNT, ds_count);
  ds_primary = constrain(preferences.getInt(NVS_DS_PRIMARY, 0), 0, max(ds_count - 1, 0));
  preferences.putInt(NVS_DS_PRIMARY, ds_primary);
}

// v3.22: één sensor vergeten (enkel als hij niet antwoordt en niet de kamersensor is). De nummers erboven schuiven
// één op, met hun adres en naam; de kamersensor schuift mee. Enkel vanuit loop() (de loop leest deze tabellen).
bool dsForget(int n) {
  if (n < 0 || n >= ds_count || n == ds_primary || !isnan(temp_ds_arr[n])) return false;
  for (int i = n; i < ds_count - 1; i++) {
    memcpy(ds_addrs[i], ds_addrs[i + 1], 8);
    strlcpy(ds_nicknames[i], ds_nicknames[i + 1], sizeof(ds_nicknames[i]));
    temp_ds_arr[i] = temp_ds_arr[i + 1]; ds_last_ok_ms[i] = ds_last_ok_ms[i + 1];
    ds_err_run[i] = ds_err_run[i + 1]; ds_err_total[i] = ds_err_total[i + 1];
    char akey[16]; snprintf(akey, sizeof(akey), "ds_addr_%d", i);
    char nkey[16]; snprintf(nkey, sizeof(nkey), "ds_nick_%d", i);
    preferences.putBytes(akey, ds_addrs[i], 8);
    preferences.putString(nkey, ds_nicknames[i]);
  }
  ds_count--;
  char akey[16]; snprintf(akey, sizeof(akey), "ds_addr_%d", ds_count);
  char nkey[16]; snprintf(nkey, sizeof(nkey), "ds_nick_%d", ds_count);
  preferences.remove(akey); preferences.remove(nkey);
  if (ds_primary > n) ds_primary--;
  preferences.putInt(NVS_DS_COUNT, ds_count);
  preferences.putInt(NVS_DS_PRIMARY, ds_primary);
  temp_ds = ds_count ? temp_ds_arr[ds_primary] : NAN;
  Serial.printf("DS18B20: sensor %d vergeten, %d over\n", n + 1, ds_count);
  return true;
}

// v3.22: /json-sleutel per sensornummer: kamer = "f", meetpunten = ah..ao in vaste volgorde (nummer, kamer overgeslagen)
const char* dsJsonKey(int i) {
  if (i < 0 || i >= ds_count) return "";
  if (i == ds_primary) return "f";
  return DS_JSON_KEY[1 + (i < ds_primary ? i : i - 1)];
}

// v3.22: geldige meting? Kamer: −10…40 °C (verwarming). Meetpunt: elk sensorbereik (−55…125 °C, bv. kachelaanvoer).
bool dsValid(int i) {
  if (i < 0 || i >= ds_count) return false;
  return i == ds_primary ? tempValid(temp_ds_arr[i]) : !isnan(temp_ds_arr[i]);
}

void loadDS18B20fromNVS() {
  ds_count = preferences.getInt(NVS_DS_COUNT, 0);
  ds_primary = constrain(preferences.getInt(NVS_DS_PRIMARY, 0), 0, max(ds_count - 1, 0));
  for (int i = 0; i < ds_count; i++) {
    char akey[16]; snprintf(akey, sizeof(akey), "ds_addr_%d", i);
    preferences.getBytes(akey, ds_addrs[i], 8);
    char nkey[16]; snprintf(nkey, sizeof(nkey), "ds_nick_%d", i);
    char defnick[48]; snprintf(defnick, sizeof(defnick), "%s DS %d", room_id, i+1);
    String tmp = preferences.getString(nkey, defnick);
    strlcpy(ds_nicknames[i], tmp.c_str(), sizeof(ds_nicknames[i]));
    temp_ds_arr[i] = NAN;   // v3.5
    ds_last_ok_ms[i] = 0;
    ds_err_run[i] = 0; ds_err_total[i] = 0;   // v3.7
  }
}

// v3.8b: blokkerende versie enkel nog voor setup() en rescan; in de loop dsStartConversion() + dsReadResults()
void readDS18B20temps() {
  dsStartConversion();
  if (!ds_conv_pending) return;
  delay(750);
  dsReadResults();
}

void dsStartConversion() {
  if (ds_count == 0) { temp_ds = NAN; ds_conv_pending = false; return; }  // v3.5: geen sensor = geen geldige waarde
  // Start conversie voor ALLE sensoren tegelijk via SKIP ROM (broadcast)
  ow.reset();
  ow.writeByte(0xCC);  // SKIP ROM - alle sensoren tegelijk
  ow.writeByte(0x44);  // CONVERT T
  ds_conv_pending = true;
  ds_conv_ms = millis();
}

void dsReadResults() {
  ds_conv_pending = false;
  if (ds_count == 0) { temp_ds = NAN; return; }

  // Stap 2: Lees elke sensor individueel via MATCH ROM
  for (int i = 0; i < ds_count; i++) {
    ow.reset();
    ow.writeByte(0x55);  // MATCH ROM
    for (int j = 0; j < 8; j++) ow.writeByte(ds_addrs[i][j]);
    ow.writeByte(0xBE);  // READ SCRATCHPAD

    uint8_t data[9];
    for (int j = 0; j < 9; j++) data[j] = ow.touchByte(0xFF);

    // v2.4 FIX 6: CRC-validatie — byte 8 is CRC over bytes 0–7.
    // Zonder CRC levert een 1-Wire glitch temperaturen van -127°C of 850°C op
    // die downstream (verwarming, dauwpunt, fallback) fout aansturen.
    uint8_t crc = OneWireNg::crc8(data, 8);
    if (crc != data[8]) {
      Serial.printf("[DS18B20] CRC fout sensor %d — gemeten waarde genegeerd\n", i);
      if (ds_err_run[i] < 255) ds_err_run[i]++;   // v3.7
      ds_err_total[i]++;
      continue;  // Bewaar vorige waarde — beter dan fout getal gebruiken
    }

    int16_t raw = (int16_t)((data[1] << 8) | data[0]);
    if (raw == 0x0550) continue;   // v3.7: 85,0 °C = opstartwaarde na stroom → geen meting, geen fout
    float t = raw / 16.0f;
    if (t >= -55.0f && t <= 125.0f) { temp_ds_arr[i] = t; ds_last_ok_ms[i] = millis(); ds_err_run[i] = 0; }
    else { if (ds_err_run[i] < 255) ds_err_run[i]++; ds_err_total[i]++; }   // v3.7
  }
  // v3.5: sensor zonder geldige meting gedurende 3 min → ongeldig (losgetrokken sensor gaf CRC-fouten
  // en behield eeuwig zijn laatste waarde)
  for (int i = 0; i < ds_count && i < DS_MAX_SENSORS; i++) {
    if (ds_last_ok_ms[i] == 0 || millis() - ds_last_ok_ms[i] > DS_STALE_MS) temp_ds_arr[i] = NAN;
    if (ds_err_run[i] >= DS_ERR_MISSING) temp_ds_arr[i] = NAN;   // v3.7: 3 fouten op rij → ontbreekt
  }
  temp_ds = temp_ds_arr[ds_primary];
}

// ============== EINDE DS18B20 MULTI-SENSOR ==============

// ============== SCD41 (v3.4) ==============
// Alleen aangeroepen vanuit setup() en loop() — nooit vanuit de webtaak (I2C niet gedeeld tussen taken).

void scdClearValues() {
  co2 = 0; scd_temp = 0.0f; scd_humi = 0;
}

// Start of herstart de sensor: periodieke meting stoppen, ASC en offset (alleen RAM, geen EEPROM-slijtage),
// serienummer lezen, periodieke meting starten. Duurt ±0,6 s (stopPeriodicMeasurement wacht 500 ms).
// v3.4.1: I2C-scan (0x08–0x77) → tekst, bv. "0x62" of "geen enkel apparaat"
void i2cScan(char* out, size_t n) {
  out[0] = '\0';
  int found = 0;
  for (uint8_t a = 0x08; a <= 0x77; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      char t[8]; snprintf(t, sizeof(t), "%s0x%02X", found ? " " : "", a);
      strlcat(out, t, n);
      found++;
    }
  }
  if (!found) strlcpy(out, "geen enkel apparaat", n);
}

bool scdInit() {
  scd_last_try = millis();
  const char* step = "stop";
  scd.wakeUp();                      // geen fout als de sensor al wakker is
  int16_t err = scd.stopPeriodicMeasurement();     // nodig voor configuratie
  if (!err) { step = "reinit";       err = scd.reinit(); }
  if (!err) { step = "serienummer";  err = scd.getSerialNumber(scd_serial); }
  if (!err) { step = "ASC";          err = scd.setAutomaticSelfCalibrationEnabled(scd_asc ? 1 : 0); }
  if (!err) { step = "offset";       err = scd.setTemperatureOffset(scd_toff); }
  if (!err) { step = "ASC-doel";     err = scd.setAutomaticSelfCalibrationTarget((uint16_t)scd_ref); }   // v3.6.3
  if (!err) { step = "start meting"; err = scd.startPeriodicMeasurement(); }
  scd_ok = (err == 0);
  if (scd_ok) {
    scd_diag[0] = '\0';
  } else {                           // v3.4.1: waarom niet?
    char msg[64]; errorToString(err, msg, sizeof(msg));
    char scan[80]; i2cScan(scan, sizeof(scan));
    snprintf(scd_diag, sizeof(scd_diag), "stap \"%s\": %s · I2C-scan: %s", step, msg, scan);
  }
  scd_err_run = 0;
  if (scd_ok) {
    scd_started_ms = millis();
    scd_last_ok_ms = millis();       // geef de eerste meting 60 s de tijd
    Serial.printf("SCD41: gestart (serienr %llX, ASC %s, offset %.1f C, referentie %d ppm)\n",
                  (unsigned long long)scd_serial, scd_asc ? "aan" : "uit", scd_toff, scd_ref);
  } else {
    scdClearValues();
    Serial.printf("SCD41: geen antwoord op I2C (fout %d)\n", err);
  }
  return scd_ok;
}

// Om de 5 s: nieuwe meting klaar? Dan lezen (enkele ms). Fouten tellen; na 3 op rij of 60 s zonder
// geldige meting → "ontbreekt" (waarden 0) en elke 60 s opnieuw initialiseren.
void scdPoll() {
  if (!co2_enabled || ap_mode_active) return;
  if (!scd_ok) {
    if (millis() - scd_last_try >= 60000UL) scdInit();
    return;
  }
  if (millis() - scd_last_poll < 5000UL) return;
  scd_last_poll = millis();

  bool ready = false;
  int16_t err = scd.getDataReadyStatus(ready);
  if (!err && ready) {
    uint16_t c = 0; float t = 0.0f, h = 0.0f;
    err = scd.readMeasurement(c, t, h);
    if (!err && c > 0) {             // c = 0: ongeldige meting (kan na de start)
      co2 = c;
      scd_temp = t;
      scd_humi = (int)roundf(h);
      scd_last_ok_ms = millis();
      scd_err_run = 0;
    }
  }
  if (err) { scd_errors++; scd_err_run++; }
  if (scd_err_run >= 3 || millis() - scd_last_ok_ms > 60000UL) {
    scd_ok = false;
    scdClearValues();
    Serial.println("SCD41: ontbreekt (3 fouten op rij of 60 s zonder meting)");
  }
}

// Geforceerde kalibratie (FRC) op scd_ref ppm (v3.6.3; was 425), gevraagd via /scd_frc. Sensor moet ≥3 min in buitenlucht
// gemeten hebben (gecontroleerd in de webhandler). Duurt ±1 s; daarna periodieke meting opnieuw.
void scdForcedRecalibration() {
  uint16_t corr = 0xFFFF;
  scd.stopPeriodicMeasurement();
  int16_t err = scd.performForcedRecalibration((uint16_t)scd_ref, corr);   // v3.6.3: was vast 425
  if (!err && corr != 0xFFFF) {
    snprintf(scd_frc_result, sizeof(scd_frc_result), "OK, correctie %+d ppm (na %lu min uptime)",
             (int)corr - 0x8000, (unsigned long)(millis() / 60000UL));
  } else {
    snprintf(scd_frc_result, sizeof(scd_frc_result), "mislukt (fout %d)", err);
  }
  Serial.printf("SCD41 kalibratie: %s\n", scd_frc_result);
  scdInit();                         // periodieke meting opnieuw starten
}


void handleSerialCommands() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.equalsIgnoreCase("reset_nvs")) {
      Serial.println("\n=== FACTORY RESET NVS UITGEVOERD ===");
      preferences.clear();
      Serial.println("NVS gewist – reboot...");
      delay(500);
      ESP.restart();
    }
  }
}



// ============== SENSOR HEALTH INDICATOR (v2.8) ==============
// Returnt pointer naar string-literal in flash — nul heap, nul RAM
// fault=true + critical=true  → rood ⚠  (sensor defect)
// fault=true + critical=false → oranje ⚠ (verdachte waarde / functioneel alarm)
// Optionele sensors: enkel aanroepen binnen bestaande if(sensor_enabled) blokken

// ======================== HELPER: Shared CSS (v2.24) ========================
// Schrijft gedeelde CSS direct naar stream — vermijdt F() overhead
void writeSharedCSS(AsyncResponseStream *p) {
  p->print("body{font-family:Arial,sans-serif;background:#fff;margin:0;padding:0;}");
  p->print(".header{display:flex;background:#ffcc00;color:#000;padding:10px 15px;font-size:18px;font-weight:bold;align-items:center;}");
  p->print(".header-left{flex:1;}.header-right{flex:1;text-align:right;font-size:15px;}");
  p->print(".container{display:flex;min-height:calc(100vh - 60px);}");
  p->print(".sidebar{width:80px;padding:10px 5px;background:#fff;border-right:3px solid #c00;box-sizing:border-box;flex-shrink:0;}");
  p->print(".sidebar a{display:block;background:#369;color:#fff;padding:8px;margin:8px auto;text-decoration:none;font-weight:bold;font-size:12px;border-radius:6px;text-align:center;width:60px;}");
  p->print(".sidebar a:hover{background:#036;}.sidebar a.active{background:#c00;}");
  p->print("@media(max-width:600px){");
  p->print(".container{flex-direction:column;}");
  p->print(".sidebar{width:100%;border-right:none;border-bottom:3px solid #c00;display:flex;justify-content:center;}");
  p->print(".sidebar a{margin:0 3px;}}");
}

// ==============================================================================

const char* sensorWarn(bool fault, bool critical = true) {
  if (!fault) return "";
  return critical
    ? "<span style='color:#c00;font-size:13px;margin-left:4px' title='Abnormale waarde'>&#9888;</span>"
    : "<span style='color:#f80;font-size:13px;margin-left:4px' title='Verdachte waarde'>&#9888;</span>";
}

const char* getJSON() {
  // v2.7: return type const char* (static buf) — geen heap-alloc bij elke JSON-poll
  // v2.6: schema volledig conform overnamedocument §4.2 + definitieve tabel
  // f = kamersensor, ah..ao = meetpunten (v3.22), ag = aantal DS18B20

  char pixel_on_str[32] = {0};
  for (int i = 0; i < pixels_num + (hasFx() ? 1 : 0) && i < 30; i++) {   // v3.10: + strook
    pixel_on_str[i] = pixel_on[i] ? '1' : '0';
  }
  char pixel_mode_str[32] = {0};   // v3.8a: één teken per pixel (1 = altijd aan / handmatig)
  for (int i = 0; i < pixels_num + (hasFx() ? 1 : 0) && i < 30; i++) {   // v3.10: + strook
    bool o = inFx(i) ? (fxEff() == PXM_NIGHT ? fx_ovr : px_ovr[FXI]) : px_ovr[i];
    pixel_mode_str[i] = o ? '1' : '0';
  }
  if (pixels_num < 2) { pixel_mode_str[0] = pixel_mode_str[0] ? pixel_mode_str[0] : '0'; pixel_mode_str[1] = '0'; }

  static char json[840];   // v3.7: ruimte voor ah–ao; v3.8a: u tot 30 tekens
  // v3.17: sleutels in groepsvolgorde (zelfde sleutels en waarden als voorheen; Sheet-kolommen in dezelfde volgorde)
  char tb[6][12], e_buf[12], al_buf[12], ar_buf[16];
  // v3.22: f = kamersensor, ah..ao = meetpunten in vaste volgorde (nummer, kamer overgeslagen); meetpunt = volle bereik
  jsonTemp(temp_ds, tb[0]);
  for (int i = 1; i < DS_MAX_SENSORS; i++) strcpy(tb[i], "null");
  for (int i = 0, k = 1; i < ds_count && k < DS_MAX_SENSORS; i++) {
    if (i == ds_primary) continue;
    if (!isnan(temp_ds_arr[i])) snprintf(tb[k], 12, "%.1f", temp_ds_arr[i]);
    k++;
  }
  jsonTemp(temp_dht, e_buf);
  snprintf(al_buf, sizeof(al_buf), "%.1f", scd_temp);
  if (adc_enabled && !isnan(adc_volt)) snprintf(ar_buf, sizeof(ar_buf), "%.2f", adc_volt); else strcpy(ar_buf, "null");
  snprintf(json, sizeof(json),
    "{"
    // identiteit
    "\"a\":%lu,"                                    // uptime (s)
    // temperaturen
    "\"f\":%s,\"ah\":%s,\"ai\":%s,\"aj\":%s,\"an\":%s,\"ao\":%s,"   // DS18B20 kamer + meetpunten 1..5 (°C of null)
    "\"ag\":%d,"                                    // aantal DS18B20
    "\"e\":%s,"                                     // DHT22 (°C of null)
    "\"al\":%s,"                                    // SCD41 temperatuur (°C, 0 = geen meting)
    // vocht en lucht
    "\"h\":%d,"                                     // vocht (%) — DHT22, anders SCD41; NaN-guard
    "\"am\":%d,"                                    // SCD41 vocht (%)
    "\"i\":%.1f,"                                   // dauwpunt (°C)
    "\"j\":%d,"                                     // dauwpuntalarm (0/1)
    "\"k\":%d,"                                     // CO2 (ppm)
    "\"g\":%d,"                                     // ventilatie (%)
    // verwarming
    "\"c\":%d,"                                     // ingesteld setpoint (°C)
    "\"ak\":%.1f,"                                  // effectief setpoint (°C)
    "\"b\":%d,"                                     // verwarming vraagt (0/1)
    "\"d\":%d,"                                     // thermostaatcontact (0/1)
    "\"v\":%d,"                                     // thuis (0/1)
    // licht en beweging
    "\"m\":%d,"                                     // LDR (100 = licht)
    "\"o\":%d,"                                     // nacht (0/1)
    "\"w\":%d,\"x\":%d,"                            // MOV1/MOV2 triggers (/min)
    "\"y\":%d,\"z\":%d,"                            // MOV1/MOV2-lamp brandt (0/1)
    // verlichting
    "\"t\":\"P=%s\","                               // stand per lamp — P= voorkomt getal-conversie in Sheets
    "\"u\":\"%s\","                                 // per lamp: 1 = altijd aan / handmatig
    "\"q\":%d,\"r\":%d,\"s\":%d,"                   // kamerkleur RGB
    "\"p\":%d,"                                     // bed (0/1)
    "\"pw\":%.1f,"                                  // v3.20: vermogen nu (W, alle lampen met W)
    "\"kwh\":%.3f,"                                 // v3.20: verbruik sinds de laatste reset (kWh)
    // algemene in- en uitgangen
    "\"ar\":%s,"                                    // Generic ADC GP3 (V of null)
    // diagnose
    "\"ac\":%d,"                                    // WiFi RSSI (dBm)
    "\"ad\":%d,"                                    // vrij geheugen (%)
    "\"ae\":%u,"                                    // grootste blok (KB)
    "\"af\":%u"                                     // laagste heap (KB)
    "}",
    (unsigned long)uptime_sec,
    tb[0], tb[1], tb[2], tb[3], tb[4], tb[5],
    ds_count, e_buf, al_buf,
    isnan(humi) ? 0 : (int)round(humi), scd_humi,
    isnan(dew) ? 0.0f : dew, dew_alert, co2, vent_percent,
    heating_setpoint, eff_setpoint, heating_on, tstat_on, home_mode,
    light_ldr, night, mov1_triggers, mov2_triggers, mov1_light, mov2_light,
    pixel_on_str, pixel_mode_str, (int)neo_r, (int)neo_g, (int)neo_b, bed,
    pwTotal(), kwhTotal(),
    ar_buf,
    (int)WiFi.RSSI(),
    (int)((ESP.getFreeHeap() * 100) / ESP.getHeapSize()),
    (unsigned)(ESP.getMaxAllocHeap() / 1024),
    (unsigned)(ESP.getMinFreeHeap() / 1024)
  );

  return json;  // v2.7: const char* — geen String-kopie op heap
}











// v3.13: bij een vast IP de DNS nakijken; leeg (0.0.0.0) -> opnieuw zetten (router + 8.8.8.8)
void checkStaticDns() {
  if (!static_ip_used || WiFi.status() != WL_CONNECTED) return;
  if (WiFi.dnsIP(0) == IPAddress(0, 0, 0, 0)) {
    WiFi.setDNS(static_gw, IPAddress(8, 8, 8, 8));
    Serial.printf("[DNS] was leeg -> opnieuw gezet: %s + %s\n", WiFi.dnsIP(0).toString().c_str(), WiFi.dnsIP(1).toString().c_str());
  }
}

// ============== v3.12: CONFIG BEWAREN EN TERUGZETTEN ==============
void cfgPrintJsonStr(AsyncResponseStream *p, const char *v) {
  p->print('"');
  for (const char *c = v; *c; c++) {
    if (*c == '"' || *c == '\\') { p->print('\\'); p->print(*c); }
    else if ((uint8_t)*c < 0x20) p->printf("\\u%04x", (uint8_t)*c);
    else p->print(*c);
  }
  p->print('"');
}

void cfgPrintEntry(AsyncResponseStream *p, nvs_handle_t h, const char *key, nvs_type_t type, const char *label, char kind, bool &first) {
  p->print(first ? "\n    " : ",\n    ");
  first = false;
  cfgPrintJsonStr(p, key);
  p->print(": { \"label\": ");
  cfgPrintJsonStr(p, label);
  p->print(", \"value\": ");
  switch (type) {
    case NVS_TYPE_U8:  { uint8_t v = 0;  nvs_get_u8(h, key, &v);  p->printf("%u", (unsigned)v); break; }
    case NVS_TYPE_I8:  { int8_t v = 0;   nvs_get_i8(h, key, &v);  p->printf("%d", (int)v); break; }
    case NVS_TYPE_U16: { uint16_t v = 0; nvs_get_u16(h, key, &v); p->printf("%u", (unsigned)v); break; }
    case NVS_TYPE_I16: { int16_t v = 0;  nvs_get_i16(h, key, &v); p->printf("%d", (int)v); break; }
    case NVS_TYPE_U32: { uint32_t v = 0; nvs_get_u32(h, key, &v); p->printf("%lu", (unsigned long)v); break; }
    case NVS_TYPE_I32: { int32_t v = 0;  nvs_get_i32(h, key, &v); p->printf("%ld", (long)v); break; }
    case NVS_TYPE_STR: {
      size_t len = 0;
      if (nvs_get_str(h, key, NULL, &len) != ESP_OK || len == 0 || len > 512) { p->print("\"\""); break; }
      char *buf = (char *)malloc(len);
      if (!buf) { p->print("null"); break; }
      nvs_get_str(h, key, buf, &len);
      if (kind == 'x') p->print(buf[0] ? "\"***\"" : "\"\"");
      else cfgPrintJsonStr(p, buf);
      free(buf);
      break;
    }
    case NVS_TYPE_BLOB: {
      size_t len = 0;
      if (nvs_get_blob(h, key, NULL, &len) != ESP_OK || len == 0 || len > 512) { p->print("null"); break; }
      uint8_t *b = (uint8_t *)malloc(len);
      if (!b) { p->print("null"); break; }
      nvs_get_blob(h, key, b, &len);
      if (kind == 'f' && len == 4) { float f; memcpy(&f, b, 4); p->printf("%.2f", f); }
      else { p->print('"'); for (size_t i = 0; i < len; i++) p->printf("%02X", b[i]); p->print('"'); }
      free(b);
      break;
    }
    default: p->print("null"); break;
  }
  p->print(" }");
}

void handleConfigExport(AsyncWebServerRequest *request) {
  char date[11] = "";   // datum van de browser (?d=JJJJ-MM-DD)
  if (request->hasParam("d")) {
    String d = request->getParam("d")->value();
    int n = 0;
    for (unsigned i = 0; i < d.length() && n < 10; i++) { char c = d[i]; if ((c >= '0' && c <= '9') || c == '-') date[n++] = c; }
    date[n] = 0;
  }
  const int MAXK = 200;
  struct K { char key[16]; nvs_type_t type; bool done; };
  K *keys = (K *)malloc(sizeof(K) * MAXK);
  if (!keys) { request->send(500, "text/plain", "geen geheugen"); return; }
  int nk = 0;
  nvs_iterator_t it = NULL;
  esp_err_t res = nvs_entry_find(NVS_DEFAULT_PART_NAME, "room-config", NVS_TYPE_ANY, &it);
  while (res == ESP_OK && nk < MAXK) {
    nvs_entry_info_t info;
    nvs_entry_info(it, &info);
    strlcpy(keys[nk].key, info.key, sizeof(keys[nk].key));
    keys[nk].type = info.type; keys[nk].done = false; nk++;
    res = nvs_entry_next(&it);
  }
  nvs_release_iterator(it);
  nvs_handle_t h;
  if (nvs_open("room-config", NVS_READONLY, &h) != ESP_OK) { free(keys); request->send(500, "text/plain", "NVS niet leesbaar"); return; }

  AsyncResponseStream *p = request->beginResponseStream("application/json");
  if (request->hasParam("dl")) {
    char fn[96], rn[40]; int n = 0;
    for (const char *c = room_id; *c && n < 32; c++) if (isalnum((uint8_t)*c) || *c == '-' || *c == '_') rn[n++] = *c;
    rn[n] = 0;
    snprintf(fn, sizeof(fn), "attachment; filename=\"%s_config%s%s.json\"", rn[0] ? rn : "room", date[0] ? "_" : "", date);
    p->addHeader("Content-Disposition", fn);
  }
  p->print("{\n  \"room\": "); cfgPrintJsonStr(p, room_id);
  p->print(",\n  \"version\": \"ROOM " ROOM_VERSION "\"");
  p->print(",\n  \"date\": "); cfgPrintJsonStr(p, date);
  p->print(",\n  \"mac\": "); cfgPrintJsonStr(p, WiFi.macAddress().c_str());
  p->printf(",\n  \"ip\": \"%s\"", WiFi.localIP().toString().c_str());
  p->print(",\n  \"nvs\": {");
  bool first = true;
  char kbuf[20], lbuf[96];
  for (int t = 0; t < CFG_LABELS_N; t++) {
    const CfgLabel &L = CFG_LABELS[t];
    size_t kl = strlen(L.key);
    if (kl && L.key[kl - 1] == '*') {
      for (int idx = 0; idx < 64; idx++) {
        snprintf(kbuf, sizeof(kbuf), "%.*s%d", (int)(kl - 1), L.key, idx);
        for (int i = 0; i < nk; i++) if (!keys[i].done && !strcmp(keys[i].key, kbuf)) {
          snprintf(lbuf, sizeof(lbuf), L.label, idx);
          cfgPrintEntry(p, h, kbuf, keys[i].type, lbuf, L.kind, first);
          keys[i].done = true;
        }
      }
    } else {
      for (int i = 0; i < nk; i++) if (!keys[i].done && !strcmp(keys[i].key, L.key)) {
        cfgPrintEntry(p, h, L.key, keys[i].type, L.label, L.kind, first);
        keys[i].done = true;
      }
    }
  }
  for (int i = 0; i < nk; i++) if (!keys[i].done) cfgPrintEntry(p, h, keys[i].key, keys[i].type, "(geen label)", 's', first);
  p->print("\n  }\n}\n");
  nvs_close(h);
  free(keys);
  request->send(p);
}

int cfgFindLabel(const char *key) {
  for (int t = 0; t < CFG_LABELS_N; t++) {
    const char *k = CFG_LABELS[t].key;
    size_t kl = strlen(k);
    if (kl && k[kl - 1] == '*') {
      if (strncmp(key, k, kl - 1) != 0) continue;
      const char *d = key + kl - 1;
      if (!*d) continue;
      bool digits = true;
      for (; *d; d++) if (*d < '0' || *d > '9') { digits = false; break; }
      if (digits) return t;
    } else if (!strcmp(key, k)) return t;
  }
  return -1;
}

int cfgHexNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

// POST /config_restore, veld "cfg" = regels "sleutel<TAB>waarde" (de browser zet het JSON-bestand om)
void handleConfigRestore(AsyncWebServerRequest *request) {
  if (!request->hasParam("cfg", true)) { request->send(400, "text/plain", "Geen gegevens ontvangen."); return; }
  String cfg = request->getParam("cfg", true)->value();
  int ok = 0, skipped = 0;
  String skip;
  // v3.22: DS18B20-namen en kamersensor via het adres, niet via het nummer (zoals VAKANTIEHUIZEN v1.23)
  const int FMAX = 16;
  uint8_t f_addr[FMAX][8]; bool f_has[FMAX] = {false}; String f_nick[FMAX];
  int f_prim = -1;
  preferences.begin("room-config", false);
  int pos = 0;
  while (pos < (int)cfg.length()) {
    int nl = cfg.indexOf('\n', pos);
    if (nl < 0) nl = cfg.length();
    String line = cfg.substring(pos, nl);
    pos = nl + 1;
    line.replace("\r", "");
    int tab = line.indexOf('\t');
    if (tab <= 0) continue;
    String key = line.substring(0, tab), val = line.substring(tab + 1);
    if (key.startsWith("ds_addr_") || key.startsWith("ds_nick_")) {
      int k = key.substring(8).toInt();
      if (k >= 0 && k < FMAX) {
        if (key[3] == 'a') {
          f_has[k] = (val.length() == 16);
          for (int j = 0; j < 8 && f_has[k]; j++) {
            int hi = cfgHexNibble(val[2 * j]), lo = cfgHexNibble(val[2 * j + 1]);
            if (hi < 0 || lo < 0) f_has[k] = false; else f_addr[k][j] = (hi << 4) | lo;
          }
        } else f_nick[k] = val;
      }
      continue;
    }
    if (key == "ds_primary") { f_prim = val.toInt(); continue; }
    int t = (key.length() <= 15) ? cfgFindLabel(key.c_str()) : -1;
    char rt = (t >= 0) ? CFG_LABELS[t].rt : '-';
    bool bad = false;
    if (rt != '-' && val != "***") {
      switch (rt) {
        case 'b': preferences.putBool(key.c_str(), val.toInt() != 0 || val == "true"); break;
        case 'i': preferences.putInt(key.c_str(), val.toInt()); break;
        case 'c': preferences.putUChar(key.c_str(), (uint8_t)constrain(val.toInt(), 0, 255)); break;
        case 'L': preferences.putULong(key.c_str(), strtoul(val.c_str(), nullptr, 10)); break;
        case 'f': preferences.putFloat(key.c_str(), val.toFloat()); break;
        case 'h': {
          int n = val.length() / 2;
          if (n <= 0 || n > 512 || (val.length() & 1)) { bad = true; break; }
          uint8_t *b = (uint8_t *)malloc(n);
          if (!b) { bad = true; break; }
          for (int i = 0; i < n && !bad; i++) {
            int hi = cfgHexNibble(val[2 * i]), lo = cfgHexNibble(val[2 * i + 1]);
            if (hi < 0 || lo < 0) bad = true; else b[i] = (hi << 4) | lo;
          }
          if (!bad) preferences.putBytes(key.c_str(), b, n);
          free(b);
          break;
        }
        default: preferences.putString(key.c_str(), val); break;
      }
    } else bad = true;
    if (bad) { skipped++; if (skip.length() < 300) { skip += skip.length() ? ", " : ""; skip += key; } }
    else ok++;
  }
  // v3.22: bestandsnummer k -> nummer j van de sensor met hetzelfde adres op deze controller
  int map[FMAX]; int matched = 0; bool anyAddr = false;
  for (int k = 0; k < FMAX; k++) {
    map[k] = -1;
    if (f_has[k]) { anyAddr = true; for (int j = 0; j < ds_count; j++) if (!memcmp(f_addr[k], ds_addrs[j], 8)) { map[k] = j; matched++; break; } }
  }
  if (!anyAddr) for (int k = 0; k < FMAX; k++) map[k] = (k < ds_count) ? k : -1;   // bestand zonder adressen: op nummer
  for (int k = 0; k < FMAX; k++) if (map[k] >= 0 && f_nick[k].length()) {
    char nkey[16]; snprintf(nkey, sizeof(nkey), "ds_nick_%d", map[k]);
    preferences.putString(nkey, f_nick[k]); ok++;
  }
  if (f_prim >= 0 && f_prim < FMAX && map[f_prim] >= 0) { preferences.putInt(NVS_DS_PRIMARY, map[f_prim]); ok++; }   // anders huidige keuze houden
  preferences.end();
  Serial.printf("[CONFIG] %d instellingen teruggezet (DS: %d sensoren herkend op adres), %d overgeslagen\n", ok, matched, skipped);
  char msg[480];
  snprintf(msg, sizeof(msg), "%d instellingen teruggezet (DS18B20: %d sensoren herkend op adres). Niet teruggezet (%d): %s. De controller herstart nu.",
           ok, matched, skipped, skip.length() ? skip.c_str() : "-");
  request->send(200, "text/plain", msg);
  if (ok > 0) { restart_cause = CW_SAVE; restart_at = millis() + 3000UL; }   // herstart vanuit loop()
}

void setup() {
  Serial.begin(115200);
  releaseUsbPins();   // v3.4.2: IO12/IO13 vrij voor het shield (IO13 = I2C SDA)
  delay(1500);
  while (Serial.available()) Serial.read();  // flush
  // v3.2: versie, reden herstart en opstartteller
  boot_reason = esp_reset_reason();
  {
    Preferences bootPrefs;
    bootPrefs.begin("crash-log", false);
    boot_count = bootPrefs.getUInt("boots", 0) + 1;
    bootPrefs.putUInt("boots", boot_count);
    bootPrefs.end();
  }
  Serial.printf("\n=== ESP32-C6 ROOM %s ===\n", ROOM_VERSION);
  Serial.printf("[BOOT] Opstart #%u — reden: %s\n", boot_count, resetReasonText(boot_reason));

  // v3.3: "laatste stap" van vóór de herstart ophalen en in de geschiedenis (NVS h1–h3) zetten
  {
    bool crumbs_ok = (crumb_magic == CRUMB_MAGIC) && (boot_reason != ESP_RST_POWERON);
    char entry[160];
    if (crumbs_ok) {
      uint8_t cl = crumb_loop < CL_COUNT ? crumb_loop : CL_NONE;
      uint8_t cw = crumb_web  < CW_COUNT ? crumb_web  : CW_NONE;
      unsigned long ago = (crumb_up_s >= crumb_web_s) ? (crumb_up_s - crumb_web_s) : 0;
      if (cw == CW_NONE) {
        snprintf(prev_step, sizeof(prev_step), "loop: %s", CRUMB_LOOP_TXT[cl]);
      } else {
        snprintf(prev_step, sizeof(prev_step), "loop: %s &middot; web: %s (%lu s ervoor)",
                 CRUMB_LOOP_TXT[cl], CRUMB_WEB_TXT[cw], ago);
      }
      snprintf(entry, sizeof(entry), "#%u %s &middot; na %.1f u &middot; %s",
               boot_count, resetReasonText(boot_reason), crumb_up_s / 3600.0f, prev_step);
    } else {
      snprintf(entry, sizeof(entry), "#%u %s", boot_count, resetReasonText(boot_reason));
    }
    Preferences histPrefs;
    histPrefs.begin("crash-log", false);
    String h1 = histPrefs.getString("h1", ""), h2 = histPrefs.getString("h2", "");
    histPrefs.putString("h3", h2);
    histPrefs.putString("h2", h1);
    if (histPrefs.putString("h1", entry) == 0) hist_write_failed = true;   // v3.4.4: bewaren mislukt?
    histPrefs.end();
    Serial.printf("[BOOT] Laatste stap vóór de herstart: %s\n", crumbs_ok ? prev_step : "(niet gekend: stroom aan of eerste start)");
    crumb_magic = CRUMB_MAGIC;
    crumb_loop = CL_SETUP; crumb_web = CW_NONE; crumb_web_s = 0; crumb_up_s = 0;
  }

  // v2.4 FIX 7: Crash-logging — lees vorige crash uit NVS bij elke boot
  {
    Preferences crashPrefs;
    crashPrefs.begin("crash-log", true);  // read-only
    char lastCrash[48];
    String tmp = crashPrefs.getString("reason", "geen");
    strlcpy(lastCrash, tmp.c_str(), sizeof(lastCrash));
    uint32_t crashCnt = crashPrefs.getUInt("count", 0);
    crashPrefs.end();
    if (crashCnt > 0) {
      Serial.printf("[BOOT] ⚠️  Lage-heap meldingen: %u (laatste: %s)\n", crashCnt, lastCrash);
    } else {
      Serial.println("[BOOT] Geen lage-heap meldingen.");
    }
  }
  Serial.println("Commando's: 'R' = NVS reset, 'reset_nvs', 'status'");
  Serial.println("\nType 'R' binnen 5 sec voor NVS reset...");
  unsigned long boot_start = millis();
  while (millis() - boot_start < 5000) {
    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == 'R' || c == 'r') {
        Serial.println("-> NVS reset!");
        preferences.begin("room-config", false);
        preferences.clear();
        preferences.end();
        delay(300);
        ESP.restart();
      }
    }
    delay(10);
  }
  Serial.println("(geen reset)");

  // === NVS INITIALISATIE ===
  preferences.begin("room-config", false);  // read/write mode


  // ===== BOOT: restore pixel states from NVS =====
  for (int i = 0; i < pixels_num; i++) {

    // v3.8a: modi worden later geladen (loadPixelModes); hier enkel aan/uit van manuele pixels
    char pkey[24]; snprintf(pkey, sizeof(pkey), "%s%d", NVS_PIXEL_ON_BASE, i);
    pixel_on[i] = preferences.getBool(pkey, false);
  }
  

  // Detecteer eerste boot / lege NVS → zet defaults + melding
  bool first_boot = preferences.getString(NVS_ROOM_ID, "").isEmpty();
  
  if (first_boot) {
    Serial.println("\n*** EERSTE BOOT GEDTECTEERD – DEFAULTS TOEPASSEN ***");
    
    // Zet alle defaults in NVS
    preferences.putString(NVS_ROOM_ID, "Testroom");
    preferences.putString(NVS_WIFI_SSID, "netwerknaam");
    preferences.putString(NVS_WIFI_PASS, "paswoord");
    preferences.putString(NVS_STATIC_IP, "192.168.xx.xx");
    
    preferences.putInt(NVS_HEATING_SETPOINT, 20);
    preferences.putInt(NVS_VENT_REQUEST, 25);  // v2.21: default 25%
    preferences.putInt(NVS_CO2_LO, 600);       // v3.4.3
    preferences.putInt(NVS_CO2_HI, 1200);      // v3.4.3
    preferences.putFloat(NVS_DEW_MARGIN, 2.0);
    preferences.putInt(NVS_HOME_MODE, 0);
    preferences.putInt(NVS_LIGHT_THRESHOLD, 50);
    preferences.putULong(NVS_MOV_WINDOW, 60000UL);
    preferences.putInt(NVS_LDR_DARK, 50);
    preferences.putBool(NVS_LDR_INV, true);    // v3.5.3: nieuwe schaal
    
    preferences.putBool(NVS_CO2_ENABLED, false);
    preferences.putBool(NVS_SCD_ASC, true);      // v3.4
    preferences.putFloat(NVS_SCD_TOFF, 4.0f);    // v3.4
    preferences.putInt(NVS_SCD_REF, 420);        // v3.6.3
    preferences.putBool(NVS_MOV2_ENABLED, true);
    preferences.putBool(NVS_TSTAT_ENABLED, true);
    preferences.putBool(NVS_ADC_ENABLED, false);   // v3.5.2
    preferences.putUChar(NVS_NEO_R, 255);
    preferences.putUChar(NVS_NEO_G, 255);
    preferences.putUChar(NVS_NEO_B, 255);
    preferences.putInt(NVS_PIXELS_NUM, 8);
    for (int i = 0; i < 30; i++) {
      char pbkey[24]; snprintf(pbkey, sizeof(pbkey), "%s%d", NVS_PIXEL_ON_BASE, i);
      preferences.putBool(pbkey, false);
    }
    preferences.putInt(NVS_PIXEL_MODE_0, 0);
    preferences.putInt(NVS_PIXEL_MODE_1, 0);
    Serial.println("Defaults opgeslagen in NVS. Configureer via webinterface /settings");
  }
  
  // Laad alles uit NVS — v2.10: strlcpy naar char[] i.p.v. String=
  { String tmp = preferences.getString(NVS_ROOM_ID, "Testroom");
    strlcpy(room_id, tmp.c_str(), sizeof(room_id)); }
  // mdns_name verwijderd (v2.10) — ongebruikt na MDNS.begin() verwijdering
  { String tmp = preferences.getString(NVS_WIFI_SSID, "netwerknaam");
    strlcpy(wifi_ssid, tmp.c_str(), sizeof(wifi_ssid)); }
  { String tmp = preferences.getString(NVS_WIFI_PASS, "paswoord");
    strlcpy(wifi_pass, tmp.c_str(), sizeof(wifi_pass)); }
  { String tmp = preferences.getString(NVS_STATIC_IP, "192.168.xx.xx");
    strlcpy(static_ip_str, tmp.c_str(), sizeof(static_ip_str)); }
  
  heating_setpoint_default = preferences.getInt(NVS_HEATING_SETPOINT, 20);
  vent_request_default     = preferences.getInt(NVS_VENT_REQUEST, 25);  // v2.21: default 25%
  co2_vent_lo              = constrain(preferences.getInt(NVS_CO2_LO, 600), 400, 2000);   // v3.4.3
  co2_vent_hi              = constrain(preferences.getInt(NVS_CO2_HI, 1200), 500, 5000);  // v3.4.3
  if (co2_vent_hi < co2_vent_lo + 100) co2_vent_hi = co2_vent_lo + 100;
  dew_safety_margin        = constrain(preferences.getFloat(NVS_DEW_MARGIN, 2.0), -10.0f, 10.0f);
  dew_prot_en              = preferences.getBool(NVS_DEW_EN, true);                              // v3.8
  heat_hyst                = constrain(preferences.getFloat(NVS_HYST, 1.0f), 0.2f, 5.0f);        // v3.8
  sp_min                   = constrain(preferences.getInt(NVS_SP_MIN, 10), 2, 25);               // v3.8
  home_mode_default        = preferences.getInt(NVS_HOME_MODE, 0);
  light_dark_threshold     = preferences.getInt(NVS_LIGHT_THRESHOLD, 50);
  mov_window_ms            = preferences.getULong(NVS_MOV_WINDOW, 60000UL);
  ldr_dark_threshold       = preferences.getInt(NVS_LDR_DARK, 50);
  // v3.5.3: LDR-schaal omgekeerd → bewaarde drempel eenmalig omrekenen (zelfde lichtniveau)
  if (!preferences.isKey(NVS_LDR_INV)) {
    int oud = ldr_dark_threshold;
    ldr_dark_threshold = constrain(100 - oud, 0, 100);
    preferences.putInt(NVS_LDR_DARK, ldr_dark_threshold);
    preferences.putBool(NVS_LDR_INV, true);
    Serial.printf("[NVS] LDR-drempel omgerekend naar de nieuwe schaal: %d -> %d\n", oud, ldr_dark_threshold);
  }
  
  co2_enabled      = preferences.getBool(NVS_CO2_ENABLED, false);   // v2.5 fix: default false. v3.4: = SCD41 aan/uit
  scd_asc          = preferences.getBool(NVS_SCD_ASC, true);        // v3.4
  scd_toff         = constrain(preferences.getFloat(NVS_SCD_TOFF, 4.0f), 0.0f, 20.0f);  // v3.4
  scd_ref          = constrain(preferences.getInt(NVS_SCD_REF, 420), 380, 500);         // v3.6.3
  mov2_enabled     = preferences.getBool(NVS_MOV2_ENABLED, true);
  num_mov_pixels = 1 + (mov2_enabled ? 1 : 0);  // v2.4 FIX 4: 'int' verwijderd — was lokale shadowing van globale variabele → globale bleef altijd 2
  tstat_enabled    = preferences.getBool(NVS_TSTAT_ENABLED, true);
  adc_enabled      = preferences.getBool(NVS_ADC_ENABLED, false);   // v3.5.2
  { String tmp = preferences.getString(NVS_ADC_NAME, "");
    strlcpy(adc_name, tmp.c_str(), sizeof(adc_name)); }
  adc_factor       = constrain(preferences.getFloat(NVS_ADC_FACTOR, 1.0f), 0.01f, 100.0f);
  // v3.5.2: oude keys van stof en lichtstraal eenmalig wissen; v3.14: ook zonlicht (sun_en)
  { const char* oud[] = { "dust_en", "beam_en", "beam_thresh", "sun_en" };
    for (const char* k : oud) if (preferences.isKey(k)) { preferences.remove(k); Serial.printf("[NVS] Oude key %s gewist\n", k); } }
  serial_verbose   = preferences.getBool(NVS_SERIAL_VERBOSE, true);
  serial_interval  = constrain(preferences.getInt(NVS_SERIAL_INTERVAL, 15), 5, 30);
  neo_r = preferences.getUChar(NVS_NEO_R, 255);
  neo_g = preferences.getUChar(NVS_NEO_G, 255);
  neo_b = preferences.getUChar(NVS_NEO_B, 255);
  pixels_num = preferences.getInt(NVS_PIXELS_NUM, 8);
  pixels_num = constrain(pixels_num, 1, MAX_PIXELS);   // v3.10: max. 20 gewone pixels          // Laad aantal pixels uit NVS. (limiet)


  // === PIXEL NICKNAMES INITIALISEREN ===
  // v2.10: char[30][32] — geen heap-alloc per nickname
  for (int i = 0; i < 30; i++) {
    char nickkey[24]; snprintf(nickkey, sizeof(nickkey), "%s%d", NVS_PIXEL_NICK_BASE, i);
    if (i >= pixels_num) {   // v3.25: restjes van vroegere pixels wissen
      char k2[24];
      if (preferences.isKey(nickkey)) preferences.remove(nickkey);
      snprintf(k2, sizeof(k2), "%s%d", NVS_PIXEL_USER_ON_BASE, i); if (preferences.isKey(k2)) preferences.remove(k2);
      snprintf(k2, sizeof(k2), "%s%d", NVS_PIXEL_ON_BASE, i);      if (i > pixels_num && preferences.isKey(k2)) preferences.remove(k2);   // pixel_on_<FXI> blijft
      snprintf(k2, sizeof(k2), "plug_%d", i); if (preferences.isKey(k2)) preferences.remove(k2);   // v3.26
      pixel_nicknames[i][0] = '\0';
      continue;
    }
    String tmp = preferences.getString(nickkey, "");
    if (tmp.isEmpty()) {
      // Genereer default nickname
      snprintf(pixel_nicknames[i], sizeof(pixel_nicknames[i]), "%s Pixel %d", room_id, i);
      preferences.putString(nickkey, pixel_nicknames[i]);
    } else {
      strlcpy(pixel_nicknames[i], tmp.c_str(), sizeof(pixel_nicknames[i]));
    }
  }
  


  loadPlugs();   // v3.26
  // === PIXEL STATES LADEN UIT NVS ===
  for (int i = 0; i < pixels_num; i++) {
    char pukey[24]; snprintf(pukey, sizeof(pukey), "%s%d", NVS_PIXEL_USER_ON_BASE, i);
    pixel_user_on[i] = preferences.getBool(pukey, false);
    pixel_on[i] = pixel_user_on[i];   // startwaarde, auto-logica kan dit overschrijven
  }



  // v3.8a: pixelmodi, "altijd aan" en eigen kleuren
  loadPixelModes();
  kwhLoad();   // v3.20 (v3.23: uit loadPixelModes gehaald)
  loadFx();   // v3.8b: effectstrook



  // Als aantal pixels gewijzigd is, zorg dat nieuwe pixels een default krijgen
  for (int i = pixels_num; i < 30; i++) {
    pixel_nicknames[i][0] = '\0';  // Niet gebruiken
  }



  
  // Pas runtime variabelen aan met geladen waarden
  heating_setpoint = heating_setpoint_default;
  vent_percent     = vent_request_default;
  home_mode        = home_mode_default;
  LDR_DARK_THRESHOLD = ldr_dark_threshold;      // Const vervangen door variabele
  loadDayNight();   // v3.24



  // Bed modus persistent maken
  bed = preferences.getBool(NVS_BED_STATE, false);  // default: UIT


  // Laad pixel_on[] persistent uit NVS
  for (int i = 0; i < pixels_num; i++) {
    char pokey[24]; snprintf(pokey, sizeof(pokey), "%s%d", NVS_PIXEL_ON_BASE, i);
    pixel_on[i] = preferences.getBool(pokey, false);
  }


  // Thuis/Uit modus persistent maken
  home_mode = preferences.getInt(NVS_HOME_MODE_STATE, home_mode_default);

  // Heating Setpoint persistent maken
  heating_setpoint = preferences.getInt(NVS_CURRENT_SETPOINT, heating_setpoint_default);
  if (heating_setpoint < sp_min) {   // v3.8: minimum setpoint trekt een lager setpoint mee op
    heating_setpoint = sp_min;
    preferences.putInt(NVS_CURRENT_SETPOINT, heating_setpoint);
  }

  // Fade duration persistent maken
  fade_duration = preferences.getInt(NVS_FADE_DURATION, 2);
  fade_duration = constrain(fade_duration, 1, 10);
  light_on_min  = preferences.getInt(NVS_LIGHT_ON_MIN, 0);
  light_on_min  = constrain(light_on_min, 0, 30);
  updateFadeInterval();


  
  Serial.printf("Room ID: %s\n", room_id);
  // mDNS naam niet meer getoond (MDNS verwijderd v2.9)
  
  if (first_boot) {
    Serial.println("Typ 'reset_nvs' in serial monitor voor factory reset");
  }


  pinMode(PIR_MOV1, INPUT_PULLUP);  // Voor 3.3V HC-SR501: beweging = LOW
  pinMode(PIR_MOV2, INPUT_PULLUP);
  pinMode(FREE_IO12, INPUT); pinMode(FREE_IO7, INPUT);   // v3.5.2: vrij (was stofsensor)
  pinMode(TSTAT_PIN, INPUT_PULLUP);
  pinMode(GP3_ADC_PIN, INPUT);   // v3.5.2: Generic ADC

  pinMode(DHT_PIN, INPUT_PULLUP);   // v3.4.4: eigen DHT22-uitlezing (geen dht.begin() meer)
  // v3.4: I2C + SCD41, alleen als de sensor aan staat in /settings
  if (co2_enabled) {
    Wire.begin(I2C_SDA, I2C_SCL);
    Wire.setClock(100000);
    scd.begin(Wire, SCD41_I2C_ADDR_62);
    scdInit();
  }

  // DS18B20: laad uit NVS of scan bij eerste boot
  if (ds_count == 0 && preferences.getInt(NVS_DS_COUNT, 0) == 0) {
    Serial.println("Eerste boot of geen sensoren in NVS → scan uitvoeren...");
    scanDS18B20();
  } else {
    loadDS18B20fromNVS();
    Serial.printf("DS18B20: %d sensor(s) geladen uit NVS\n", ds_count);
  }


  pixels.begin();
    pixels.updateLength(MAX_PIXELS + FX_MAX_LEN);   // Tijdelijk max → stuurt zwart naar ALLE fysieke LEDs (v3.10: incl. strook)
    pixels.clear();
    pixels.show();             // Zet LEDs 6+ ook uit (anders blijven ze hangen)
    pixels.updateLength(pixels_num + fx.len);  // v3.10: gewone pixels + strook
    pixels.clear();
    pixels.show();
    initFadeEngine();
    updateFadeInterval();



  // === FORCEER PIXEL STATES NA NVS LADEN (DIRECT ZICHTBAAR BIJ POWER-ON) ===
  for (int i = 0; i < pixels_num; i++) {
    uint8_t r = 0, g = 0, b = 0;
    bool is_on = false;

    {  // v3.8a: per modus
      uint8_t m = pxEff(i);
      if (m == PXM_MOV1 || m == PXM_MOV2) is_on = (bed != 1) && px_ovr[i];
      else if (m == PXM_NIGHT)            is_on = false;   // loop() beslist meteen
      else                                is_on = pixel_on[i];
      pixel_on[i] = is_on;
      uint8_t cr, cg, cb; pxRGB(i, cr, cg, cb);
      r = is_on ? cr : 0; g = is_on ? cg : 0; b = is_on ? cb : 0;
    }

    pixels.setPixelColor(i, r, g, b);
    currR[i] = r; currG[i] = g; currB[i] = b;
    targetR[i] = r; targetG[i] = g; targetB[i] = b;
    startR[i] = r; startG[i] = g; startB[i] = b;
    fade_progress[i] = 1.0f;
  }
  pixels.show();  // Toon meteen de juiste staat





  // v3.6: hostnaam (vóór WiFi.mode), geen modem-slaap, gebeurtenissen volgen
  makeMdnsHost();
  wifi_configured = wifi_ssid[0] && strcmp(wifi_ssid, "netwerknaam") != 0;
  WiFi.onEvent(onWiFiEvent);
  WiFi.setHostname(mdns_host);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);

  // === DYNAMISCHE WIFI + STATIC IP UIT NVS ===
  IPAddress local_ip;
  if (local_ip.fromString(static_ip_str)) {
    // Valide IP gevonden in NVS → gebruik static config
    IPAddress gateway;
    IPAddress subnet(255, 255, 255, 0);

    // Simpele heuristiek: gateway is meestal .1 in hetzelfde subnet
    gateway = local_ip;
    gateway[3] = 1;

    WiFi.config(local_ip, gateway, subnet, gateway, IPAddress(8, 8, 8, 8));  // v3.13: DNS = router + 8.8.8.8 (reserve)
    static_ip_used = true;
    static_gw = gateway;
    Serial.printf("Static IP ingesteld: %s (gateway %s, DNS %s + 8.8.8.8)\n", local_ip.toString().c_str(), gateway.toString().c_str(), gateway.toString().c_str());
  } else {
    Serial.println("Geen geldig static IP in NVS → DHCP gebruiken");
  }

  // Verbind met WiFi uit NVS
  Serial.print("Verbinden met WiFi SSID: ");
  Serial.println(wifi_ssid);
  WiFi.begin(wifi_ssid, wifi_pass);

  // Haal MAC op NA WiFi.begin voor betere compatibiliteit
  { String tmp = WiFi.macAddress(); strlcpy(mac_address, tmp.c_str(), sizeof(mac_address)); }
  Serial.printf("MAC adres: %s\n", mac_address);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {  // 20 seconden timeout
    delay(500);
    Serial.print(".");
    attempts++;
  }

  // WiFi successfully connected!
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi verbonden!");
    Serial.println("IP adres: " + WiFi.localIP().toString());
    ap_mode_active = false;  // Normale mode
  } else {

    // v3.6: SSID ingesteld maar geen router → nood-AP, sensoren en verwarming blijven werken,
    //       de router wordt verder geprobeerd (loop). Geen SSID → AP-setupmodus zoals vroeger.
    if (wifi_configured) Serial.println("\nRouter niet bereikbaar → nood-AP; blijft de router proberen...");
    else Serial.println("\nGeen WiFi ingesteld → Access Point voor configuratie...");
    
    // v3.13: setupmodus = enkel AP (een zoekende client laat de radio van kanaal springen en het AP wegvallen);
    // nood-AP = AP + client, want de controller moet de router blijven zoeken.
    if (wifi_configured) WiFi.mode(WIFI_AP_STA);
    else { WiFi.disconnect(true); delay(100); WiFi.mode(WIFI_AP); }
    
    char ap_ssid[48];
    snprintf(ap_ssid, sizeof(ap_ssid), "ROOM-%s", room_id);
    WiFi.softAP(ap_ssid);

    IPAddress ap_ip(192, 168, 4, 1);
    WiFi.softAPConfig(ap_ip, ap_ip, IPAddress(255, 255, 255, 0));
    
    Serial.println("\n=== ACCESS POINT GESTART ===");
    Serial.printf("SSID: %s\n", ap_ssid);
    Serial.println("Wachtwoord: roomconfig");
    Serial.println("IP: http://192.168.4.1");
    Serial.println("Ga naar http://192.168.4.1/settings om je WiFi in te stellen");
    Serial.println("Na opslaan reboot de controller automatisch");
    Serial.println("=======================================\n");
    
    // Belangrijk: geef de iPhone tijd om het netwerk te zien
    delay(1000);
    if (wifi_configured) {
      ap_rescue = true;           // v3.6: nood-AP, normale werking blijft
      wifi_lost_since = millis();
      WiFi.begin(wifi_ssid, wifi_pass);   // blijven proberen op de achtergrond
    } else {
      ap_mode_active = true;      // setupmodus: geen metingen, geen verwarming
    }

    Serial.println("AP actief → webserver en DNS blijven actief");
    
    dnsServer.start(DNS_PORT, "*", ap_ip);
    Serial.println("DNS captive portal actief (alle domeinen → 192.168.4.1)");

  }


  // v3.13: geen SNTP meer (configTzTime crashte op het Ysermonde-bord; de klok in de kop komt van de browser)




  Serial.println("\nIP: " + WiFi.localIP().toString());

  // v3.6: mDNS terug (enkel met een echte WiFi-verbinding)
  if (WiFi.status() == WL_CONNECTED) { startMdns(); wifi_got_ip = false; }



  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
  DefaultHeaders::Instance().addHeader("Cache-Control", "no-cache, no-store, must-revalidate, max-age=0");
  DefaultHeaders::Instance().addHeader("Pragma", "no-cache");
  DefaultHeaders::Instance().addHeader("Expires", "-1");



  // === HOME PAGE ===
    // v3.1: LANDINGSPAGINA — eenvoudige bediening voor iedereen (zie landing.h)
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_LANDING);  // v3.3
      AsyncResponseStream *p = request->beginResponseStream("text/html; charset=utf-8");
      p->print(FPSTR(LANDING_TITEL));   // v3.6.2: kamernaam als titel
      printEsc(p, room_id);
      p->print(FPSTR(LANDING_KOP));
      p->print(room_id);
      p->print(FPSTR(LANDING_MIDDEN));
      p->printf("<script>var CFG={spmin:%d,", sp_min);   // v3.8: onderkant schuifbalk
      p->print(F("ver:\"ROOM " ROOM_VERSION "\",mov2:"));
      p->print(mov2_enabled ? 1 : 0);
      p->print(F(",px:["));
      for (int i = 0; i < pixels_num + (hasFx() ? 1 : 0); i++) {   // v3.10: strook = één extra tegel
        if (i) p->print(',');
        const char* nm = (inFx(i)) ? fx.name : pixel_nicknames[i];
        p->print('"');
        for (int j = 0; j < 32 && nm[j] != '\0'; j++) {   // veilig voor JS én HTML
          char c = nm[j];
          if      (c == '\"') p->print(F("\\\""));
          else if (c == '\\') p->print(F("\\\\"));
          else if (c == '<')  p->print(F("&lt;"));
          else if (c == '&')  p->print(F("&amp;"));
          else                p->print(c);
        }
        p->print('"');
      }
      p->print(F("],md:\""));          // v3.8a: modus per pixel (0 manueel, 1 MOV1, 2 MOV2, 3 nachtlampje)
      for (int i = 0; i < pixels_num + (hasFx() ? 1 : 0); i++) p->print((char)('0' + (inFx(i) ? fxEff() : pxEff(i))));
      p->print(F("\",cl:["));          // v3.8a: eigen kleur per pixel ("" = kamerkleur)
      for (int i = 0; i < pixels_num + (hasFx() ? 1 : 0); i++) {
        if (i) p->print(',');
        if (inFx(i) && fx.col_en) p->printf("\"#%02x%02x%02x\"", fx.r, fx.g, fx.b);   // v3.8b
        else if (!inFx(i) && px_col_en[i]) p->printf("\"#%02x%02x%02x\"", px_col[i][0], px_col[i][1], px_col[i][2]);
        else p->print(F("\"\""));
      }
      { char bt[96]; dnBronText(bt, sizeof(bt));   // v3.24: bron dag/nacht in de voet
        p->print(F("],dn:\""));
        p->print(lampNight() ? "nacht" : "dag"); p->print(F(" · ")); printEsc(p, bt);
        p->print(F("\",adc:\"")); }   // v3.5.2: bijnaam Generic ADC ("" = niet in gebruik)
      if (adc_enabled) printEsc(p, adc_name[0] ? adc_name : "Generic ADC");
      p->print(F("\"};</script>"));
      p->print(FPSTR(LANDING_SCRIPT));
      request->send(p);
    });

    // v3.1: de vroegere statuspagina (technisch) staat nu op /advanced
    server.on("/advanced", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_ADVANCED);  // v3.3
    // v2.5: AsyncResponseStream — geen html.reserve(12000) meer op de heap
    AsyncResponseStream *p = request->beginResponseStream("text/html; charset=utf-8");

    // v2.12: actuele neo-kleur als hex string voor dot-cirkels
    char nh[8];
    snprintf(nh, sizeof(nh), "#%02x%02x%02x", neo_r, neo_g, neo_b);

    p->print(F("<!DOCTYPE html><html><head>"
      "<meta charset=\"utf-8\">"
      "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
      "<title>"));
    printEsc(p, room_id);
    p->print(F(" - Status</title>"
      "<style>"
      "body{font-family:Arial,sans-serif;background:#fff;margin:0;padding:0;}"
      ".header{display:flex;background:#ffcc00;color:#000;padding:10px 15px;font-size:18px;font-weight:bold;align-items:center;}"
      ".header-left{flex:1;}.header-right{flex:1;text-align:right;font-size:15px;}"
      ".container{display:flex;min-height:calc(100vh - 60px);}"
      ".sidebar{width:80px;padding:10px 5px;background:#fff;border-right:3px solid #c00;box-sizing:border-box;flex-shrink:0;}"
      ".sidebar a{display:block;background:#369;color:#fff;padding:8px;margin:8px auto;text-decoration:none;font-weight:bold;font-size:12px;border-radius:6px;text-align:center;width:60px;}"
      ".sidebar a:hover{background:#036;}.sidebar a.active{background:#c00;}"
      ".main{flex:1;padding:15px;overflow-y:auto;}"
      ".group-title{font-size:17px;font-style:italic;font-weight:bold;color:#369;margin:20px 0 8px 0;}"
      "table{width:100%;border-collapse:collapse;margin-bottom:15px;}"
      "td.label{color:#369;font-size:13px;padding:8px 5px;width:30%;border-bottom:1px solid #ddd;vertical-align:middle;}"
      "td.value{background:#e6f0ff;font-size:13px;padding:8px 5px;width:100px;border-bottom:1px solid #ddd;text-align:center;vertical-align:middle;}"
      "td.control{font-size:13px;padding:8px 5px;border-bottom:1px solid #ddd;text-align:right;vertical-align:middle;}"
      ".slider{width:150px;height:28px;}"
      "table.mt th{color:#369;font-size:12px;text-align:left;padding:6px 5px;border-bottom:2px solid #369;}"   // v3.16
      "table.mt td{font-size:13px;padding:7px 5px;border-bottom:1px solid #ddd;vertical-align:middle;}"
      "table.mt td:nth-child(2),table.mt td:nth-child(3),table.mt td:nth-child(4){background:#e6f0ff;text-align:center;white-space:nowrap;}"
      "table.mt td:first-child{color:#369;}table.mt tr.mreg td{font-weight:bold;}table.mt small{color:#666;font-weight:normal;}"
      ".dot{display:inline-block;width:14px;height:14px;border-radius:50%;vertical-align:middle;}"
      ".switch{position:relative;display:inline-block;width:50px;height:28px;vertical-align:middle;}"
      ".switch input{opacity:0;width:0;height:0;}"
      ".slider-switch{position:absolute;cursor:pointer;top:0;left:0;right:0;bottom:0;background:#ccc;transition:.4s;border-radius:28px;}"
      ".slider-switch:before{position:absolute;content:\"\";height:20px;width:20px;left:4px;bottom:4px;background:#fff;transition:.4s;border-radius:50%;}"
      "input:checked + .slider-switch{background:#369;}"
      "input:checked + .slider-switch:before{transform:translateX(22px);}"
      "@media(max-width:600px){"
      ".container{flex-direction:column;}"
      ".sidebar{width:100%;border-right:none;border-bottom:3px solid #c00;padding:10px 0;display:flex;justify-content:center;}"
      ".sidebar a{width:80px;margin:0 5px;}"
      ".main{padding:10px;}"
      ".group-title{font-size:16px;margin:15px 0 6px 0;}"
      "td.label{font-size:12px;padding:6px 4px;width:40%;}"
      "td.value{font-size:12px;padding:6px 4px;width:auto;}"
      "td.control{padding:6px 4px;}"
      ".slider{width:100%;max-width:200px;}"
      "}"
      "</style></head><body>"
      "<div class=\"header\">"
      "<div class=\"header-left\">"));
    p->print(room_id);
    p->print(F("<span style=\"font-size:12px;font-weight:normal;opacity:.75\"> &middot; ROOM " ROOM_VERSION "</span></div><div class=\"header-right\">"));
    p->print(uptime_sec);
    p->print(F(" s"));   // v3.13: datum/tijd vult de browser in (updateClock)
    p->print(F("</div></div>"
      "<div class=\"container\">"
      "<div class=\"sidebar\" style=\"flex-wrap:wrap\">"
      "<a href=\"/\" title=\"Start\" style=\"width:36px\">&#127968;</a>"
      "<a href=\"/advanced\" class=\"active\">Status</a>"
            "<a href=\"/update\">OTA</a>"
      "<a href=\"/json\">JSON</a>"
      "<a href=\"/settings\">Settings</a>"
      "</div>"
      "<div class=\"main\">"
      "<div class=\"group-title\">VERWARMING EN VENTILATIE</div>"
      "<table>"
      "<tr><td class=\"label\">Room temp</td><td class=\"value\">"));
    // v3.5: "—" zonder geldige temperatuur; bron en melding erbij
    if (room_temp_ok) p->printf("%.1f &deg;C", room_temp); else p->print(F("&mdash;"));
    // v3.16: bron en melding; alle sensoren afzonderlijk in het blok METINGEN
    if (room_temp_src[0]) p->printf("<br><small>bron %s</small>", room_temp_src);
    if (temp_melding[0]) p->printf("<br><small style=\"color:%s;font-weight:bold;\">%s</small>",
      room_temp_ok ? "#c60" : "#c00", temp_melding);
    p->print(F("</td><td class=\"control\"></td></tr>"));
    p->print(F("<tr><td class=\"label\">Heating setpoint</td><td class=\"value\">"));
    p->printf("%d &deg;C", heating_setpoint);
    p->printf("</td><td class=\"control\"><form action=\"/set_setpoint\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\"><input type=\"range\" class=\"slider\" name=\"setpoint\" min=\"%d\" max=\"30\" value=\"%d\" onchange=\"submitAjax(this.form);\"></form></td></tr>", sp_min, heating_setpoint);
    // v3.8: effectief setpoint, hysterese, condensbeveiliging
    p->printf("<tr><td class=\"label\">Effectief setpoint</td><td class=\"value\">%.1f &deg;C%s</td><td class=\"control\"></td></tr>",
      eff_setpoint, dew_raises ? " <small>(tegen condensatie)</small>" : "");
    p->printf("<tr><td class=\"label\">Hysterese</td><td class=\"value\">&plusmn;%.1f &deg;C</td><td class=\"control\"></td></tr>", heat_hyst / 2.0f);
    p->printf("<tr><td class=\"label\">Condensbeveiliging</td><td class=\"value\">%s</td><td class=\"control\"></td></tr>",
      dew_prot_en ? (humi_ok ? "aan" : "aan (geen vochtmeting)") : "uit");
    p->print(F("<tr><td class=\"label\">Verwarming aan</td><td class=\"value\">"));
    // v2.12: dot — oranje als verwarming actief
    p->printf("<span class='dot' style='background:%s'></span>", heating_on ? "#e05c00" : "#bbb");
    p->print(F("</td><td class=\"control\"></td></tr>"));
    p->print(F("<tr><td class=\"label\">Ventilatie snelheid %</td><td class=\"value\">"));
    p->printf("%d %%", vent_percent);
    // v2.21: CO2 dot — lichtblauw als CO2 stuurt, grijs als slider bepaalt
    p->printf("<span class='dot' style='background:%s;margin-left:5px' title='CO2'>",
      (co2_enabled && co2 > 0) ? "#3aafe0" : "#bbb");
    p->print(F("</span>"));
    p->printf("</td><td class=\"control\"><form action=\"/set_vent\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\"><input type=\"range\" class=\"slider\" name=\"vent\" min=\"0\" max=\"100\" value=\"%d\" onchange=\"submitAjax(this.form);\"></form></td></tr>", vent_percent);
    p->print(F("<tr><td class=\"label\">Thuis</td><td class=\"value\">"));
    // v2.12: dot — groen als thuis
    p->printf("<span class='dot' style='background:%s'></span>", home_mode ? "#2a9d2a" : "#bbb");
    p->printf("</td><td class=\"control\"><form action=\"/toggle_home\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\"><label class=\"switch\"><input type=\"checkbox\" %s onchange=\"submitAjax(this.form);\"><span class=\"slider-switch\"></span></label></form></td></tr>",
      home_mode ? "checked" : "");
    if (tstat_enabled) {
      p->print(F("<tr><td class=\"label\">Hardware thermostaat</td><td class=\"value\">"));
      // v2.12: dot — groen als AAN
      p->printf("<span class='dot' style='background:%s'></span>", tstat_on ? "#2a9d2a" : "#bbb");
      p->print(F("</td><td class=\"control\"></td></tr>"));
    }
    p->print(F("</table>"));
    p->print(F("<div class=\"group-title\">VERLICHTING</div>"
      "<table>"));
    // v2.16: Licht-aan tijd slider (0-30 min + 5s overtime)
    p->print(F("<tr><td class=\"label\">Licht tijd (min)</td><td class=\"value\">"));
    p->printf("%d min", light_on_min);
    p->printf("</td><td class=\"control\"><form action=\"/set_light_on_min\" method=\"get\" "
      "onsubmit=\"event.preventDefault();submitAjax(this);\">"
      "<input type=\"range\" class=\"slider\" name=\"mins\" min=\"0\" max=\"30\" value=\"%d\" "
      "onchange=\"submitAjax(this.form);\"></form></td></tr>", light_on_min);
    // NeoPixel kleurkiezer — hex string via printf
    p->print(F("<tr><td class=\"label\">NeoPixel Kleur</td><td class=\"value\" id=\"rgb_val\">"));
    p->printf("%d, %d, %d", (int)neo_r, (int)neo_g, (int)neo_b);
    p->printf("</td><td class=\"control\"><input type=\"color\" id=\"colorPicker\" value=\"#%02x%02x%02x\""
      " onchange=\"setNeoColor(this.value)\" style=\"width:48px;height:34px;border:none;cursor:pointer;padding:2px;\"></td></tr>",
      neo_r, neo_g, neo_b);
    p->print(F("<tr><td class=\"label\">Bed modus</td><td class=\"value\">"));
    // v2.12: dot — paars als bed-modus actief
    p->printf("<span class='dot' style='background:%s'></span>", bed ? "#7b2fbe" : "#bbb");
    p->printf("</td><td class=\"control\"><form action=\"/toggle_bed\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\"><label class=\"switch\"><input type=\"checkbox\" %s onchange=\"submitAjax(this.form);\"><span class=\"slider-switch\"></span></label></form></td></tr>",
      bed ? "checked" : "");
    p->print(F("<tr><td class=\"label\">Dim snelheid (s)</td><td class=\"value\">"));
    p->print(fade_duration);
    p->printf("</td><td class=\"control\"><form action=\"/set_fade_duration\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\"><input type=\"range\" class=\"slider\" name=\"duration\" min=\"1\" max=\"10\" value=\"%d\" onchange=\"submitAjax(this.form);\"></form></td></tr>",
      fade_duration);

    float w_tot = 0, w_max = 0;   // v3.18
    // Dynamische pixels loop — v2.7: char[] i.p.v. String label/action (geen heap-alloc per pixel)
    for (int i = 0; i < pixels_num + (hasFx() ? 1 : 0); i++) {   // v3.10: strook = één extra rij
      bool isfx = inFx(i);
      char label[48];
      if (isfx) snprintf(label, sizeof(label), "%s", fx.name);
      else if (pixel_nicknames[i][0] == '\0') snprintf(label, sizeof(label), "Pixel %d", i);
      else snprintf(label, sizeof(label), "%s", pixel_nicknames[i]);
      uint8_t em = isfx ? fxEff() : pxEff(i);
      bool eo = isfx ? (em == PXM_NIGHT ? fx_ovr : px_ovr[FXI]) : px_ovr[i];
      char mtxt[64];
      if (isfx) snprintf(mtxt, sizeof(mtxt), "strook %u px &middot; %s &middot; %s", fx.len, pxModeName(em), fxEffName(fx.eff));
      else snprintf(mtxt, sizeof(mtxt), "%s", pxModeName(em));
      const char* val  = pixel_on[i] ? "On" : "Off";
      const char* chkd = pixel_on[i] ? "checked" : "";
      char action[40];
      if (em != PXM_MAN)   // v3.8a: schakelaar = altijd aan / handmatig
        snprintf(action, sizeof(action), "/toggle_pixel_mode?idx=%d", i);
      else
        snprintf(action, sizeof(action), "/toggle_pixel?idx=%d", i);
      // v2.12: dot met neo-kleur als pixel aan, grijs als uit
      char dotSpan[64];
      char pxh[8]; { uint8_t cr, cg, cb; pxRGB(i, cr, cg, cb);
        if (isfx) { cr = fx.col_en ? fx.r : neo_r; cg = fx.col_en ? fx.g : neo_g; cb = fx.col_en ? fx.b : neo_b; }
        snprintf(pxh, sizeof(pxh), "#%02x%02x%02x", cr, cg, cb); }   // v3.8a, v3.8b
      snprintf(dotSpan, sizeof(dotSpan), "<span class='dot' style='background:%s'></span>",
               pixel_on[i] ? pxh : "#bbb");
      char wtxt[80] = "";   // v3.18: vermogen nu
      if (pxWattMax(i) > 0) { float wn = pxWattNow(i); w_tot += wn; w_max += pxWattMax(i);
        snprintf(wtxt, sizeof(wtxt), "<br><small id=\"pw%d\">%.1f W &middot; %.2f kWh</small>", i, wn, kwh_wh[kwhSlot(i)] / 1000.0f); }
      p->printf("<tr data-px=\"%d\" data-c=\"%s\" data-m=\"%s\"><td class=\"label\">%s <small style=\"font-weight:normal;color:#888\">(%s)</small>",
        i, pxh, (em == PXM_MOV1 || em == PXM_MOV2) ? "1" : "0", label, mtxt);
      if (!isfx) plugStatusHtml(p, i);   // v3.26
      p->printf("</td><td class=\"value\">%s%s</td>"
        "<td class=\"control\"><form action=\"%s\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\"><label class=\"switch\">"
        "<input type=\"checkbox\" %s onchange=\"submitAjax(this.form);\"><span class=\"slider-switch\"></span></label></form></td></tr>",
        dotSpan, wtxt, action,
        (em == PXM_MOV1 || em == PXM_MOV2) ? (eo ? "checked" : "") : chkd);   // v3.11: nachtlampje/manueel = echte stand
      if (isfx) {   // v3.11: live strookinstellingen onder de strookrij (aantal en naam: /settings)
        p->print(F("<tr><td colspan=\"3\" style=\"padding:6px 10px 12px 24px;font-size:13px;\"><form id=\"fxa\" onsubmit=\"return fxApply(this);\">"
          "Modus <select name=\"fx_mode\">"));
        for (uint8_t m = 0; m <= 3; m++) p->printf("<option value=\"%u\"%s>%s</option>", m, fx.mode == m ? " selected" : "", pxModeName(m));
        p->print(F("</select> Effect <select name=\"fx_eff\">"));
        for (uint8_t e = 0; e <= 5; e++) p->printf("<option value=\"%u\"%s>%s</option>", e, fx.eff == e ? " selected" : "", fxEffName(e));
        p->printf("</select><br><label><input type=\"checkbox\" name=\"fx_col_en\"%s> eigen kleur</label> "
          "<input type=\"color\" name=\"fx_col\" value=\"#%02x%02x%02x\" style=\"width:40px;padding:0;vertical-align:middle;\"> "
          "Snelheid <input type=\"number\" name=\"fx_speed\" min=\"2\" max=\"60\" value=\"%u\" style=\"width:52px;\"> s "
          "Helderheid <input type=\"number\" name=\"fx_bri\" min=\"5\" max=\"100\" value=\"%u\" style=\"width:52px;\"> %% "
          "Max. stroom <input type=\"number\" name=\"fx_maxa\" min=\"1\" max=\"20\" value=\"%u\" style=\"width:46px;\"> A "
          "<button type=\"submit\">Toepassen</button> <span id=\"fxok\" style=\"color:#080;font-weight:bold;\"></span>"
          "</form></td></tr>",
          fx.col_en ? " checked" : "", fx.r, fx.g, fx.b, fx.speed, fx.bri, fx.maxA);
      }
    }

    if (w_max > 0)   // v3.18: totaal (enkel lampen met een ingevuld vermogen); vernieuwt bij herladen
      p->printf("<tr><td class=\"label\"><b>Vermogen nu</b></td><td class=\"value\"><b id=\"pwt\">%.1f W</b></td>"
        "<td class=\"control\" style=\"font-size:12px;\">van max. %.0f W</td></tr>", w_tot, w_max);
    if (w_max > 0) {   // v3.20: kWh-teller met datum van de laatste reset en knop "Op 0"
      char since[24] = "onbekend";
      if (kwh_reset_t > 0) { time_t tt = (time_t)kwh_reset_t; struct tm tmv; gmtime_r(&tt, &tmv);
        snprintf(since, sizeof(since), "%d/%d/%d", tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900); }
      p->printf("<tr><td class=\"label\"><b>Verbruik</b></td><td class=\"value\"><b id=\"kwht\">%.2f kWh</b></td>"
        "<td class=\"control\" style=\"font-size:12px;\">sinds %s <button type=\"button\" onclick=\"kwhReset()\" style=\"margin-left:6px;\">Op 0</button></td></tr>",
        kwhTotal(), since);
    }
    p->print(F("</table>"));

    // v3.16: METINGEN — één tabel, vaste kolommen Temp · Vocht · CO2 · Status (zoals VAKANTIEHUIZEN v1.18b).
    // Live verversen via id's (m_…) en data-k (DS18B20), niet via labeltekst. Status vernieuwt bij herladen.
    p->print(F("<div class=\"group-title\">METINGEN</div>"
      "<table class=\"mt\"><tr><th>Sensor</th><th>Temp</th><th>Vocht</th><th>CO&#8322;</th><th>Status</th></tr>"));
    {
      char b1[16], b2[16], b3[16];
      auto tC = [](char* b, float v) { if (tempValid(v)) snprintf(b, 16, "%.1f &deg;C", v); else strcpy(b, "&mdash;"); return b; };
      // ▶ Regeling: wat de verwarming en de ventilatie gebruiken
      if (humi_ok) snprintf(b2, 16, "%.0f %%", humi); else strcpy(b2, "&mdash;");
      if (co2_enabled && co2 > 0) snprintf(b3, 16, "%d ppm", co2); else strcpy(b3, "&mdash;");
      p->printf("<tr class=\"mreg\"><td>&#9654; Regeling</td><td id=\"m_rt\">%s</td><td id=\"m_rh\">%s</td><td id=\"m_rc\">%s</td>"
        "<td><small>temp: %s &middot; vocht: %s</small></td></tr>",
        room_temp_ok ? (snprintf(b1, 16, "%.1f &deg;C", room_temp), b1) : "&mdash;", b2, b3,
        room_temp_src[0] ? room_temp_src : "geen (vorstbeveiliging)", humi_src[0] ? humi_src : "geen");
      // DHT22
      bool dok = tempValid(temp_dht);
      if (dok) snprintf(b2, 16, "%.0f %%", dht_h_last); else strcpy(b2, "&mdash;");
      p->printf("<tr><td>DHT22</td><td id=\"m_dt\">%s</td><td>%s</td><td></td><td><small>%s fouten op rij %u &middot; laatste goede meting %s</small></td></tr>",
        tC(b1, temp_dht), b2, dok ? "" : "<b style=\"color:#c00\">geen geldige meting</b> &middot;", (unsigned)dht_err_run,
        dht_last_ok_ms ? (String((millis() - dht_last_ok_ms) / 1000) + " s geleden").c_str() : "nooit");
      // SCD41
      if (co2_enabled) {
        bool sok = scd_ok && tempValid(scd_temp) && scd_temp != 0.0f;
        if (sok) snprintf(b2, 16, "%d %%", scd_humi); else strcpy(b2, "&mdash;");
        if (co2 > 0) snprintf(b3, 16, "%d ppm", co2); else strcpy(b3, "&mdash;");
        p->printf("<tr><td>SCD41</td><td id=\"m_st\">%s</td><td id=\"m_sh\">%s</td><td id=\"m_sc\">%s</td><td><small>%s</small></td></tr>",
          sok ? tC(b1, scd_temp) : "&mdash;", b2, b3,
          sok ? "CO&#8322;; reserve voor temperatuur en vocht" : "<b style=\"color:#c00\">geen geldige meting</b>");
      }
      // DS18B20's: kamer = f, meetpunten = ah..ao (v3.22: via dsJsonKey)
      for (int i = 0; i < ds_count; i++) {
        bool ok = dsValid(i);
        p->print(F("<tr><td>"));
        printEsc(p, ds_nicknames[i]);
        p->printf("</td><td data-k=\"%s\">%s</td><td></td><td></td><td><small>DS18B20 %d &middot; %s &middot; fouten op rij %u, totaal %u</small></td></tr>",
          dsJsonKey(i), ok ? tC(b1, temp_ds_arr[i]) : "<b style=\"color:#c00\">ontbreekt</b>",
          i + 1, i == ds_primary ? "<b>kamer</b>" : "meetpunt", ds_err_run[i], (unsigned)ds_err_total[i]);
      }
      if (ds_count == 0) p->print(F("<tr><td>DS18B20</td><td><b style=\"color:#c00\">geen gevonden</b></td><td></td><td></td><td></td></tr>"));
      // Dauwpunt + alarm
      p->printf("<tr><td>Dauwpunt</td><td id=\"m_dw\">%.1f &deg;C</td><td></td><td></td><td id=\"m_dws\">"
        "<span class='dot' style='background:%s'></span> <small>%s</small></td></tr></table>",
        dew, dew_alert ? "#c00" : "#bbb", dew_alert ? "alarm" : "geen alarm");
    }

    // v3.16: LICHT EN BEWEGING — LDR, MOV1/MOV2 (stip + triggers per minuut), algemene ingang
    p->print(F("<div class=\"group-title\">LICHT EN BEWEGING</div>"
      "<table>"
      "<tr><td class=\"label\">LDR (licht=100)</td><td class=\"value\">"));
    p->print(light_ldr);
    p->print(F("</td><td class=\"control\"></td></tr>"));
    p->printf("<tr><td class=\"label\">MOV1</td><td class=\"value\"><span class='dot' style='background:%s'></span> %u /min</td><td class=\"control\"></td></tr>",
      mov1_triggers > 0 ? "#c00" : "#bbb", (unsigned)mov1_triggers);
    if (mov2_enabled)
      p->printf("<tr><td class=\"label\">MOV2</td><td class=\"value\"><span class='dot' style='background:%s'></span> %u /min</td><td class=\"control\"></td></tr>",
        mov2_triggers > 0 ? "#c00" : "#bbb", (unsigned)mov2_triggers);
    if (adc_enabled) {   // v3.5.2: Generic ADC op GP3
      p->print(F("<tr><td class=\"label\">"));
      printEsc(p, adc_name[0] ? adc_name : "Generic ADC");
      p->print(F(" (GP3)</td><td class=\"value\">"));
      if (isnan(adc_volt)) p->print(F("&mdash;")); else p->printf("%.2f V", adc_volt);
      p->print(F("</td><td class=\"control\"></td></tr>"));
    }
    p->print(F("</table>"));
    p->print(F("<div class=\"group-title\">CONTROLLER</div>"
      "<table>"
      "<tr><td class=\"label\">WiFi RSSI</td><td class=\"value\">"));
    {
      int rssi = (int)WiFi.RSSI();
      p->printf("%d dBm", rssi);
      // v2.8: oranje < -75 dBm, rood < -85 dBm
      p->print(sensorWarn(rssi < SENSOR_RSSI_WARN, rssi < SENSOR_RSSI_CRIT));
    }
    p->print(F("</td><td class=\"control\"></td></tr>"
      "<tr><td class=\"label\">WiFi kwaliteit</td><td class=\"value\">"));
    p->printf("%d %%", constrain(2 * (WiFi.RSSI() + 100), 0, 100));
    p->print(F("</td><td class=\"control\"></td></tr>"));
    if (WiFi.status() == WL_CONNECTED) {   // v3.13: DNS-servers die de controller nu echt gebruikt
      p->printf("<tr><td class=\"label\">DNS</td><td class=\"value\">%s &middot; %s</td><td class=\"control\" style=\"font-size:12px;\">%s</td></tr>",
                WiFi.dnsIP(0).toString().c_str(), WiFi.dnsIP(1).toString().c_str(), static_ip_used ? "vast IP" : "DHCP");
    }
    p->print(F("<tr><td class=\"label\">Free heap</td><td class=\"value\" id=\"heap-pct\">"));
    p->printf("%d %%", (ESP.getFreeHeap() * 100) / ESP.getHeapSize());
    {
      uint32_t lb = ESP.getMaxAllocHeap();
      const char* col = lb > 35000 ? "#0a0" : lb > 25000 ? "#f80" : "#c00";
      p->printf("</td><td class=\"control\" id=\"heap-lb\" style=\"font-size:12px;\">largest: <b style='color:%s'>%u KB</b></td></tr>",
        col, lb / 1024);
    }
    p->print(F("</table>"
      "<div style=\"text-align:center;margin:10px 0;\">"
      "<button class=\"button\" onclick=\"updateValues()\">Refresh</button>"
      "</div>"
      "<div id=\"status\" style=\"text-align:center;margin:8px 0;font-weight:bold;color:#369;\"></div>"
      "</div></div>"));

    // v2.5: JavaScript met bijgewerkte JSON-keys (schema §4.2)
    // Key-mapping: a=uptime, b=heating_on, c=setpoint, d=tstat, e=temp_dht, f=temp_ds,
    //   g=vent%, h=humi, i=dew, j=dew_alert, k=co2, m=ldr,   (v3.5.2: l en n weg)
    //   o=night, p=bed, q=neo_r, r=neo_g, s=neo_b, t=pixel_on_str, u=pixel_mode_str,
    //   v=home_mode, w=mov1_trig, x=mov2_trig, y=mov1_light, z=mov2_light,
    //   ac=rssi, ad=free_heap%, ae=largest_block_KB, af=min_free_KB, ar=Generic ADC V (v3.5.2: aa/ab weg)
    // v2.8: sw() helper voor sensor health indicators (loopt in browser — nul ESP32-impact)
    p->print(F("<script>"
      // v2.16: timer fix — onafhankelijke klok, losgekoppeld van JSON-fetch
      "var lastUptime=0;"
      "var lastNh='#bbb';"
      "function updateClock(){"
        "var h=document.querySelector('.header-right');"
        "if(!h)return;"
        "var n=new Date();"
        "h.innerHTML=lastUptime+' s &nbsp;&nbsp;'+n.toLocaleDateString('nl-BE')+' '+n.toLocaleTimeString('nl-BE');}"
      "function dot(v,col){return '<span class=\"dot\" style=\"background:'+(v?(col||'#2a9d2a'):'#bbb')+'\"></span>';}"
      // v2.8: sw(fault, critical) — geeft ⚠ span terug, '' als geen fout
      "function sw(f,c){"
        "return f?\"<span style='color:\"+(c?'#c00':'#f80')+\";font-size:13px;margin-left:4px' "
        "title='\"+(c?'Abnormale':'Verdachte')+\" waarde'>&#9888;</span>\":'';}"
      "function updateValues(){"
      "fetch('/json?'+Date.now(),{cache:'no-store'}).then(r=>r.json()).then(data=>{"
      // v2.12: neo-hex berekenen voor dot-cirkels van pixels en MOV-lampen
      "var toHex=v=>('0'+Math.round(v).toString(16)).slice(-2);"
      "lastNh='#'+toHex(data.q)+toHex(data.r)+toHex(data.s);"
      "var nh=lastNh;"
      "document.querySelectorAll('td.value').forEach(td=>{"
      "const l=td.previousElementSibling;if(!l)return;"
      "const lbl=l.textContent.trim();"
      // v3.8a: pixelrijen herkend aan data-px (niet aan de naam); kleur uit data-c
      "const row=td.parentElement;"
      "if(row&&row.dataset&&row.dataset.px!==undefined){"
        "const pstr=(data.t||'').replace('P=','');"
        "const sp=td.querySelector('.dot');if(sp)sp.style.background=pstr.charAt(+row.dataset.px)==='1'?row.dataset.c:'#bbb';"
        "const cb=row.querySelector('td.control input');"   // v3.11: beweging = altijd aan (u), anders echte stand (t)
        "if(cb){const s=row.dataset.m==='1'?(data.u||''):pstr;cb.checked=s.charAt(+row.dataset.px)==='1';}return;}"
      // v3.5: e/f kunnen null zijn; kamertemperatuur = DS, anders DHT, anders SCD41 (al)
      "if(lbl.includes('Room temp')){"
        "var ok=function(v){return v!==null&&v!==undefined&&v>=-10&&v<=40;};"
        "var fx=function(v){return ok(v)?v.toFixed(1):'\u2014';};"
        "var rt=ok(data.f)?data.f:ok(data.e)?data.e:(ok(data.al)&&data.al!=0)?data.al:null;"
        "var src=ok(data.f)?'DS18B20':ok(data.e)?'DHT22':rt!==null?'SCD41':'';"
        "var mel=ok(data.f)?'':ok(data.e)?'DS18B20 defect - DHT22 gebruikt':rt!==null?'DS18B20 en DHT22 defect - SCD41 gebruikt':(data.a<180?'Wacht op eerste meting':'Geen geldige temperatuur - vorstbeveiliging');"
        "td.innerHTML=(rt!==null?rt.toFixed(1)+' \u00b0C':'\u2014')+(src?'<br><small>bron '+src+'</small>':'')"
        "+(mel?'<br><small style=\"color:'+(rt!==null?'#c60':'#c00')+';font-weight:bold;\">'+mel+'</small>':'');}"
      "else if(lbl.includes('Heating setpoint')) td.textContent=data.c+' \u00b0C';"
      "else if(lbl.includes('Effectief setpoint')) td.innerHTML=(data.ak!==undefined?data.ak.toFixed(1):'\u2014')+' \u00b0C'+(data.ak>data.c+0.05?' <small>(tegen condensatie)</small>':'');"
      "else if(lbl.includes('Ventilatie snelheid')){"
        "td.innerHTML=data.g+' %'+(data.k>0?\"<span class='dot' style='background:#3aafe0;margin-left:5px'></span>\":\"<span class='dot' style='background:#bbb;margin-left:5px'></span>\");"
        "var sl=document.querySelector('input[name=vent]');"
        "if(sl&&sl!==document.activeElement) sl.value=data.g;}"
      "else if(lbl.includes('Hardware thermostaat')) td.innerHTML=dot(data.d,'#2a9d2a');"
      "else if(lbl.includes('Verwarming aan')) td.innerHTML=dot(data.b,'#e05c00');"
      "else if(lbl.includes('LDR')) td.textContent=data.m;"
      "else if(lbl.includes('NeoPixel Kleur')){"
        "td.textContent=data.q+', '+data.r+', '+data.s;"
        "var cp=document.getElementById('colorPicker');"
        "if(cp) cp.value='#'+toHex(data.q)+toHex(data.r)+toHex(data.s);}"
      "else if(lbl==='Bed modus') td.innerHTML=dot(data.p,'#7b2fbe');"
      "else if(lbl==='Thuis') td.innerHTML=dot(data.v,'#2a9d2a');"
      // v2.16: nieuwe dot-handlers — sp.style.background (geen innerHTML, geen quote issues)
      "else if(lbl==='MOV1') td.innerHTML=dot(data.w>0,'#c00')+' '+data.w+' /min';"   // v3.16: stip + triggers
      "else if(lbl==='MOV2') td.innerHTML=dot(data.x>0,'#c00')+' '+data.x+' /min';"
      // v2.19: Dim snelheid + Licht tijd — slider DOM-waarde lezen (geen JSON key)
      "else if(lbl.includes('Dim snelheid')){var sl=document.querySelector('input[name=duration]');if(sl)td.textContent=sl.value+' s';}"
      "else if(lbl.includes('Licht tijd')){var sl=document.querySelector('input[name=mins]');if(sl)td.textContent=sl.value+' min';}"
      "else if(lbl.includes('(GP3)')) td.textContent=(data.ar===null||data.ar===undefined)?'\u2014':data.ar.toFixed(2)+' V';"
      "else if(lbl.includes('WiFi RSSI')) td.innerHTML=data.ac+' dBm'"
        "+sw(data.ac<-75,data.ac<-85);"
      "else if(lbl.includes('WiFi kwaliteit')) td.innerHTML=Math.min(100,Math.max(0,2*(data.ac+100)))+' %'"
        "+sw(data.ac<-75,data.ac<-85);"
      "else if(lbl.includes('Free heap')){"
        "td.textContent=data.ad+' %';"
        "var lbKB=data.ae||0;"
        "var col=lbKB>50?'#0a0':lbKB>35?'#f80':'#c00';"
        "var detail=document.getElementById('heap-lb');"
        "if(detail) detail.innerHTML='largest: <b style=\"color:'+col+'\">'+lbKB+' KB</b>';}"
      // v2.12: pixel-cirkels met neo-kleur

      "});"
      // v3.16: METINGEN (id's en data-k)
      "var ok=function(v){return v!==null&&v!==undefined&&v>=-10&&v<=40;};"
      "var tc=function(v){return ok(v)?v.toFixed(1)+' \u00b0C':'\u2014';};"
      "var mt=function(id,v){var e=document.getElementById(id);if(e)e.innerHTML=v;};"
      "var rt=ok(data.f)?data.f:ok(data.e)?data.e:(ok(data.al)&&data.al!=0)?data.al:null;"
      "mt('m_rt',rt!==null?rt.toFixed(1)+' \u00b0C':'\u2014');"
      "mt('m_rh',data.h>0?Math.round(data.h)+' %':'\u2014');"
      "mt('m_rc',data.k>0?data.k+' ppm':'\u2014');"
      "mt('m_dt',tc(data.e));"
      "mt('m_st',(ok(data.al)&&data.al!=0)?tc(data.al):'\u2014');"
      "mt('m_sh',data.am>0?data.am+' %':'\u2014');"
      "mt('m_sc',data.k>0?data.k+' ppm':'\u2014');"
      "mt('m_dw',(data.i!==undefined?data.i.toFixed(1):'\u2014')+' \u00b0C');"
      "mt('m_dws',dot(data.j==1,'#c00')+' <small>'+(data.j==1?'alarm':'geen alarm')+'</small>');"
      "document.querySelectorAll('td[data-k]').forEach(function(c){if(!c.dataset.k)return;var v=data[c.dataset.k];"
        "c.innerHTML=(c.dataset.k=='f'?ok(v):(v!==null&&v!==undefined))?v.toFixed(1)+' \u00b0C':'<b style=\"color:#c00\">ontbreekt</b>';});"
      // v3.19: vermogen per lamp en totaal via /watt
      "if(document.getElementById('pwt'))fetch('/watt?'+Date.now(),{cache:'no-store'}).then(r=>r.text()).then(function(t){"
        "var d=t.split('|'),w=d[0].split(',');w.forEach(function(v,i){var e=document.getElementById('pw'+i);"
        "if(e&&v!==''){var q=v.split(';');e.innerHTML=q[0]+' W &middot; '+q[1]+' kWh';}});"
        "var e=document.getElementById('pwt');if(e&&d[1]!==undefined)e.textContent=d[1]+' W';"
        "var k=document.getElementById('kwht');if(k&&d[2]!==undefined)k.textContent=d[2]+' kWh';}).catch(function(){});"
      "const homeT=document.querySelector('td.control form[action=\"/toggle_home\"] input');"
      "if(homeT) homeT.checked=(data.v==1);"
      // v2.16: uptime opslaan voor updateClock(), header update zit in updateClock()
      "lastUptime=data.a;"
      "}).catch(e=>console.error(e));}"
      "function kwhReset(){if(!confirm('Teller op 0 zetten?'))return;"   // v3.20: lokale tijd van de browser
        "var t=Math.floor((Date.now()-new Date().getTimezoneOffset()*60000)/1000);"
        "fetch('/kwh_reset?t='+t).then(function(){setTimeout(function(){location.reload();},1500);});}"
      "function fxApply(f){var q=new URLSearchParams(new FormData(f)).toString();"   // v3.11: strook live
        "fetch('/set_fx?'+q,{cache:'no-store'}).then(function(r){return r.text();}).then(function(t){"
        "document.getElementById('fxok').textContent=(t=='OK'?'\u2713':t);if(t=='OK')setTimeout(function(){location.reload();},1200);});return false;}"
      "function submitAjax(form){"
      "const p=new URLSearchParams();let px=null;"
      "for(const el of form.elements){"
        "if(el.name){p.append(el.name,el.value);"
        "if(el.name==='pixel'&&el.type==='hidden') px=parseInt(el.value);"
        "if(el.name==='state') px={idx:px,state:el.value==='1'};}"
      "}"
      "const url=p.toString()?form.action+'?'+p.toString():form.action;"
      // v2.12: pixel preview via dot met lastNh (meest recente neo-kleur)
      "if(px&&px.idx!==null) document.querySelectorAll('td.value').forEach(td=>{const l=td.previousElementSibling;if(l&&l.textContent.includes('Pixel '+px.idx)) td.innerHTML=dot(px.state,lastNh);});"
      "fetch(url).then(r=>{if(r.ok){updateValues();const s=document.getElementById('status');if(s){s.textContent='\u2713';setTimeout(()=>s.textContent='',1500);}}}).catch(e=>console.error(e));}"
      // v2.16: DOMContentLoaded betrouwbaarder dan load voor inline scripts
      // updateClock elke 1s onafhankelijk van JSON-fetch
      "document.addEventListener('DOMContentLoaded',function(){"
        "updateValues();"
        "setInterval(updateValues,3000);"
        "setInterval(updateClock,1000);});"
      "function setNeoColor(hex){"
        "var r=parseInt(hex.slice(1,3),16);"
        "var g=parseInt(hex.slice(3,5),16);"
        "var b=parseInt(hex.slice(5,7),16);"
        "document.getElementById('rgb_val').textContent=r+', '+g+', '+b;"
        "fetch('/setcolor?r='+r+'&g='+g+'&b='+b);}"
      "</script></body></html>"));

    request->send(p);
  });



  // === JSON ENDPOINT ===
    server.on("/json", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_JSON);  // v3.3
    request->send(200, "application/json", getJSON());
  });

  // === CAPABILITIES ENDPOINT (v2.22) ===
  // Geeft pixel nicknames terug voor portal UI
  // Heap impact: ~100 bytes tijdens request (streaming), geen persistent memory
  server.on("/capabilities", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_CAPS);  // v3.3
    AsyncResponseStream *p = request->beginResponseStream("application/json");
    p->print(F("{\"pixels\":["));
    for (int i = 0; i < pixels_num; i++) {
      if (i > 0) p->print(',');
      p->print('"');
      // Escape quotes in nickname (JSON safety)
      for (int j = 0; pixel_nicknames[i][j] != '\0' && j < 32; j++) {
        if (pixel_nicknames[i][j] == '"') p->print("\\\"");
        else p->print(pixel_nicknames[i][j]);
      }
      p->print('"');
    }
    if (hasFx()) {   // v3.11: strooknaam op index FXI (zoals in t)
      p->print(pixels_num > 0 ? ",\"" : "\"");
      for (int j = 0; fx.name[j] != '\0'; j++) { if (fx.name[j] == '"') p->print("\\\""); else p->print(fx.name[j]); }
      p->print('"');
    }
    p->print(F("]}"));
    request->send(p);
  });


  // === OTA UPDATE PAGE ===
  server.on("/update", HTTP_GET, [](AsyncWebServerRequest *request) {
    // v2.5: AsyncResponseStream — geen html.reserve(2000) meer
    AsyncResponseStream *p = request->beginResponseStream("text/html; charset=utf-8");
    p->print(F("<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
      "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
      "<title>"));
    printEsc(p, room_id);   // v3.6.2
    p->print(F(" - OTA</title>"
      "<style>"
      "body{font-family:Arial,sans-serif;background:#fff;margin:0;padding:0;}"
      ".header{display:flex;background:#ffcc00;color:#000;padding:10px 15px;font-size:18px;font-weight:bold;}"
      ".header-left{flex:1;}.header-right{flex:1;text-align:right;font-size:15px;}"
      ".container{display:flex;min-height:calc(100vh - 60px);}"
      ".sidebar{width:80px;padding:10px 5px;background:#fff;border-right:3px solid #c00;flex-shrink:0;}"
      ".sidebar a{display:block;background:#369;color:#fff;padding:8px;margin:8px auto;text-decoration:none;font-weight:bold;font-size:12px;border-radius:6px;text-align:center;width:60px;}"
      ".sidebar a:hover{background:#036;}.sidebar a.active{background:#c00;}"
      ".main{flex:1;padding:30px;text-align:center;}"
      ".btn{background:#369;color:#fff;padding:11px 22px;border:none;border-radius:7px;cursor:pointer;font-size:15px;margin:8px;}"
      ".btn:hover{background:#036;}.btn-red{background:#c00;}.btn-red:hover{background:#900;}"
      "</style></head><body>"
      "<div class=\"header\"><div class=\"header-left\">"));
    p->print(room_id);
    p->print(F("<span style=\"font-size:12px;font-weight:normal;opacity:.75\"> &middot; ROOM " ROOM_VERSION "</span></div><div class=\"header-right\">"));
    p->print(uptime_sec);
    p->print(F(" s</div></div>"
      "<div class=\"container\">"
      "<div class=\"sidebar\" style=\"flex-wrap:wrap\">"
      "<a href=\"/\" title=\"Start\" style=\"width:36px\">&#127968;</a>"
      "<a href=\"/advanced\">Status</a>"
            "<a href=\"/update\" class=\"active\">OTA</a>"
      "<a href=\"/json\">JSON</a>"
      "<a href=\"/settings\">Settings</a>"
      "</div>"
      "<div class=\"main\">"
      "<h2 style=\"color:#369;\">OTA Firmware Update</h2>"));
    // v3.6.1: upload met voortgangsbalk en automatisch "terug online" (zoals Vakantiehuizen v1.13)
    p->printf("<p style=\"font-size:13px;color:#555;\">Nu actief: <b>ROOM %s</b> &middot; uptime %lu s</p>"
      "<input type=\"file\" id=\"otaf\" accept=\".bin\"><br><br>"
      "<button class=\"btn\" type=\"button\" id=\"otab\" onclick=\"otaUp()\">Upload</button>"
      "<div style=\"max-width:420px;height:18px;background:#eee;border-radius:9px;margin:14px auto 6px auto;overflow:hidden;\">"
      "<div id=\"otafill\" style=\"height:100%%;width:0;background:#369;\"></div></div>"
      "<p id=\"otamsg\" style=\"font-size:14px;\">Kies een .bin-bestand. Na een geslaagde upload herstart de controller vanzelf; "
      "deze pagina meldt wanneer hij terug is.</p>",
      ROOM_VERSION, millis() / 1000UL);
    p->print(F("<br><button class=\"btn btn-red\" onclick=\"location.href='/reboot'\">Reboot</button>"
      "<br><br><a href=\"/\">\u2190 Terug</a>"));
    p->print(F(R"JS(<script>
var OLDV=")JS" ROOM_VERSION R"JS(";
function m(t){document.getElementById('otamsg').innerHTML=t;}
function otaUp(){
  var f=document.getElementById('otaf').files[0];
  if(!f){m('Kies eerst een .bin-bestand.');return;}
  document.getElementById('otab').disabled=true;
  var fd=new FormData();fd.append('update',f,f.name);
  var x=new XMLHttpRequest();
  x.upload.onprogress=function(e){if(e.lengthComputable){var p=Math.round(e.loaded*100/e.total);
    document.getElementById('otafill').style.width=p+'%';
    m('Uploaden: <b>'+p+'%</b> ('+Math.round(e.loaded/1024)+' van '+Math.round(e.total/1024)+' KB)');}};
  x.onload=function(){
    if(x.status==200&&x.responseText.indexOf('Update succesvol')>=0){m('Upload geslaagd. Controller herstart...');wacht();}
    else{document.getElementById('otab').disabled=false;m(x.responseText.replace(/<a[^>]*>.*?<\/a>/g,''));}};
  x.onerror=function(){m('Verbinding verbroken tijdens of na de upload. Even nagaan of de controller herstart...');wacht();};
  x.open('POST','/update');x.send(fd);
}
function wacht(){
  var t0=Date.now();
  var iv=setInterval(function(){
    var s=Math.round((Date.now()-t0)/1000);
    if(s>180){clearInterval(iv);m('Na 3 minuten nog geen antwoord. Over 4G kan het langer duren: probeer straks <a href="/advanced">/advanced</a>.');return;}
    fetch('/ver?'+Date.now(),{cache:'no-store'}).then(function(r){return r.text();}).then(function(t){
      var p=t.split('|'),v=p[0],up=+p[1];
      if(up<s+15){clearInterval(iv);document.getElementById('otafill').style.width='100%';
        m('&#9989; <b>Terug online</b>: ROOM '+v+' (na '+s+' s)'+(v===OLDV?' &mdash; let op: zelfde versie als voordien':'')+'. Even geduld, naar Status...');
        setTimeout(function(){location.href='/advanced';},3000);}
      else if(s>30){clearInterval(iv);document.getElementById('otab').disabled=false;
        m('&#10060; Controller herstartte niet en draait nog ROOM '+v+': de update is niet gelukt. Probeer opnieuw.');}
      else m('Controller herstart... '+s+' s');
    }).catch(function(){m('Controller herstart... '+s+' s (nog geen antwoord)');});
  },2000);
}
</script>)JS"));
    p->print(F("</div></div></body></html>"));
    request->send(p);
  });

  // v3.19: vermogen nu per lamp en totaal, voor /advanced; v3.20: "W;kWh" per lamp, dan |W totaal|kWh totaal
  // bv. "6.0;0.12,,1.2;0.03|7.2|0.15" (leeg = geen W ingevuld)

  // v3.20: kWh-teller op 0; t = lokale tijd van de browser (s sinds 1970), voor de datum "sinds …"
  server.on("/kwh_reset", HTTP_GET, [](AsyncWebServerRequest *request) {
    long t = request->hasArg("t") ? request->arg("t").toInt() : 0;
    kwh_reset_req = t > 0 ? t : 0;
    request->send(200, "text/plain", "OK");
  });
  server.on("/watt", HTTP_GET, [](AsyncWebServerRequest *request) {
    char b[400]; int n = 0; float tot = 0;
    int nl = pixels_num + (hasFx() ? 1 : 0);
    for (int i = 0; i < nl && n < (int)sizeof(b) - 24; i++) {
      if (i) b[n++] = ',';
      if (pxWattMax(i) > 0) { float w = pxWattNow(i); tot += w; n += snprintf(b + n, sizeof(b) - n, "%.1f;%.2f", w, kwh_wh[kwhSlot(i)] / 1000.0f); }
    }
    snprintf(b + n, sizeof(b) - n, "|%.1f|%.2f", tot, kwhTotal());
    request->send(200, "text/plain", b);
  });

  // v3.6.1: "versie|uptime_s" voor de OTA-pagina
  server.on("/ver", HTTP_GET, [](AsyncWebServerRequest *request) {
    char b[32];
    snprintf(b, sizeof(b), "%s|%lu", ROOM_VERSION, millis() / 1000UL);
    request->send(200, "text/plain", b);
  });



  server.on("/update", HTTP_POST, [](AsyncWebServerRequest *request) {
    crumbW(CW_OTA);  // v3.3
    bool ok = ota_done && ota_err[0] == 0;   // v3.5.1: alleen OK als Update.end(true) gelukt is
    if (ok) {
      request->send(200, "text/html", "<h2 style='color:#0f0'>Update succesvol!</h2><p>Herstart binnen enkele seconden...</p>");
      restart_cause = CW_OTA;                // v3.5.2
      restart_at = millis() + 3000UL;        // v3.5.1: herstart vanuit loop(), antwoord komt eerst aan
    } else {
      if (ota_err[0] == 0) strlcpy(ota_err, Update.hasError() ? Update.errorString() : "upload onvolledig", sizeof(ota_err));
      if (Update.isRunning()) Update.abort(); // v3.5.1: niet "bezig" laten hangen
      strlcpy(ota_last_fail, ota_err, sizeof(ota_last_fail));
      ota_fail_count++;
      Serial.printf("[OTA] Mislukt: %s\n", ota_err);
      request->send(200, "text/html", String("<h2 style='color:#f00'>Update mislukt!</h2><p>Reden: ") + ota_err +
        "</p><p>De huidige firmware blijft draaien. Probeer opnieuw.</p><a href='/update'>Terug</a>");
    }
  }, [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
    if (!index) {
      Serial.println("\n=== OTA UPDATE GESTART ===");
      Serial.printf("Bestand: %s (%u bytes)\n", filename.c_str(), request->contentLength());
      ota_err[0] = 0;
      ota_done = false;
      ota_id_found = false; ota_id_tail_len = 0;   // v3.21
      if (Update.isRunning()) {              // v3.5.1: vorige (afgebroken) upload opruimen
        Serial.println("[OTA] Vorige onvolledige upload afgebroken");
        Update.abort();
      }
      // v3.15: enkel de gewone firmware (.ino.bin). Een VOLLEDIG/merged-bestand begint met de bootloader en kan via
      // OTA het bord onopstartbaar maken. Controle op naam en op inhoud: een firmware heeft op byte 32 de
      // app-beschrijving (magic 0xABCD5432); de bootloader en de partitietabel niet.
      String fl = filename; fl.toLowerCase();
      if (fl.indexOf("volledig") >= 0 || fl.indexOf("merged") >= 0 || fl.indexOf("bootloader") >= 0 || fl.indexOf("partitions") >= 0) {
        strlcpy(ota_err, "verkeerd bestand: kies het gewone ...ino.bin (niet VOLLEDIG, merged, bootloader of partitions)", sizeof(ota_err));
      } else if (len < 36 || !(data[0] == 0xE9 && data[32] == 0x32 && data[33] == 0x54 && data[34] == 0xCD && data[35] == 0xAB)) {
        strlcpy(ota_err, "geen firmwarebestand: kies het gewone ...ino.bin", sizeof(ota_err));
      } else if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
        Update.printError(Serial);
        snprintf(ota_err, sizeof(ota_err), "start mislukt: %s", Update.errorString());
      }
      if (ota_err[0]) Serial.printf("[OTA] Geweigerd: %s\n", ota_err);
    }
    if (ota_err[0] == 0) otaScanId(data, len);   // v3.21
    if (ota_err[0] == 0 && Update.write(data, len) != len) {
      Update.printError(Serial);
      snprintf(ota_err, sizeof(ota_err), "schrijven mislukt: %s", Update.errorString());
    }
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 1000) {
      lastPrint = millis();
      Serial.printf("Geüpload: %u/%u bytes\n", index + len, request->contentLength());
    }
    if (final && ota_err[0] == 0 && !ota_id_found) {   // v3.21: andere sketch → niet activeren
      strlcpy(ota_err, "geen ROOM-firmware (herkenningstekst ontbreekt): kies ESP32_C6_ROOM_...ino.bin", sizeof(ota_err));
      Update.abort();
      Serial.printf("[OTA] Geweigerd: %s\n", ota_err);
    }
    if (final && ota_err[0] == 0) {
      if (Update.end(true)) {
        ota_done = true;
        Serial.printf("[OTA] Klaar: %u bytes\n", (unsigned)(index + len));
      } else {
        Update.printError(Serial);
        snprintf(ota_err, sizeof(ota_err), "afronden mislukt: %s", Update.errorString());
      }
    }
  });

  // === REBOOT ===
  server.on("/reboot", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_OTHER);  // v3.3
    request->send(200, "text/html", "<h2>Rebooting ESP32...</h2>");
    restart_cause = CW_OTHER;        // v3.5.2
    restart_at = millis() + 1000UL;  // v3.5.1: herstart vanuit loop(), niet met delay() in de webserver
  });



  // Toggle voor Bed (r)
  server.on("/toggle_bed", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_OTHER);  // v3.3
    bed = !bed;
    preferences.putBool(NVS_BED_STATE, bed);  // direct opslaan
    request->send(200, "text/plain", "OK");
  });




// v2.10: N pixel-handlers → 2 universele handlers met ?idx= parameter
// Spaart (pixels_num - 2) × ~200 bytes handler-heap (bijv. 5 pixels = 3 handlers minder = ~600 bytes)
// Pad: /toggle_pixel_mode?idx=N  en  /toggle_pixel?idx=N
server.on("/toggle_pixel_mode", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_PIXEL);  // v3.3
  if (!request->hasParam("idx")) { request->send(400, "text/plain", "idx?"); return; }
  int i = constrain(request->getParam("idx")->value().toInt(), 0, pixels_num - (hasFx() ? 0 : 1));   // v3.10: + strook
  pxTap(i);   // v3.8a: gedrag volgens de modus van de pixel
  request->send(200, "text/plain", "OK");
});

server.on("/toggle_pixel", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_PIXEL);  // v3.3
  if (!request->hasParam("idx")) { request->send(400, "text/plain", "idx?"); return; }
  int i = constrain(request->getParam("idx")->value().toInt(), 0, pixels_num - (hasFx() ? 0 : 1));   // v3.10: + strook
  pxTap(i);   // v3.8a: gedrag volgens de modus van de pixel
  request->send(200, "text/plain", "OK");
});





  // === NEOPIXEL KLEURKIEZER PAGE ===
  server.on("/neopixel", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_COLOR);  // v3.3
    request->redirect("/");  // Kleurkiezer zit nu inline op statuspagina
  });

// === CAPTIVE PORTAL HANDLERS — alleen registreren in AP mode (v2.10: heap besparing) ===
if (ap_mode_active || ap_rescue) {   // v3.6: ook bij het nood-AP
  server.on("/hotspot-detect.html", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->redirect("/settings");
  });
  server.on("/generate_204", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->redirect("/settings");
  });
  server.on("/ncsi.txt", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->redirect("/settings");
  });
}

// === SETTINGS PAGE - v2.5 AsyncResponseStream ===
server.on("/config.json", HTTP_GET, [](AsyncWebServerRequest *request) { handleConfigExport(request); });       // v3.12
server.on("/config_restore", HTTP_POST, [](AsyncWebServerRequest *request) { handleConfigRestore(request); }); // v3.12
server.on("/settings", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_SETTINGS);  // v3.3
  // v2.5: AsyncResponseStream — geen html.reserve(10000) meer op de heap
  AsyncResponseStream *p = request->beginResponseStream("text/html; charset=utf-8");

  p->print(F("<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
    "<title>"));
  p->print(room_id);
  p->print(F(" - Settings</title>"
    "<style>"
    "body{font-family:Arial,sans-serif;background:#fff;margin:0;padding:0;}"
    ".header{display:flex;background:#ffcc00;color:#000;padding:10px 15px;font-size:18px;font-weight:bold;}"
    ".header-left{flex:1;}.header-right{flex:1;text-align:right;font-size:15px;}"
    ".container{display:flex;min-height:calc(100vh - 60px);}"
    ".sidebar{width:80px;padding:10px 5px;background:#fff;border-right:3px solid #c00;box-sizing:border-box;flex-shrink:0;}"
    ".sidebar a{display:block;background:#369;color:#fff;padding:8px;margin:8px auto;text-decoration:none;font-weight:bold;font-size:12px;border-radius:6px;text-align:center;width:60px;}"
    ".sidebar a:hover{background:#036;}.sidebar a.active{background:#c00;}"
    ".main{flex:1;padding:20px;overflow-y:auto;}"
    "table{width:100%;border-collapse:collapse;margin:10px 0;}"
    "td.lbl{width:38%;padding:9px 6px;font-weight:bold;color:#369;border-bottom:1px solid #eee;vertical-align:middle;}"
    "td.inp{padding:9px 6px;border-bottom:1px solid #eee;vertical-align:middle;}"
    "input[type=text],input[type=password],input[type=number],select{width:100%;padding:7px;border:1px solid #ccc;border-radius:4px;box-sizing:border-box;}"
    ".btn{background:#369;color:#fff;padding:11px 28px;border:none;border-radius:6px;font-size:15px;cursor:pointer;margin:15px 8px;}"
    ".btn:hover{background:#036;}"
    ".btn-red{background:#c00;}.btn-red:hover{background:#900;}"
    "@media(max-width:800px){.container{flex-direction:column;}.sidebar{width:100%;border-right:none;border-bottom:3px solid #c00;display:flex;justify-content:center;}.sidebar a{margin:0 3px;}}"
    "</style></head><body>"
    "<div class=\"header\">"
    "<div class=\"header-left\">"));
  p->print(room_id);
  p->print(F("<span style=\"font-size:12px;font-weight:normal;opacity:.75\"> &middot; ROOM " ROOM_VERSION "</span></div><div class=\"header-right\">Instellingen</div></div>"
    "<div class=\"container\">"
    "<div class=\"sidebar\" style=\"flex-wrap:wrap\">"
    "<a href=\"/\" title=\"Start\" style=\"width:36px\">&#127968;</a>"
    "<a href=\"/advanced\">Status</a>"
        "<a href=\"/update\">OTA</a>"
    "<a href=\"/json\">JSON</a>"
    "<a href=\"/settings\" class=\"active\">Settings</a>"
    "</div>"
    "<div class=\"main\">"
    "<form action=\"/save_settings\" method=\"post\" id=\"sf\">"
    "<table>"
    "<tr><td class=\"lbl\">MAC adres</td><td class=\"inp\"><code>"));
  p->print(mac_address);
  p->print(F("</code></td></tr>"));

  // v3.2: Diagnose (versie, uptime, herstart, geheugen, WiFi) + lage-heap meldingen (vroeger "Crashteller")
  {
    Preferences crashPrefs;
    crashPrefs.begin("crash-log", true);
    uint32_t crashCnt = crashPrefs.getUInt("count", 0);
    String crashReason = crashPrefs.getString("reason", "geen");
    crashPrefs.end();
    unsigned long up = millis() / 1000;
    bool slecht = (boot_reason == ESP_RST_PANIC || boot_reason == ESP_RST_INT_WDT || boot_reason == ESP_RST_TASK_WDT ||
                   boot_reason == ESP_RST_WDT || boot_reason == ESP_RST_BROWNOUT);
    p->print(F("<tr><td colspan=\"2\" style=\"background:#336699;color:#fff;font-weight:bold;padding:6px 8px;\">Diagnose</td></tr>"));
    p->print(F("<tr><td class=\"lbl\">Versie</td><td class=\"inp\"><b>ROOM " ROOM_VERSION "</b></td></tr>"));
    p->printf("<tr><td class=\"lbl\">Uptime</td><td class=\"inp\">%lu d %lu u %lu min</td></tr>",
      up / 86400, (up % 86400) / 3600, (up % 3600) / 60);
    p->printf("<tr><td class=\"lbl\">Laatste herstart</td><td class=\"inp\"><b style=\"color:%s\">%s</b></td></tr>",
      slecht ? "#c00" : "#0a0", resetReasonText(boot_reason));
    if (prev_step[0]) {   // v3.3
      p->printf("<tr><td class=\"lbl\">Laatste stap ervoor</td><td class=\"inp\">%s</td></tr>", prev_step);
    }
    p->printf("<tr><td class=\"lbl\">Aantal opstarts</td><td class=\"inp\">%u</td></tr>", boot_count);
    p->printf("<tr><td class=\"lbl\">Geheugen</td><td class=\"inp\">vrij %d %% &middot; grootste blok %u KB &middot; laagste ooit %u KB</td></tr>",
      (int)((ESP.getFreeHeap() * 100) / ESP.getHeapSize()),
      (unsigned)(ESP.getMaxAllocHeap() / 1024), (unsigned)(ESP.getMinFreeHeap() / 1024));
    p->printf("<tr><td class=\"lbl\">WiFi-signaal</td><td class=\"inp\">%d dBm</td></tr>", (int)WiFi.RSSI());
    // v3.6: WiFi-verbinding en mDNS
    {
      p->print(F("<tr><td class=\"lbl\">WiFi</td><td class=\"inp\">"));
      if (WiFi.status() == WL_CONNECTED && wifi_connected_since) {
        unsigned long c = (millis() - wifi_connected_since) / 1000;
        p->printf("verbonden sinds %lu d %lu u %lu min", c / 86400, (c % 86400) / 3600, (c % 3600) / 60);
      } else if (ap_mode_active) {
        p->print(F("<b>setupmodus</b> (geen WiFi ingesteld)"));
      } else {
        p->printf("<b style=\"color:#c00\">niet verbonden</b> (%lu s)", wifi_lost_since ? (millis() - wifi_lost_since) / 1000 : 0UL);
      }
      if (ap_rescue) p->print(F(" &middot; <b style=\"color:#c60\">nood-AP actief</b>"));
      if (wifi_drops == 0) p->print(F(" &middot; niet weggevallen sinds de opstart"));
      else p->printf(" &middot; <b style=\"color:#c60\">%u keer weggevallen</b>", (unsigned)wifi_drops);
      if (wifi_last_reason) p->printf(" &middot; laatste reden: %s", wifiReasonText(wifi_last_reason));
      p->print(F("</td></tr>"));
      p->printf("<tr><td class=\"lbl\">mDNS</td><td class=\"inp\">%s%s.local%s</td></tr>",
        mdns_ok ? "http://" : "", mdns_host, mdns_ok ? "/" : " (niet actief)");
    }
    // v3.4: SCD41-toestand
    p->print(F("<tr><td class=\"lbl\">SCD41</td><td class=\"inp\">"));
    if (!co2_enabled) {
      p->print(F("uit"));
    } else if (scd_ok) {
      p->printf("<b style=\"color:#0a0\">ok</b> &middot; serienr %llX &middot; leesfouten %u &middot; ASC %s &middot; offset %.1f &deg;C &middot; referentie %d ppm",
        (unsigned long long)scd_serial, scd_errors, scd_asc ? "aan" : "uit", scd_toff, scd_ref);
    } else {
      p->printf("<b style=\"color:#c00\">ontbreekt</b> (geen antwoord op I2C IO13/IO11) &middot; leesfouten %u", scd_errors);
      if (scd_diag[0]) p->printf("<br><span style=\"font-size:12px;\">%s</span>", scd_diag);  // v3.4.1
    }
    if (scd_frc_result[0]) p->printf("<br>Laatste kalibratie: %s", scd_frc_result);
    p->print(F("</td></tr>"));
    // v3.4.4: DHT22-uitlezing en NVS-bezetting
    p->printf("<tr><td class=\"lbl\">DHT22</td><td class=\"inp\">%u mislukte metingen van %u sinds de opstart &middot; %u op rij</td></tr>",
              dht_fails, dht_reads, (unsigned)dht_err_run);   // v3.7: op rij
    // v3.5.1: OTA
    p->print(F("<tr><td class=\"lbl\">OTA</td><td class=\"inp\">"));
    if (ota_fail_count == 0) p->print(F("geen mislukte uploads sinds de opstart"));
    else p->printf("<b style=\"color:#c00\">%u mislukte upload(s)</b> sinds de opstart &middot; laatste reden: %s",
                   (unsigned)ota_fail_count, ota_last_fail);
    p->print(F("</td></tr>"));
    {
      nvs_stats_t st;
      p->print(F("<tr><td class=\"lbl\">NVS-geheugen</td><td class=\"inp\">"));
      if (nvs_get_stats(NULL, &st) == ESP_OK) {
        p->printf("%u van %u vakjes gebruikt &middot; %u vrij", (unsigned)st.used_entries, (unsigned)st.total_entries, (unsigned)st.free_entries);
      } else {
        p->print(F("niet leesbaar"));
      }
      if (hist_write_failed) p->print(F("<br><b style=\"color:#c00\">Bewaren van de herstartgeschiedenis mislukt</b> (NVS vol?)"));
      // v3.4.5: per naamruimte; "vreemd" = niet van deze sketch → kan gewist worden
      NvsNs ns[24];
      int n = nvsListNamespaces(ns, 24);
      size_t foreign = 0;
      p->print(F("<br><span style=\"font-size:12px;\">"));
      for (int i = 0; i < n; i++) {
        bool keep = nvsKeepNamespace(ns[i].name);
        if (!keep) foreign += ns[i].used;
        p->printf("%s%s %u%s", i ? " &middot; " : "", ns[i].name, (unsigned)ns[i].used, keep ? "" : " <b style=\"color:#c60\">(ongebruikt)</b>");
      }
      p->print(F("</span>"));
      if (foreign > 0) {
        p->printf("<br><a href=\"/nvs_cleanup\" onclick=\"return confirm('Ongebruikte NVS-gegevens wissen (%u vakjes)? Instellingen, diagnose en WiFi blijven staan. Daarna herstart de controller.');\" "
          "style=\"display:inline-block;margin-top:6px;background:#c60;color:#fff;padding:6px 14px;border-radius:5px;text-decoration:none;font-size:13px;\">Ongebruikte NVS-gegevens wissen (%u vakjes)</a>",
          (unsigned)foreign, (unsigned)foreign);
      }
      p->print(F("</td></tr>"));
    }
    const char* crashColor = crashCnt > 0 ? "#c00" : "#0a0";
    p->printf("<tr><td class=\"lbl\">Lage-heap meldingen</td><td class=\"inp\"><b style=\"color:%s\">%u</b>", crashColor, crashCnt);
    if (crashCnt > 0) {
      p->print(F(" &nbsp; <code style=\"font-size:12px;\">"));
      p->print(crashReason);
      p->print(F("</code> &nbsp; <a href=\"/clear_crash_log\" style=\"font-size:12px;color:#369;\" onclick=\"return confirm('Meldingen wissen?');\">Wissen</a>"));
    }
    p->print(F("</td></tr>"));
    // v3.3: laatste drie opstarts met reden, uptime ervoor en laatste stap
    {
      Preferences hp;
      hp.begin("crash-log", true);
      String hh[3] = { hp.getString("h1", ""), hp.getString("h2", ""), hp.getString("h3", "") };
      hp.end();
      p->print(F("<tr><td class=\"lbl\">Vorige herstarts</td><td class=\"inp\" style=\"font-size:12px;\">"));
      bool any = false;
      for (int i = 0; i < 3; i++) {
        if (hh[i].length() == 0) continue;
        if (any) p->print(F("<br>"));
        p->print(hh[i]);
        any = true;
      }
      if (!any) p->print(F("(nog geen)"));
      else p->print(F(" &nbsp; <a href=\"/clear_crash_log\" style=\"color:#369;\" onclick=\"return confirm('Lijst en meldingen wissen?');\">Wissen</a>"));
      p->print(F("</td></tr>"));
    }
    p->print(F("<tr><td colspan=\"2\" style=\"background:#336699;color:#fff;font-weight:bold;padding:6px 8px;\">Instellingen</td></tr>"));
  }

  p->print(F("<tr><td class=\"lbl\">Room naam<span style=\"font-size:11px;color:#c60;\"> (herstart nodig)</span></td><td class=\"inp\"><input type=\"text\" name=\"room_id\" value=\""));
  p->print(room_id);
  p->print(F("\" required></td></tr>"
    "<tr><td class=\"lbl\">WiFi SSID<span style=\"font-size:11px;color:#c60;\"> (herstart nodig)</span></td><td class=\"inp\"><input type=\"text\" name=\"wifi_ssid\" value=\""));
  p->print(wifi_ssid);
  p->print(F("\" required></td></tr>"
    "<tr><td class=\"lbl\">WiFi wachtwoord<span style=\"font-size:11px;color:#c60;\"> (herstart nodig)</span></td><td class=\"inp\"><input type=\"password\" name=\"wifi_pass\" value=\""));
  p->print(wifi_pass);
  p->print(F("\"></td></tr>"
    "<tr><td class=\"lbl\">Static IP<span style=\"font-size:11px;color:#c60;\"> (herstart nodig)</span></td><td class=\"inp\"><input type=\"text\" name=\"static_ip\" value=\""));
  p->print(static_ip_str);
  p->printf("\" placeholder=\"leeg = DHCP\"></td></tr>"
    "<tr><td class=\"lbl\">Heating setpoint</td><td class=\"inp\"><input type=\"number\" name=\"heat_sp\" min=\"2\" max=\"30\" value=\"%d\"></td></tr>"
    "<tr><td class=\"lbl\">Vent default %%</td><td class=\"inp\"><input type=\"number\" name=\"vent_req\" min=\"0\" max=\"100\" value=\"%d\"></td></tr>"
    "<tr><td class=\"lbl\">Dauwpuntbeveiliging</td><td class=\"inp\"><label><input type=\"checkbox\" name=\"dew_en\"%s> aan</label> &nbsp; "
    "marge <input type=\"number\" step=\"0.1\" name=\"dew_margin\" min=\"-10\" max=\"10\" value=\"%.1f\" style=\"width:70px;\"> &deg;C"
    "<br><span style=\"font-size:12px;color:#666;\">Doel minstens dauwpunt + marge (standaard 2,0). Negatief = vochtrisico voor eigen rekening.</span></td></tr>"
    "<tr><td class=\"lbl\">Hysterese (&deg;C)</td><td class=\"inp\"><input type=\"number\" step=\"0.1\" name=\"hyst\" min=\"0.2\" max=\"5\" value=\"%.1f\" style=\"width:70px;\">"
    "<span style=\"font-size:12px;color:#666;\"> aan onder doel &minus; helft, uit boven doel + helft (standaard 1,0)</span></td></tr>"
    "<tr><td class=\"lbl\">Minimum setpoint (&deg;C)</td><td class=\"inp\"><input type=\"number\" step=\"1\" name=\"sp_min\" min=\"2\" max=\"25\" value=\"%d\" style=\"width:70px;\">"
    "<span style=\"font-size:12px;color:#666;\"> onderkant van de schuifbalk (standaard 10)</span></td></tr>",
    heating_setpoint_default, vent_request_default, dew_prot_en ? " checked" : "", dew_safety_margin, heat_hyst, sp_min);
  // v3.4.3: ventilatie volgens CO2 (rechtlijnig tussen de twee waarden)
  p->printf("<tr><td class=\"lbl\">Ventilatie (CO&#8322;)</td><td class=\"inp\">"
    "0 %% bij <input type=\"number\" name=\"co2_lo\" min=\"400\" max=\"2000\" step=\"50\" value=\"%d\" style=\"width:80px;\"> ppm &nbsp; "
    "100 %% bij <input type=\"number\" name=\"co2_hi\" min=\"500\" max=\"5000\" step=\"50\" value=\"%d\" style=\"width:80px;\"> ppm"
    "<br><span style=\"font-size:12px;color:#666;\">Standaard 600 / 1200. Buiten &plusmn;420 &middot; goed &lt;800 &middot; aanvaardbaar &plusmn;1000 &middot; bedompt &gt;1400. Zonder CO&#8322;-meting geldt de schuifbalk.</span>"
    "</td></tr>", co2_vent_lo, co2_vent_hi);
  p->printf("<tr><td class=\"lbl\">Home mode default</td><td class=\"inp\">"
    "<select name=\"home_mode\">"
    "<option value=\"0\" %s>Uit</option>"
    "<option value=\"1\" %s>Thuis</option>"
    "</select></td></tr>",
    home_mode_default == 0 ? "selected" : "",
    home_mode_default == 1 ? "selected" : "");
  p->printf("<tr><td class=\"lbl\">LDR dark threshold</td><td class=\"inp\"><input type=\"number\" name=\"ldr_dark\" min=\"0\" max=\"100\" value=\"%d\">"
    " <span style=\"font-size:12px;color:#666;\">donker = LDR onder deze waarde (100 = licht, 0 = donker)</span></td></tr>"
    "<tr><td class=\"lbl\">Aantal gewone pixels<span style=\"font-size:11px;color:#c60;\"> (herstart nodig)</span></td><td class=\"inp\"><input type=\"number\" name=\"pixels\" min=\"1\" max=\"20\" value=\"%d\"> <span style=\"font-size:12px;color:#666;\">(1&ndash;20, Powerpixels inbegrepen; de effectstrook staat onderaan)</span></td></tr>",
    ldr_dark_threshold, pixels_num);
  {  // v3.24: bron dag/nacht voor het nachtlampje
    char bt[96]; dnBronText(bt, sizeof(bt));
    p->printf("<tr><td class=\"lbl\">Nachtlampje: dag/nacht</td><td class=\"inp\">"
      "<select name=\"dn_src\" style=\"width:auto;padding:4px;\">"
      "<option value=\"0\"%s>LDR (kamer)</option><option value=\"1\"%s>zonklok</option><option value=\"2\"%s>ACCESS</option></select> "
      "IP ACCESS: <input type=\"text\" name=\"dn_peer\" maxlength=\"15\" placeholder=\"192.168.0.x\" style=\"width:120px;\" value=\"%s\"> "
      "marge: <input type=\"number\" name=\"sun_marge\" min=\"-120\" max=\"120\" style=\"width:64px;\" value=\"%d\"> min"
      "<br><span style=\"font-size:12px;color:#666;\">Nu: <b>%s</b> volgens %s. LDR = licht in de kamer (zoals vroeger); "
      "zonklok = berekende zonsondergang tot zonsopgang (Zarlardinge), marge verschuift beide; ACCESS = luxsensor van die ACCESS, "
      "anders zonklok. Enkel het nachtlampje volgt deze bron; bewegingspixels blijven op het LDR-donker.</span></td></tr>",
      dn_src == 0 ? " selected" : "", dn_src == 1 ? " selected" : "", dn_src == 2 ? " selected" : "",
      dn_peer, sun_marge, lampNight() ? "nacht" : "dag", bt);
  }
  p->printf("<tr><td class=\"lbl\">Standaard RGB</td><td class=\"inp\">"
    "R:<input type=\"number\" name=\"neo_r\" min=\"0\" max=\"255\" value=\"%d\" style=\"width:70px;\">"
    "G:<input type=\"number\" name=\"neo_g\" min=\"0\" max=\"255\" value=\"%d\" style=\"width:70px;\">"
    "B:<input type=\"number\" name=\"neo_b\" min=\"0\" max=\"255\" value=\"%d\" style=\"width:70px;\"></td></tr>",
    (int)neo_r, (int)neo_g, (int)neo_b);

  // Pixels: naam, modus, eigen kleur (v3.8a)
  p->print(F("<tr><td class=\"lbl\">Pixels</td><td class=\"inp\">"));
  for (int i = 0; i < pixels_num; i++) {
    p->printf("<div style=\"margin:6px 0;\">P%d: <input type=\"text\" name=\"pixel_nick_%d\" value=\"", i, i);
    printEsc(p, pixel_nicknames[i]);
    p->printf("\" style=\"width:170px;\"> <select name=\"px_mode_%d\" style=\"width:auto;padding:4px;\">", i);
    for (uint8_t m = 0; m <= 3; m++)
      p->printf("<option value=\"%u\"%s>%s</option>", m, px_mode[i] == m ? " selected" : "", pxModeName(m));
    p->printf("</select> <label><input type=\"checkbox\" name=\"px_col_en_%d\"%s> eigen kleur</label> "
      "<input type=\"color\" name=\"px_col_%d\" value=\"#%02x%02x%02x\" style=\"width:44px;padding:0;vertical-align:middle;\" oninput=\"pcS(this)\"> "
      "<span class=\"pcv\">R<input type=\"number\" min=\"0\" max=\"255\" style=\"width:54px;\" oninput=\"pcN(this)\">"
      "G<input type=\"number\" min=\"0\" max=\"255\" style=\"width:54px;\" oninput=\"pcN(this)\">"
      "B<input type=\"number\" min=\"0\" max=\"255\" style=\"width:54px;\" oninput=\"pcN(this)\"></span> "
      "<input type=\"number\" name=\"px_watt_%d\" min=\"0\" max=\"500\" step=\"0.1\" value=\"%.1f\" style=\"width:64px;\"> W",   // v3.18
      i, px_col_en[i] ? " checked" : "", i, px_col[i][0], px_col[i][1], px_col[i][2], i, px_watt[i] / 10.0f);
    {   // v3.26: stopcontacten
      char k[12]; snprintf(k, sizeof(k), "plug_%d", i);
      String v = preferences.isKey(k) ? preferences.getString(k, "") : String();
      p->printf("<br><span style=\"font-size:12px;\">Stopcontacten: <input type=\"text\" name=\"plug_%d\" maxlength=\"%d\" "
        "placeholder=\"192.168.0.12:Naam\" style=\"width:60%%;\" value=\"", i, PLUG_CFG_LEN - 1);
      printEsc(p, v.c_str());
      p->print("\">");
      if (v.length()) p->printf(" (%d herkend)", plugCount(i));
      p->print("</span></div>");
    }
  }
  if (hasFx())   // v3.18: vermogen van de hele strook bij vol wit
    p->printf("<div style=\"margin:6px 0;\">Effectstrook (%u px): vermogen bij vol wit "
      "<input type=\"number\" name=\"px_watt_30\" min=\"0\" max=\"500\" step=\"0.1\" value=\"%.1f\" style=\"width:64px;\"> W</div>",
      fx.len, px_watt[30] / 10.0f);
  p->print(F("<span style=\"font-size:12px;color:#666;\">Beweging: aan bij beweging in het donker (niet in bed-modus), tik = altijd aan. "
    "Nachtlampje: aan 's nachts (bron hierboven), uit in bed-modus, tik = handmatig tot de volgende dag/nacht-overgang. "
    "Zonder eigen kleur volgt de pixel de kamerkleur. MOV2-pixels werken enkel als MOV2 aan staat. "
    "W = vermogen van de lamp bij vol aan (meten op de zekering; 0 = niet meetellen).<br>"
    "Stopcontacten gaan samen met de lamp aan en uit: ip:naam, meerdere met een komma (max. 3). Shelly: 192.168.0.12:Naam. "
    "Edimax: E voor het ip, E192.168.0.11:Naam.</span></td></tr>"));


  p->printf("<tr><td class=\"lbl\">Optionele sensoren<span style=\"font-size:11px;color:#c60;\"> (herstart nodig)</span></td><td class=\"inp\">"
    "<label><input type=\"checkbox\" name=\"co2\"%s> SCD41 (CO&#8322;)</label> "
    "<label><input type=\"checkbox\" name=\"mov2\"%s> MOV2</label> "
    "<label><input type=\"checkbox\" name=\"tstat\"%s> Thermostaat</label>"
    "</td></tr>",
    co2_enabled ? " checked" : "",
    mov2_enabled ? " checked" : "",
    tstat_enabled ? " checked" : "");
  // v3.5.2: Generic ADC op GP3 (IO2)
  p->printf("<tr><td class=\"lbl\">Generic ADC (GP3/IO2)</td><td class=\"inp\">"
    "<label><input type=\"checkbox\" name=\"adc_en\"%s> in gebruik</label><span style=\"font-size:11px;color:#c60;\"> (herstart nodig)</span><br>"
    "Bijnaam: <input type=\"text\" name=\"adc_name\" maxlength=\"20\" style=\"width:160px;\" value=\"",
    adc_enabled ? " checked" : "");
  printEsc(p, adc_name);
  p->printf("\"> &nbsp; Factor: <input type=\"number\" name=\"adc_fac\" step=\"0.01\" min=\"0.01\" max=\"100\" value=\"%.2f\" style=\"width:80px;\">"
    "<br><span style=\"font-size:12px;color:#666;\">Spanning op de pin 0&hellip;&plusmn;3,1 V. Hogere spanning enkel via een spanningsdeler; "
    "factor = (R1+R2)/R2, bv. 10k/10k &rarr; 2,00. Uit = leeg in /json (ar) en de Sheet.</span></td></tr>", adc_factor);
  // v3.4: SCD41-instellingen + kalibratie in buitenlucht
  p->printf("<tr><td class=\"lbl\">SCD41<span style=\"font-size:11px;color:#c60;\"> (herstart nodig)</span></td><td class=\"inp\">"
    "<label><input type=\"checkbox\" name=\"scd_asc\"%s> Automatische kalibratie (ASC)</label>"
    "<span style=\"font-size:12px;color:#666;\"> &mdash; aan in kamers die gelucht worden, uit in afgesloten ruimtes</span><br>"
    "Temperatuuroffset: <input type=\"number\" name=\"scd_toff\" step=\"0.1\" min=\"0\" max=\"20\" value=\"%.1f\" style=\"width:70px;\"> &deg;C"
    "<span style=\"font-size:12px;color:#666;\"> (standaard 4,0)</span><br>"
    "CO2 buitenlucht: <input type=\"number\" name=\"scd_ref\" step=\"1\" min=\"380\" max=\"500\" value=\"%d\" style=\"width:70px;\"> ppm"
    "<span style=\"font-size:12px;color:#666;\"> (standaard 420) &mdash; streefwaarde van ASC en waarde voor de kalibratie hieronder</span><br>"
    "<a href=\"/scd_frc\" onclick=\"return confirm('Staat de sensor al minstens 3 minuten in buitenlucht? Hij wordt dan op %d ppm gezet.');\" "
    "style=\"display:inline-block;margin-top:6px;background:#369;color:#fff;padding:6px 14px;border-radius:5px;text-decoration:none;font-size:13px;\">Kalibreren in buitenlucht (%d ppm)</a>"
    "</td></tr>",
    scd_asc ? " checked" : "", scd_toff, scd_ref, scd_ref, scd_ref);
  p->printf("<tr><td class=\"lbl\">Serial logging</td><td class=\"inp\">"
    "<label><input type=\"checkbox\" name=\"serial_verbose\"%s> Aan</label>"
    "&nbsp;&nbsp;interval: <input type=\"number\" name=\"serial_interval\" min=\"5\" max=\"30\" value=\"%d\" style=\"width:50px;\"> s"
    "</td></tr></table>",
    serial_verbose ? " checked" : "",
    serial_interval);

  // DS18B20 sectie — v3.22: tabel per sensor (zoals VAKANTIEHUIZEN): adres, temperatuur, status, naam en rol
  p->printf("<table style=\"margin-top:14px;\"><tr><td colspan=\"2\" style=\"background:#336699;color:#fff;font-weight:bold;padding:6px 8px;\">"
    "Temperatuursensoren (DS18B20) &mdash; %d geregistreerd</td></tr>", ds_count);
  if (ds_count == 0)
    p->print(F("<tr><td colspan=\"2\" style=\"color:#c00;\">Geen sensoren &mdash; controleer de bedrading en druk op Herscan.</td></tr>"));
  for (int i = 0; i < ds_count; i++) {
    bool ok = dsValid(i);
    bool kamer = (i == ds_primary);
    p->printf("<tr><td class=\"lbl\">Sensor %d<br><code style=\"font-size:11px;color:#888;font-weight:normal;\">", i + 1);
    for (int j = 0; j < 8; j++) p->printf("%02X", ds_addrs[i][j]);
    p->printf("</code></td><td class=\"inp\"><input type=\"text\" name=\"ds_nick_%d\" maxlength=\"47\" value=\"", i);
    printEsc(p, ds_nicknames[i]);
    p->print(F("\"><div style=\"font-size:13px;margin-top:5px;\">"));
    if (ok) p->printf("<b style=\"color:#080;\">%.1f &deg;C</b>", temp_ds_arr[i]);
    else    p->print(F("<b style=\"color:#c00;\">geen antwoord</b>"));
    int k = 0; const char* key = dsJsonKey(i);
    for (int q = 0; q < DS_MAX_SENSORS; q++) if (!strcmp(key, DS_JSON_KEY[q])) k = q;
    if (k == 0) p->print(F(" &middot; <span style=\"color:#666;\">/json f, Sheet Temp2</span>"));
    else        p->printf(" &middot; <span style=\"color:#666;\">/json %s, Sheet Tds%d</span>", key, k + 1);
    p->printf("<br><label><input type=\"radio\" name=\"ds_primary\" value=\"%d\"%s> kamersensor</label>"
      " <span style=\"color:#666;\">%s</span>",
      i, kamer ? " checked" : "", kamer ? "&mdash; stuurt de verwarming" : "(nu meetpunt: enkel tonen en loggen)");
    if (!ok && !kamer)
      p->printf(" &middot; <a href=\"/ds_forget?i=%d\" onclick=\"return confirm('Sensor %d vergeten? De nummers erboven schuiven op, met hun naam.');\">vergeten</a>", i, i + 1);
    else if (!ok)
      p->print(F("<br><span style=\"color:#c00;\">kamersensor: kies eerst een andere om hem te vergeten</span>"));
    p->print(F("</div></td></tr>"));
  }
  p->print(F("<tr><td colspan=\"2\" style=\"font-size:12px;color:#666;\">Precies één kamersensor; de andere zijn meetpunten. "
    "Welke is welke? Warm één sensor in je hand op en herlaad de pagina, of vergelijk het adres met het configbestand. "
    "Naam en rol horen bij het adres: Herscan houdt bekende sensoren op hun nummer, nieuwe komen achteraan.</td></tr></table>"
    "<div style=\"margin:8px 0;\"><a href=\"/rescan_ds\" onclick=\"return confirm('Herscan nu? Niet-opgeslagen wijzigingen hierboven gaan verloren.');\" "
    "style=\"background:#369;color:#fff;padding:6px 14px;border-radius:5px;text-decoration:none;font-size:13px;\">Herscan DS18B20-bus</a></div>"
    "<div style=\"text-align:center;margin-top:16px;\">"
    "<div style=\"font-size:12px;color:#666;margin-bottom:8px;\">Opslaan past de wijzigingen meteen toe, zonder herstart; enkel velden met <span style=\"color:#c60;\">(herstart nodig)</span> herstarten de controller.</div>"
    "<button type=\"submit\" class=\"btn\">Opslaan</button>"
    "<button type=\"button\" class=\"btn btn-red\" onclick=\"if(confirm('Alles wissen?')) location.href='/factory_reset';\">Factory Reset</button>"
    "</div>"
    "</form>"
    "<script>"
    "document.getElementById('sf').onsubmit=function(e){"
    "const ip=this.static_ip.value.trim();"
    "if(ip&&!/^(\\d{1,3}\\.){3}\\d{1,3}$/.test(ip)){alert('Ongeldig IP!');e.preventDefault();return false;}"
    "if(!this.room_id.value.trim()||!this.wifi_ssid.value.trim()){alert('Room naam en SSID verplicht!');e.preventDefault();return false;}"
    "if(+this.co2_hi.value<+this.co2_lo.value+100){alert('CO2 voor 100% moet minstens 100 ppm hoger zijn dan CO2 voor 0%.');e.preventDefault();return false;}"
    "return true;};"
    // v3.23: R/G/B-vakjes lopen mee met de kleurkiezer (enkel de kiezer wordt verstuurd)
    "function pcS(c){var n=c.nextElementSibling.querySelectorAll('input'),v=c.value;for(var k=0;k<3;k++)n[k].value=parseInt(v.substr(1+2*k,2),16);}"
    "function pcN(i){var s=i.parentNode,n=s.querySelectorAll('input'),h='#';for(var k=0;k<3;k++){var x=Math.max(0,Math.min(255,+n[k].value||0));h+=(x<16?'0':'')+x.toString(16);}s.previousElementSibling.value=h;}"
    "document.querySelectorAll('input[type=color][name^=px_col_]').forEach(pcS);"
    "</script>"
    ""));
  // v3.8b: effectstrook
  p->printf("<h3 style=\"color:#369;margin-top:24px;\">Effectstrook</h3><form id=\"fxf\" onsubmit=\"return fxApply(this);\"><table><tr><td class=\"lbl\">Strook</td><td class=\"inp\">"
    "Aantal pixels: <input type=\"number\" name=\"fx_len\" min=\"0\" max=\"300\" value=\"%u\" style=\"width:70px;\"> "
    "<span style=\"font-size:12px;color:#666;\">(0 = geen strook; de strook volgt op de %d gewone pixels, zelfde datalijn)</span><br>"
    "Naam: <input type=\"text\" name=\"fx_name\" maxlength=\"20\" style=\"width:160px;\" value=\"", fx.len, pixels_num);
  printEsc(p, fx.name);
  p->print(F("\"> Modus: <select name=\"fx_mode\" style=\"width:auto;padding:4px;\">"));
  for (uint8_t m = 0; m <= 3; m++) p->printf("<option value=\"%u\"%s>%s</option>", m, fx.mode == m ? " selected" : "", pxModeName(m));
  p->print(F("</select><br>Effect: <select name=\"fx_eff\" style=\"width:auto;padding:4px;\">"));
  for (uint8_t e = 0; e <= 5; e++) p->printf("<option value=\"%u\"%s>%s</option>", e, fx.eff == e ? " selected" : "", fxEffName(e));
  p->printf("</select> &nbsp; <label><input type=\"checkbox\" name=\"fx_col_en\"%s> eigen kleur</label> "
    "<input type=\"color\" name=\"fx_col\" value=\"#%02x%02x%02x\" style=\"width:44px;padding:0;vertical-align:middle;\"><br>"
    "Snelheid: <input type=\"number\" name=\"fx_speed\" min=\"2\" max=\"60\" value=\"%u\" style=\"width:60px;\"> s per golf &nbsp; "
    "Helderheid: <input type=\"number\" name=\"fx_bri\" min=\"5\" max=\"100\" value=\"%u\" style=\"width:60px;\"> %% &nbsp; "
    "Max. stroom: <input type=\"number\" name=\"fx_maxa\" min=\"1\" max=\"20\" value=\"%u\" style=\"width:55px;\"> A"
    "<br><span style=\"font-size:12px;color:#666;\">De strook krijgt één tegel. Max. stroom: de strook wordt afgezwakt als de geschatte stroom (60 mA per pixel bij vol wit) hoger zou zijn. "
    "Toepassen werkt meteen, zonder herstart (landingspagina daarna herladen).</span></td></tr></table>"
    "<div style=\"text-align:center;margin-top:10px;\"><button type=\"submit\" class=\"btn\">Toepassen</button> <span id=\"fxok\" style=\"color:#080;font-weight:bold;\"></span></div></form>"
    "<script>function fxApply(f){var q=new URLSearchParams(new FormData(f)).toString();"
    "fetch('/set_fx?'+q,{cache:'no-store'}).then(function(r){return r.text();}).then(function(t){"
    "document.getElementById('fxok').textContent=(t=='OK'?'\u2713 toegepast':t);"
    "setTimeout(function(){document.getElementById('fxok').textContent='';},3000);});return false;}</script>",
    fx.col_en ? " checked" : "", fx.r, fx.g, fx.b, fx.speed, fx.bri, fx.maxA);
  // v3.12: configuratie bewaren en terugzetten
  p->print(F("<h3 style=\"color:#369;margin-top:24px;\">Configuratie bewaren</h3>"
    "<p style=\"font-size:13px;color:#555;\">Alle instellingen met uitleg, in de volgorde van deze pagina (wachtwoorden als ***). "
    "Na elke wijziging: downloaden en bewaren (repo, map bin/), voor als de controller ooit vervangen moet worden.</p>"
    "<a class=\"btn\" id=\"cfgview\" href=\"/config.json\" target=\"_blank\">Bekijken</a> "
    "<a class=\"btn\" id=\"cfgdl\" href=\"/config.json?dl=1\">Downloaden</a>"
    "<p style=\"font-size:13px;color:#555;margin-top:14px;\"><b>Terugzetten</b> (bv. op een nieuwe controller): kies een configbestand, "
    "controleer het voorbeeld en bevestig. Wachtwoorden, WiFi-naam en DS18B20-adressen worden niet overschreven; DS18B20-namen en de kamersensor gaan naar de sensor met hetzelfde adres. Daarna herstart de controller.</p>"
    "<input type=\"file\" id=\"cfgfile\" accept=\".json,application/json\">"
    "<div id=\"cfgprev\" style=\"font-size:12px;margin-top:8px;\"></div>"
    "<script>(function(){var d=new Date();var s=d.getFullYear()+'-'+('0'+(d.getMonth()+1)).slice(-2)+'-'+('0'+d.getDate()).slice(-2);"
    "document.getElementById('cfgview').href='/config.json?d='+s;document.getElementById('cfgdl').href='/config.json?dl=1&d='+s;"
    "var f=document.getElementById('cfgfile'),pv=document.getElementById('cfgprev'),lines='';"
    "function esc(t){return String(t).replace(/[&<>]/g,function(c){return{'&':'&amp;','<':'&lt;','>':'&gt;'}[c];});}"
    "f.onchange=function(){var fl=f.files[0];if(!fl)return;var rd=new FileReader();rd.onload=function(){var j;"
    "try{j=JSON.parse(rd.result);}catch(e){pv.innerHTML='<b style=\"color:#c00\">Geen geldig configbestand.</b>';return;}"
    "if(!j||!j.nvs){pv.innerHTML='<b style=\"color:#c00\">Geen geldig configbestand (geen nvs).</b>';return;}"
    "var cur=(document.querySelector('.header-left')||{}).firstChild;cur=cur?String(cur.textContent).trim():'';var h='',n=0;lines='';"
    "if(j.room&&cur&&j.room!==cur)h+='<p style=\"color:#c60\"><b>Let op:</b> bestand van \"'+esc(j.room)+'\", deze controller heet \"'+esc(cur)+'\".</p>';"
    "h+='<p>Bestand: '+esc(j.room||'?')+', firmware '+esc(j.version||'?')+', '+esc(j.date||'?')+'</p><table style=\"width:100%\">';"
    "for(var k in j.nvs){var e=j.nvs[k],v=(e&&typeof e==='object'&&'value' in e)?e.value:e;if(v===null||v===undefined)continue;"
    "var sv=String(v).replace(/[\\t\\r\\n]/g,' ');lines+=k+'\\t'+sv+'\\n';n++;"
    "h+='<tr><td>'+esc((e&&e.label)||k)+'</td><td style=\"word-break:break-all\">'+esc(sv)+'</td></tr>';}"
    "h+='</table><button type=\"button\" class=\"btn\" id=\"cfggo\" style=\"margin-top:8px;\">Deze '+n+' instellingen terugzetten</button>';"
    "pv.innerHTML=h;document.getElementById('cfggo').onclick=function(){if(!confirm('Instellingen overschrijven en herstarten?'))return;"
    "var b=this;b.disabled=true;b.textContent='Bezig...';"
    "fetch('/config_restore',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'cfg='+encodeURIComponent(lines)})"
    ".then(function(r){return r.text();}).then(function(t){pv.innerHTML='<p><b>'+esc(t)+'</b></p>';setTimeout(function(){location.reload();},20000);})"
    ".catch(function(){pv.innerHTML='<b style=\"color:#c00\">Terugzetten mislukt.</b>';});};};rd.readAsText(fl);};})();</script>"));
  p->print(F("</div></div></body></html>"));

  request->send(p);
});

// === v3.8b.1: EFFECTSTROOK LIVE ===
server.on("/set_fx", HTTP_GET, [](AsyncWebServerRequest *request) {
  crumbW(CW_SAVE);
  FxCfg t = fx;
  if (request->hasArg("fx_len"))  t.len  = constrain(request->arg("fx_len").toInt(), 0, FX_MAX_LEN);   // v3.10
  if (request->hasArg("fx_maxa")) t.maxA = constrain(request->arg("fx_maxa").toInt(), 1, 20);
  if (request->hasArg("fx_mode"))  t.mode  = constrain(request->arg("fx_mode").toInt(), 0, 3);
  if (request->hasArg("fx_eff"))   t.eff   = constrain(request->arg("fx_eff").toInt(), 0, 5);
  t.col_en = request->hasArg("fx_col_en") ? 1 : 0;
  if (request->hasArg("fx_col") && request->arg("fx_col").length() == 7) {
    uint32_t c = strtoul(request->arg("fx_col").c_str() + 1, nullptr, 16);
    t.r = (c >> 16) & 0xFF; t.g = (c >> 8) & 0xFF; t.b = c & 0xFF;
  }
  if (request->hasArg("fx_speed")) t.speed = constrain(request->arg("fx_speed").toInt(), 2, 60);
  if (request->hasArg("fx_bri"))   t.bri   = constrain(request->arg("fx_bri").toInt(), 5, 100);
  if (request->hasArg("fx_name")) {
    String nm = request->arg("fx_name"); nm.trim();
    strlcpy(t.name, nm.length() ? nm.c_str() : "Effectstrook", sizeof(t.name));
  }
  preferences.putBytes("fx", &t, sizeof(t));
  fx_new = t;
  fx_apply_req = true;   // toepassen in loop()
  request->send(200, "text/plain", "OK");
});

// === SAVE SETTINGS ===
server.on("/save_settings", HTTP_ANY, [](AsyncWebServerRequest *request) {   // v3.8b.1: ook POST
    crumbW(CW_SAVE);  // v3.3
  // v3.23: vraagt deze wijziging een herstart? (vergelijken vóór het bewaren)
  char why[96] = "";
  auto need = [&](const char* w) { if (strlen(why) + strlen(w) + 3 < sizeof(why)) { if (why[0]) strcat(why, ", "); strcat(why, w); } };
  if (request->hasArg("room_id")   && strcmp(request->arg("room_id").c_str(), room_id))         need("kamernaam");
  if (request->hasArg("wifi_ssid") && strcmp(request->arg("wifi_ssid").c_str(), wifi_ssid))     need("WiFi-naam");
  if (request->hasArg("wifi_pass") && strcmp(request->arg("wifi_pass").c_str(), wifi_pass))     need("WiFi-wachtwoord");
  if (strcmp(request->hasArg("static_ip") ? request->arg("static_ip").c_str() : "", static_ip_str)) need("vast IP");
  if (request->hasArg("pixels") && constrain((int)request->arg("pixels").toInt(), 1, MAX_PIXELS) != pixels_num) need("aantal pixels");
  if (request->hasArg("co2") != co2_enabled)     need("SCD41 aan/uit");
  if (request->hasArg("mov2") != mov2_enabled)   need("MOV2 aan/uit");
  if (request->hasArg("tstat") != tstat_enabled) need("thermostaat aan/uit");
  if (request->hasArg("adc_en") != adc_enabled)  need("Generic ADC aan/uit");
  if (request->hasArg("scd_asc") != scd_asc)     need("SCD41-kalibratie");
  if (fabsf((request->hasArg("scd_toff") ? constrain(request->arg("scd_toff").toFloat(), 0.0f, 20.0f) : 4.0f) - scd_toff) > 0.05f) need("SCD41-offset");
  if (request->hasArg("scd_ref") && constrain((int)request->arg("scd_ref").toInt(), 380, 500) != scd_ref) need("SCD41 buitenlucht");
  // v2.10: geen String= toewijzing aan globals meer — char[] direct

  // Basisinstellingen
  preferences.putString(NVS_ROOM_ID,   request->hasArg("room_id")   ? request->arg("room_id").c_str()   : room_id);
  preferences.putString(NVS_WIFI_SSID, request->hasArg("wifi_ssid") ? request->arg("wifi_ssid").c_str() : wifi_ssid);
  preferences.putString(NVS_WIFI_PASS, request->hasArg("wifi_pass") ? request->arg("wifi_pass").c_str() : wifi_pass);
  preferences.putString(NVS_STATIC_IP, request->hasArg("static_ip") ? request->arg("static_ip").c_str() : "");

  preferences.putInt(NVS_HEATING_SETPOINT, request->hasArg("heat_sp")        ? request->arg("heat_sp").toInt()        : 20);
  preferences.putInt(NVS_VENT_REQUEST,     request->hasArg("vent_req")        ? request->arg("vent_req").toInt()       : 25);  // v2.21: default 25%
  {  // v3.4.3: CO2-grenzen voor de ventilatie, bovenwaarde minstens 100 ppm boven de onderwaarde
    int lo = constrain(request->hasArg("co2_lo") ? request->arg("co2_lo").toInt() : 600, 400, 2000);
    int hi = constrain(request->hasArg("co2_hi") ? request->arg("co2_hi").toInt() : 1200, 500, 5000);
    if (hi < lo + 100) hi = lo + 100;
    preferences.putInt(NVS_CO2_LO, lo);
    preferences.putInt(NVS_CO2_HI, hi);
  }
  preferences.putFloat(NVS_DEW_MARGIN,     request->hasArg("dew_margin")      ? constrain(request->arg("dew_margin").toFloat(), -10.0f, 10.0f) : 2.0f);
  preferences.putBool(NVS_DEW_EN,          request->hasArg("dew_en"));   // v3.8
  if (request->hasArg("hyst"))   preferences.putFloat(NVS_HYST, constrain(request->arg("hyst").toFloat(), 0.2f, 5.0f));   // v3.8
  if (request->hasArg("sp_min")) preferences.putInt(NVS_SP_MIN, constrain(request->arg("sp_min").toInt(), 2, 25));       // v3.8
  preferences.putInt(NVS_HOME_MODE,        request->hasArg("home_mode")       ? request->arg("home_mode").toInt()      : 0);
  preferences.putInt(NVS_LDR_DARK,        request->hasArg("ldr_dark")        ? request->arg("ldr_dark").toInt()       : 50);
  if (request->hasArg("dn_src")) {   // v3.24
    preferences.putUChar("dn_src", constrain((int)request->arg("dn_src").toInt(), 0, 2));
    String ip = request->hasArg("dn_peer") ? request->arg("dn_peer") : String("");
    ip.trim(); if (ip.length() > 15) ip = ip.substring(0, 15);
    preferences.putString("dn_peer", ip.c_str());
    preferences.putInt("sun_marge", request->hasArg("sun_marge") ? constrain((int)request->arg("sun_marge").toInt(), -120, 120) : 0);
  }

  // Checkboxes
  preferences.putBool(NVS_CO2_ENABLED,    request->hasArg("co2"));
  preferences.putBool(NVS_SCD_ASC,        request->hasArg("scd_asc"));   // v3.4
  if (request->hasArg("scd_ref")) preferences.putInt(NVS_SCD_REF, constrain(request->arg("scd_ref").toInt(), 380, 500));  // v3.6.3
  preferences.putFloat(NVS_SCD_TOFF,      request->hasArg("scd_toff") ? constrain(request->arg("scd_toff").toFloat(), 0.0f, 20.0f) : 4.0f);  // v3.4
  preferences.putBool(NVS_MOV2_ENABLED,   request->hasArg("mov2"));
  preferences.putBool(NVS_TSTAT_ENABLED,  request->hasArg("tstat"));
  preferences.putBool(NVS_ADC_ENABLED,    request->hasArg("adc_en"));   // v3.5.2
  if (request->hasArg("adc_name")) preferences.putString(NVS_ADC_NAME, request->arg("adc_name").substring(0, 20));
  if (request->hasArg("adc_fac"))  preferences.putFloat(NVS_ADC_FACTOR, constrain(request->arg("adc_fac").toFloat(), 0.01f, 100.0f));
  preferences.putBool(NVS_SERIAL_VERBOSE, request->hasArg("serial_verbose"));
  int new_interval = request->hasArg("serial_interval") ? constrain(request->arg("serial_interval").toInt(), 5, 30) : 15;
  preferences.putInt(NVS_SERIAL_INTERVAL, new_interval);
  serial_interval = new_interval;

  // NeoPixels
  int new_pixels = constrain(request->hasArg("pixels") ? request->arg("pixels").toInt() : 8, 1, MAX_PIXELS);   // v3.10: max. 20
  int old_pixels = pixels_num;
  preferences.putInt(NVS_PIXELS_NUM, new_pixels);
  if (new_pixels > old_pixels) {
    for (int i = old_pixels; i < new_pixels; i++) {
      char pbkey[24]; snprintf(pbkey, sizeof(pbkey), "%s%d", NVS_PIXEL_ON_BASE, i);
      preferences.putBool(pbkey, false);
    }
  }
  preferences.putUChar(NVS_NEO_R, request->hasArg("neo_r") ? request->arg("neo_r").toInt() : 255);
  preferences.putUChar(NVS_NEO_G, request->hasArg("neo_g") ? request->arg("neo_g").toInt() : 255);
  preferences.putUChar(NVS_NEO_B, request->hasArg("neo_b") ? request->arg("neo_b").toInt() : 255);

  // v3.8b.1: effectstrook niet meer hier (eigen formulier → /set_fx)

  // v3.8a: pixelmodi en eigen kleuren
  {
    char modes[31]; uint8_t cols[120];
    for (int i = 0; i < 30; i++) {
      char an[16];
      snprintf(an, sizeof(an), "px_mode_%d", i);
      int m = request->hasArg(an) ? constrain(request->arg(an).toInt(), 0, 3) : px_mode[i];
      modes[i] = '0' + m;
      snprintf(an, sizeof(an), "px_col_en_%d", i);
      bool en = (i < pixels_num) ? request->hasArg(an) : px_col_en[i];
      snprintf(an, sizeof(an), "px_col_%d", i);
      uint32_t c = (request->hasArg(an) && request->arg(an).length() == 7)
        ? strtoul(request->arg(an).c_str() + 1, nullptr, 16)
        : ((uint32_t)px_col[i][0] << 16 | (uint32_t)px_col[i][1] << 8 | px_col[i][2]);
      cols[i * 4] = en ? 1 : 0;
      cols[i * 4 + 1] = (c >> 16) & 0xFF; cols[i * 4 + 2] = (c >> 8) & 0xFF; cols[i * 4 + 3] = c & 0xFF;
    }
    modes[30] = 0;
    preferences.putString("px_modes", modes);
    preferences.putBytes("px_cols", cols, sizeof(cols));
    // v3.18: vermogen per lamp (0,1 W), [30] = strook; ontbrekend veld = oude waarde houden
    uint16_t w[31];
    for (int i = 0; i < 31; i++) {
      char an[16]; snprintf(an, sizeof(an), "px_watt_%d", i);
      w[i] = request->hasArg(an) ? (uint16_t)constrain((long)lroundf(request->arg(an).toFloat() * 10.0f), 0L, 5000L) : px_watt[i];
    }
    preferences.putBytes("px_watt", w, sizeof(w));
    // v3.26: stopcontacten per gewone pixel; leeg = sleutel weg
    for (int i = 0; i < pixels_num; i++) {
      char k[12]; snprintf(k, sizeof(k), "plug_%d", i);
      if (!request->hasArg(k)) continue;
      String v = request->arg(k); v.trim();
      if (v.length() >= PLUG_CFG_LEN) v = v.substring(0, PLUG_CFG_LEN - 1);
      if (v.length()) preferences.putString(k, v);
      else if (preferences.isKey(k)) preferences.remove(k);
    }
  }

  // Pixel nicknames — tijdelijke String voor trim(), dan strlcpy naar char[]
  for (int i = 0; i < 30; i++) {
    char argName[20]; snprintf(argName, sizeof(argName), "pixel_nick_%d", i);
    if (request->hasArg(argName)) {
      String nick = request->arg(argName);
      nick.trim();
      char nickkey[24]; snprintf(nickkey, sizeof(nickkey), "%s%d", NVS_PIXEL_NICK_BASE, i);
      if (nick.isEmpty()) {
        char defnick[48]; snprintf(defnick, sizeof(defnick), "%s Pixel %d", room_id, i);
        preferences.putString(nickkey, defnick);
        if (i < pixels_num) strlcpy(pixel_nicknames[i], defnick, sizeof(pixel_nicknames[i]));
      } else {
        preferences.putString(nickkey, nick.c_str());
        if (i < pixels_num) strlcpy(pixel_nicknames[i], nick.c_str(), sizeof(pixel_nicknames[i]));
      }
    }
  }

  // DS18B20 nicknames
  for (int i = 0; i < DS_MAX_SENSORS; i++) {
    char argName[16]; snprintf(argName, sizeof(argName), "ds_nick_%d", i);
    if (request->hasArg(argName)) {
      String nick = request->arg(argName);
      nick.trim();
      if (!nick.isEmpty()) {
        preferences.putString(argName, nick.c_str());
        strlcpy(ds_nicknames[i], nick.c_str(), sizeof(ds_nicknames[i]));
      }
    }
  }
  if (request->hasArg("ds_primary")) {
    int prim = constrain(request->arg("ds_primary").toInt(), 0, max(ds_count - 1, 0));
    preferences.putInt(NVS_DS_PRIMARY, prim);
  }

  if (why[0]) {   // v3.23: herstart enkel als het moet
    char msg[256];
    snprintf(msg, sizeof(msg), "<meta charset='utf-8'><h2 style='text-align:center;padding:50px;color:#336699;'>Instellingen opgeslagen.<br>"
      "Herstart nodig voor: %s.<br>De controller herstart nu...</h2>", why);
    request->send(200, "text/html; charset=utf-8", msg);
    restart_cause = CW_SAVE;         // v3.5.2
    restart_at = millis() + 1500UL;  // v3.5.1: herstart vanuit loop()
  } else {
    settings_apply_req = true;       // v3.23: loop() past toe, zonder herstart
    request->send(200, "text/html; charset=utf-8",
      "<meta charset='utf-8'><h2 style='text-align:center;padding:50px;color:#080;'>Toegepast &mdash; zonder herstart.</h2>"
      "<script>setTimeout(()=>location.href='/settings',1200);</script>");
  }
});  // einde save_settings





  // === FACTORY RESET VIA WEB ===
  server.on("/factory_reset", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_OTHER);  // v3.3
    request->send(200, "text/html", "<h2 style='color:#f00'>Factory reset uitgevoerd!<br>Rebooting...</h2>");
    preferences.clear();
    restart_cause = CW_OTHER;        // v3.5.2
    restart_at = millis() + 1500UL;  // v3.5.1: herstart vanuit loop()
  });

  // v2.4 FIX 7: Crash-log wissen via webUI
  server.on("/clear_crash_log", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_OTHER);  // v3.3
    Preferences crashPrefs;
    crashPrefs.begin("crash-log", false);
    crashPrefs.putUInt("count", 0);
    crashPrefs.putString("reason", "geen");
    crashPrefs.remove("h1"); crashPrefs.remove("h2"); crashPrefs.remove("h3");  // v3.3
    crashPrefs.end();
    Serial.println("[CRASH-LOG] Gewist via webUI");
    request->redirect("/settings");
  });

  // === RESCAN DS18B20 BUS (v1.3) ===
  // v2.4 FIX 5: scanDS18B20() + readDS18B20temps() bevatten delay(750) — NOOIT aanroepen
  // vanuit een AsyncWebServer handler (blokkeert AsyncTCP-taak 750ms → crashes bij gelijktijdige requests).
  // Oplossing: vlag zetten, loop() voert de scan uit, response geeft een wacht-pagina die daarna redirect.
  server.on("/rescan_ds", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_OTHER);  // v3.3
    rescan_ds_requested = true;
    request->send(200, "text/html; charset=utf-8",
      "<h2 style='text-align:center;padding:30px;color:#336699;'>"
      "🔍 Rescan gestart...<br><br>"
      "<a href='/settings' style='color:#336699;'>← Terug naar Settings</a>"
      "</h2>"
      "<script>setTimeout(()=>location.href='/settings',2500);</script>");
  });

  // v3.22: /ds_forget?i=n — één sensor vergeten (enkel "geen antwoord" en niet de kamersensor); uitgevoerd in loop()
  server.on("/ds_forget", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_OTHER);
    int n = request->hasParam("i") ? request->getParam("i")->value().toInt() : -1;
    if (n < 0 || n >= ds_count || n == ds_primary || !isnan(temp_ds_arr[n])) {
      request->send(400, "text/plain; charset=utf-8", "Niet vergeten: enkel een sensor die niet antwoordt en niet de kamersensor is.");
      return;
    }
    ds_forget_req = n;
    request->send(200, "text/html; charset=utf-8",
      "<h2 style='text-align:center;padding:30px;color:#336699;'>Sensor vergeten...</h2>"
      "<script>setTimeout(()=>location.href='/settings',1500);</script>");
  });

  // v3.4.5: ongebruikte NVS-naamruimtes wissen — uitgevoerd in loop(), daarna herstart
  server.on("/nvs_cleanup", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_OTHER);
    nvs_cleanup_requested = true;
    request->send(200, "text/html; charset=utf-8",
      "<h2 style='text-align:center;padding:30px;color:#336699;'>NVS wordt opgeruimd, daarna herstart de controller.<br><br>"
      "<a href='/settings' style='color:#336699;'>&larr; Terug naar Settings</a></h2>"
      "<script>setTimeout(()=>location.href='/settings',12000);</script>");
  });

  // v3.4: SCD41 kalibreren in buitenlucht (FRC op scd_ref, v3.6.3) — uitgevoerd in loop(), niet hier
  server.on("/scd_frc", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_OTHER);
    const char* msg;
    if (!co2_enabled)        msg = "SCD41 staat uit in de instellingen.";
    else if (!scd_ok)        msg = "SCD41 antwoordt niet: kalibratie niet mogelijk.";
    else if (millis() - scd_started_ms < 180000UL) msg = "Nog geen 3 minuten aan het meten: wacht even en probeer opnieuw.";
    else { scd_frc_requested = true; msg = "Kalibratie gestart. Resultaat over enkele seconden in Diagnose."; }
    char page[400];
    snprintf(page, sizeof(page),
      "<h2 style='text-align:center;padding:30px;color:#336699;'>%s<br><br>"
      "<a href='/settings' style='color:#336699;'>&larr; Terug naar Settings</a></h2>"
      "<script>setTimeout(()=>location.href='/settings',4000);</script>", msg);
    request->send(200, "text/html; charset=utf-8", page);
  });



  // === SET COLOR HANDLER ===
  server.on("/setcolor", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_COLOR);  // v3.3
    if (request->hasParam("r")) {
      neo_r = constrain(request->getParam("r")->value().toInt(), 0, 255);
      preferences.putUChar(NVS_NEO_R, neo_r);
    }
    if (request->hasParam("g")) {
      neo_g = constrain(request->getParam("g")->value().toInt(), 0, 255);
      preferences.putUChar(NVS_NEO_G, neo_g);
    }
    if (request->hasParam("b")) {
      neo_b = constrain(request->getParam("b")->value().toInt(), 0, 255);
      preferences.putUChar(NVS_NEO_B, neo_b);
    }
    request->send(200, "text/plain", "OK");
  });




  // Handler voor Instelbare fade duration (slider)
  server.on("/set_fade_duration", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_OTHER);  // v3.3
  if (request->hasParam("duration")) {
    fade_duration = request->getParam("duration")->value().toInt();
    fade_duration = constrain(fade_duration, 1, 10);
    preferences.putInt(NVS_FADE_DURATION, fade_duration);  // direct opslaan
    updateFadeInterval();
  }
  request->send(200, "text/plain", "OK");
  });

  // v2.16: Licht-aan tijd slider (0-30 min + 5s overtime)
  server.on("/set_light_on_min", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_OTHER);  // v3.3
    if (request->hasParam("mins")) {
      light_on_min = request->getParam("mins")->value().toInt();
      light_on_min = constrain(light_on_min, 0, 30);
      preferences.putInt(NVS_LIGHT_ON_MIN, light_on_min);
    }
    request->send(200, "text/plain", "OK");
  });


  // Slider Heating setpoint (wijzig alleen setpoint, geen mode-switch)
  server.on("/set_setpoint", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_SETPOINT);  // v3.3
  if (request->hasParam("setpoint")) {
    heating_setpoint = request->getParam("setpoint")->value().toInt();
    heating_setpoint = constrain(heating_setpoint, sp_min, 30);   // v3.8: minimum setpoint
    preferences.putInt(NVS_CURRENT_SETPOINT, heating_setpoint);  // direct opslaan
  }
  request->send(200, "text/plain", "OK");
  });


  // Slider Ventilation %
  server.on("/set_vent", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_OTHER);  // v3.3
    if (request->hasParam("vent")) {
      vent_percent = request->getParam("vent")->value().toInt();
      vent_percent = constrain(vent_percent, 0, 100);
    }
    request->send(200, "text/plain", "OK");
  });


  // Toggle Thuis/Uit
  server.on("/toggle_home", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_HOME);  // v3.3
    home_mode = 1 - home_mode; // Toggle tussen 0 en 1
    preferences.putInt(NVS_HOME_MODE_STATE, home_mode);  // direct opslaan
    request->send(200, "text/plain", "OK");
  });

  // v2.11: Direct set Thuis/Uit via dashboard broadcast (/set_home?v=0 of ?v=1)
  // Zelfde NVS-key als toggle_home — beide endpoints zijn volledig compatibel
  server.on("/set_home", HTTP_GET, [](AsyncWebServerRequest *request) {
    crumbW(CW_HOME);  // v3.3
    if (request->hasParam("v")) {
      home_mode = constrain(request->getParam("v")->value().toInt(), 0, 1);
      preferences.putInt(NVS_HOME_MODE_STATE, home_mode);
    }
    request->send(200, "text/plain", "OK");
  });

  Serial.println("Commando: typ 'reset_nvs' in serial monitor voor factory reset");

  // Afsluiting webserver (alle handlers hiervoor!)






  server.begin();
  Serial.printf("HTTP server gestart op http://%s\n", WiFi.localIP().toString().c_str());
  Serial.printf("\n=== Setup klaar ===\n");
  Serial.printf("Free heap     : %d%% (%d bytes)\n", (ESP.getFreeHeap() * 100) / ESP.getHeapSize(), ESP.getFreeHeap());
  Serial.printf("Largest block : %d KB\n", ESP.getMaxAllocHeap() / 1024);
}

unsigned long lastSerial = 0;
unsigned long last_slow = 0;








void loop() {
  crumb_up_s = millis() / 1000;   // v3.3

  // WiFi status bewaken — herverbinden bij verlies
  crumbL(CL_WIFI);
  // v3.6: zelf blijven herverbinden, nood-AP sluiten, mDNS herstarten, laatste redmiddel herstart
  if (wifi_configured) {
    if (WiFi.status() == WL_CONNECTED) {
      if (wifi_lost_since) {
        Serial.printf("[WiFi] Terug verbonden na %lu s\n", (millis() - wifi_lost_since) / 1000);
        wifi_lost_since = 0;
      }
      if (ap_rescue) {
        Serial.println("[WiFi] Router terug → nood-AP gesloten");
        dnsServer.stop();
        WiFi.softAPdisconnect(true);
        WiFi.mode(WIFI_STA);
        WiFi.setSleep(false);
        ap_rescue = false;
      }
      if (wifi_got_ip) { wifi_got_ip = false; startMdns(); checkStaticDns(); }
      { static unsigned long last_dns_check = 0;   // v3.13
        if (millis() - last_dns_check > 60000UL) { last_dns_check = millis(); checkStaticDns(); } }
    } else {
      if (!wifi_lost_since) {
        wifi_lost_since = millis();
        wifi_last_try = millis();
        Serial.println("[WiFi] Verbinding verloren — blijft proberen");
      }
      // v3.13: zit er iemand op het nood-AP (bv. instellingen invullen), dan niet naar de router zoeken
      bool visitor = ap_rescue && WiFi.softAPgetStationNum() > 0;
      if (visitor && !rescue_paused) {
        rescue_paused = true;
        WiFi.setAutoReconnect(false);
        WiFi.disconnect(false);
        Serial.println("[WiFi] Bezoeker op het nood-AP -> zoeken naar de router gepauzeerd");
      } else if (!visitor && rescue_paused) {
        rescue_paused = false;
        WiFi.setAutoReconnect(true);
        WiFi.begin(wifi_ssid, wifi_pass);
        wifi_last_try = millis();
        Serial.println("[WiFi] Nood-AP leeg -> router opnieuw zoeken");
      }
      if (!rescue_paused && millis() - wifi_last_try >= WIFI_RETRY_MS) {
        wifi_last_try = millis();
        Serial.printf("[WiFi] Opnieuw verbinden (al %lu s weg)\n", (millis() - wifi_lost_since) / 1000);
        WiFi.reconnect();
      }
      if (millis() - wifi_lost_since >= WIFI_RESTART_MS && WiFi.softAPgetStationNum() == 0) {
        Serial.println("[WiFi] 15 min zonder verbinding → herstart");
        kwhSave();   // v3.20
        crumbL(CL_WIFILOST);
        crumbW(CW_NONE);
        Serial.flush();
        ESP.restart();
      }
    }
  }

  if (ap_mode_active || ap_rescue) {
    dnsServer.processNextRequest();
  }

  crumbL(CL_SERIAL);
  handleSerialCommands();

  crumbL(CL_FADE);
  updateFades();
  if (fx_apply_req) {   // v3.8b.1: nieuwe strookinstellingen toepassen (uit /set_fx)
    fx_apply_req = false;
    FxCfg old = fx;
    fx = fx_new;
    if (fx.len != old.len) {   // v3.10: lengte live aanpassen; overschot zwart
      int oldTotal = pixels_num + old.len, newTotal = pixels_num + fx.len;
      if (oldTotal > newTotal) { for (int i = newTotal; i < oldTotal; i++) pixels.setPixelColor(i, 0); pixels.show(); }
      pixels.updateLength(newTotal);
      pixels.clear();   // alles opnieuw tekenen: gewone pixels via de fade-engine
      for (int i = 0; i < pixels_num; i++) { currR[i] = currG[i] = currB[i] = 0; startR[i] = startG[i] = startB[i] = 0; fade_progress[i] = 0.0f; }
      pixels.show();
      fx_level = 0.0f;
    }
    Serial.printf("[FX] strook %u px, effect %s\n", fx.len, fxEffName(fx.eff));
  }
  crumbL(CL_LDR);
  updateLdr();      // v3.9: LDR elke 2 s
  updateEffect();   // v3.8b
  // v3.8b: DS18B20-conversie klaar? (niet-blokkerend, 750 ms na de start)
  if (ds_conv_pending && millis() - ds_conv_ms >= 750) { crumbL(CL_DS); dsReadResults(); }

  crumbL(CL_PIR);

  // PIR op 3.3V: beweging = LOW → rising edge van HIGH naar LOW
  static bool last1 = HIGH, last2 = HIGH;
  bool p1 = digitalRead(PIR_MOV1);
  bool p2 = digitalRead(PIR_MOV2);

  if (!p1 && last1) { 
    mov1_off_time = millis() + lightOnDuration();
    pushEvent(mov1Times, MOV_BUF_SIZE);
    mov1_triggers = countRecent(mov1Times, MOV_BUF_SIZE);  // v2.18: direct update, niet wachten op 60s
  }
  if (!p2 && last2) { 
    mov2_off_time = millis() + lightOnDuration();
    pushEvent(mov2Times, MOV_BUF_SIZE);
    mov2_triggers = countRecent(mov2Times, MOV_BUF_SIZE);  // v2.18: direct update
  }

  last1 = p1; last2 = p2;





  handleDayNightSources();   // v3.24: klok en ACCESS (enkel bij bron zonklok/ACCESS)
  // NeoPixel aansturing — gesaneerd & deterministisch
  crumbL(CL_PIXLOGIC);

  {  // v3.8a: per pixel volgens de modus
    bool dark = is_dark;   // v3.9: LDR elke 2 s met hysterese (was: waarde van de laatste minuutmeting)
    bool lnight = lampNight();   // v3.24: nacht voor het nachtlampje (bron dag/nacht)
    if (last_dark_state != (int)lnight) {           // overgang dag/nacht → handmatige omschakeling nachtlampjes vervalt
      if (last_dark_state != -1) for (int i = 0; i < pixels_num; i++) if (pxEff(i) == PXM_NIGHT) px_ovr[i] = 0;
      if (last_dark_state != -1 && fxEff() == PXM_NIGHT) fx_ovr = 0;   // v3.8b
      last_dark_state = lnight;
    }
    int m1 = 0, m2 = 0;
    if (hasFx()) {   // v3.8b/v3.10: effectstrook als één lamp (index FXI)
      uint8_t m = fxEff();
      bool on;
      if (m == PXM_MOV1 || m == PXM_MOV2) {
        unsigned long off = (m == PXM_MOV1) ? mov1_off_time : mov2_off_time;
        if (bed == 1) on = false; else if (px_ovr[FXI]) on = true; else on = dark && (millis() < off);
        if (on) { if (m == PXM_MOV1) m1 = 1; else m2 = 1; }
      } else if (m == PXM_NIGHT) {
        on = fx_ovr ? fx_ovr_on : (lnight && bed != 1);   // v3.24
      } else {
        on = pixel_on[FXI];
      }
      fx_on = on;
      pixel_on[FXI] = on;   // t toont de strook
    }
    for (int i = 0; i < pixels_num; i++) {
      if (inFx(i)) continue;   // v3.8b: strook via updateEffect()
      uint8_t m = pxEff(i);
      bool on;
      if (m == PXM_MOV1 || m == PXM_MOV2) {
        unsigned long off = (m == PXM_MOV1) ? mov1_off_time : mov2_off_time;
        if (bed == 1)        on = false;
        else if (px_ovr[i])  on = true;                       // altijd aan
        else                 on = dark && (millis() < off);   // automatisch: beweging in het donker
        if (on) { if (m == PXM_MOV1) m1 = 1; else m2 = 1; }
      } else if (m == PXM_NIGHT) {
        on = px_ovr[i] ? px_ovr_on[i] : (lnight && bed != 1);   // v3.24
      } else {
        on = pixel_on[i];
      }
      pixel_on[i] = on;   // <<< SYNC UI
      uint8_t r, g, b; pxRGB(i, r, g, b);
      setTargetColor(i, on ? r : 0, on ? g : 0, on ? b : 0);
    }
    mov1_light = m1;
    mov2_light = m2;
  }
  plugFollow();   // v3.26: stopcontacten volgen hun lamp










  // Thermostaat pinlezing + verwarmingslogica — buiten 60s-gate voor snelle respons
  // v2.21: altijd AUTO — setpoint + dauwpuntbeveiliging (heating_mode verwijderd)
  crumbL(CL_HEAT);
  tstat_on = !digitalRead(TSTAT_PIN);
  // v3.8: effectief setpoint + echte hysterese (zoals de Sjalay)
  bool  dew_active = dew_prot_en && humi_ok;
  float dew_target = dew + dew_safety_margin;
  dew_raises   = dew_active && dew_target > (float)heating_setpoint;
  eff_setpoint = dew_raises ? dew_target : (float)heating_setpoint;
  float effective_setpoint = eff_setpoint;   // voor de seriële uitvoer
  static bool heat_state = false, dew_state = false;
  float h2 = heat_hyst / 2.0f;
  if (room_temp_ok) {
    if (room_temp < eff_setpoint - h2) heat_state = true;
    else if (room_temp > eff_setpoint + h2) heat_state = false;
    if (dew_active) {
      if (room_temp < dew_target - h2) dew_state = true;
      else if (room_temp > dew_target + h2) dew_state = false;
    } else dew_state = false;
  }
  if (home_mode == 1 && tstat_enabled) {
    heating_on = (tstat_on || dew_state) ? 1 : 0;   // Thuis + hardware TSTAT → volg hardware, plus dauwpuntbeveiliging
  } else {
    if (room_temp_ok) {
      heating_on = heat_state ? 1 : 0;
    } else {
      // v3.5: VORSTBEVEILIGING — geen geldige temperatuur → FROST_ON_MIN minuten per uur aan
      // v3.8.1: niet in de eerste 3 min na de opstart; ritme telt vanaf het begin van de storing
      if (millis() < FROST_GRACE_MS) {
        heating_on = 0;
      } else {
        if (frost_since == 0) frost_since = millis();
        heating_on = (((millis() - frost_since) / 60000UL) % 60UL < FROST_ON_MIN) ? 1 : 0;
      }
    }
  }
  if (room_temp_ok && room_temp >= 30.0f) heating_on = 0;   // v3.8: veiligheid, altijd voorrang
  if (room_temp_ok) frost_since = 0;                          // v3.8.1: storing voorbij
  if (ap_mode_active) heating_on = 0;   // v3.4: in AP-mode geen metingen → ook geen verwarmingsvraag

  // v2.4 FIX 5: Rescan DS18B20 vanuit loop() (async-safe — delay(750) is hier WDT-safe)
  if (rescan_ds_requested) {
    crumbL(CL_DSSCAN);
    rescan_ds_requested = false;
    scanDS18B20();
    readDS18B20temps();
    Serial.printf("[RESCAN] DS18B20: %d sensor(s) geregistreerd\n", ds_count);
  }
  if (settings_apply_req) { settings_apply_req = false; applyLiveSettings(); }   // v3.23
  if (ds_forget_req >= 0) {   // v3.22
    int n = ds_forget_req; ds_forget_req = -1;
    dsForget(n);   // zelfde taak als dsReadResults(): geen botsing (de conversie zelf is een broadcast)
  }

  kwhTick();   // v3.20

  // v3.5.1: geplande herstart (na geslaagde OTA of /reboot)
  if (restart_at && (long)(millis() - restart_at) >= 0) {
    if (restart_cause) crumbW(restart_cause);   // v3.5.2: echte oorzaak in de herstartgeschiedenis
    kwhSave();                                  // v3.20
    Serial.println("[RESTART] Geplande herstart");
    Serial.flush();
    ESP.restart();
  }

  // v3.4.5: NVS opruimen op vraag, daarna herstart
  if (nvs_cleanup_requested) {
    nvs_cleanup_requested = false;
    kwhSave();   // v3.20
    crumbL(CL_NVS);
    nvsCleanup();
    delay(500);
    ESP.restart();
  }

  // v3.4: SCD41 — elke 5 s kijken of er een nieuwe meting is; kalibratie op vraag
  if (co2_enabled) {
    crumbL(CL_CO2);
    if (scd_frc_requested) {
      scd_frc_requested = false;
      scdForcedRecalibration();
    }
    scdPoll();
  }

  crumbL(CL_IDLE);
  if (millis() - last_slow < 60000) return;
  last_slow = millis();
  uptime_sec = millis() / 1000;

  // v2.20 FIX 1: Heap-bewaking — schrijf naar NVS als largest block < 25 KB
  // Max 1x per low-heap episode — voorkomt feedback loop (elke begin()/end() alloceert NVS-buffer)
  {
    uint32_t lb = ESP.getMaxAllocHeap();
    static bool crash_logged_this_episode = false;
    if (lb < 25000 && !crash_logged_this_episode) {
      crumbL(CL_NVS);
      crash_logged_this_episode = true;
      Preferences crashPrefs;
      crashPrefs.begin("crash-log", false);
      uint32_t cnt = crashPrefs.getUInt("count", 0) + 1;
      crashPrefs.putUInt("count", cnt);
      char reason[48];
      snprintf(reason, sizeof(reason), "heap %uKB @ %lus", lb/1024, (unsigned long)uptime_sec);
      crashPrefs.putString("reason", reason);
      crashPrefs.end();
      Serial.printf("[HEAP] ⚠️  Largest block %u KB — crash-log geschreven (#%u)\n", lb / 1024, cnt);
    } else if (lb >= 25000) {
      crash_logged_this_episode = false;  // reset voor volgende episode
    }
  }



  // v3.4: geen sensormetingen in AP-mode (eerste installatie: /settings moet vlot reageren)
  if (ap_mode_active) return;

  // Sensoren
  crumbL(CL_DHT);
  // v3.7: DHT22 — laatste geldige meting blijft 5 min bruikbaar; vocht valt terug op de SCD41
  {
    float t, h;
    if (dhtRead22(t, h) && tempValid(t) && h >= 0.0f && h <= 100.0f) {
      dht_t_last = t; dht_h_last = h; dht_last_ok_ms = millis(); dht_err_run = 0;
    } else {
      dht_err_run++;
    }
    bool dht_fresh = dht_last_ok_ms && (millis() - dht_last_ok_ms <= DHT_STALE_MS);
    temp_dht = dht_fresh ? dht_t_last : NAN;
    if (dht_fresh) {
      humi = dht_h_last; humi_src = "DHT22"; humi_ok = true;
      dew = calculateDewPoint(temp_dht, humi);
    } else if (co2_enabled && scd_ok && scd_humi > 0 && tempValid(scd_temp)) {
      humi = scd_humi; humi_src = "SCD41"; humi_ok = true;
      dew = calculateDewPoint(scd_temp, humi);
    } else {
      humi = NAN; humi_src = ""; humi_ok = false; dew = 0;
    }
  }
  crumbL(CL_DS);
  if (!ds_conv_pending) dsStartConversion();   // v3.8b: uitlezen 750 ms later, zonder de lus stil te leggen
  
  crumbL(CL_LDR);
  // v3.9: light_ldr en night komen nu uit updateLdr() (elke 2 s)
  crumbL(CL_ADC);
  adc_volt = adc_enabled ? readGenericAdc() : NAN;   // v3.5.2: Generic ADC op GP3
  // v3.4: CO2 komt van de SCD41 (scdPoll hierboven, elke 5 s)
  // v3.9: night = is_dark (updateLdr)
  // bed blijft voorlopig hardcoded 0, tot toggle in webserver  


  crumbL(CL_REST);
  // v3.5: kamertemperatuur met terugval DS18B20 → DHT22 → SCD41; anders geen geldige temperatuur
  temp_melding[0] = '\0';  // v2.7: reset char[] zonder heap-alloc
  room_temp_ok = true;
  if (tempValid(temp_ds)) {
    room_temp = temp_ds;  room_temp_src = "DS18B20";
  } else if (tempValid(temp_dht)) {
    room_temp = temp_dht; room_temp_src = "DHT22";
    strlcpy(temp_melding, "DS18B20 defect - DHT22 gebruikt", sizeof(temp_melding));
  } else if (co2_enabled && scd_ok && tempValid(scd_temp) && scd_temp != 0.0f) {
    room_temp = scd_temp; room_temp_src = "SCD41";
    strlcpy(temp_melding, "DS18B20 en DHT22 defect - SCD41 gebruikt", sizeof(temp_melding));
  } else {
    room_temp = NAN; room_temp_ok = false; room_temp_src = "";
    if (millis() < FROST_GRACE_MS) strlcpy(temp_melding, "Wacht op eerste meting", sizeof(temp_melding));   // v3.8.1
    else strlcpy(temp_melding, "Geen geldige temperatuur - vorstbeveiliging", sizeof(temp_melding));
  }
  // v3.5: dauwpuntalarm met de kamertemperatuur (was enkel de DS18B20); dew = 0 als de DHT22 ongeldig is
  dew_alert = (room_temp_ok && humi_ok && room_temp < dew) ? 1 : 0;   // v3.7: vocht van DHT22 of SCD41


  // Ventilation logica — v2.21: CO2-gestuurd als sensor leest, anders slider-waarde bewaren
  if (co2_enabled && co2 > 0) {
    vent_percent = map(constrain(co2, co2_vent_lo, co2_vent_hi), co2_vent_lo, co2_vent_hi, 0, 100);  // v3.4.3: instelbaar
  }
  // co2 = 0 of uitgeschakeld → vent_percent blijft op slider-waarde



  mov1_triggers = countRecent(mov1Times, MOV_BUF_SIZE);
  mov2_triggers = countRecent(mov2Times, MOV_BUF_SIZE);




  // Serial rapport (elke 15s, alleen als serial_verbose aan)
    if (serial_verbose && !ap_mode_active && millis() - lastSerial > (unsigned long)(serial_interval * 1000)) {
    lastSerial = millis();

    // v2.7: Serial rapport zonder String-allocaties (upper_room, divider, concatenaties → char[]/printf)
    char upper_room[32];
    snprintf(upper_room, sizeof(upper_room), "%s", room_id);
    for (int k = 0; upper_room[k]; k++) upper_room[k] = toupper((unsigned char)upper_room[k]);
    char uptime_buf[12];
    snprintf(uptime_buf, sizeof(uptime_buf), "%lu", (unsigned long)uptime_sec);
    Serial.printf("\n%s \xe2\x80\x93 %s s\n", upper_room, uptime_buf);  // "–" UTF-8
    int div_len = strlen(upper_room) + strlen(uptime_buf) + 5;
    for (int k = 0; k < div_len; k++) Serial.print("\xe2\x94\x80");  // "─" UTF-8
    Serial.println();
    Serial.printf("DHT22 Temp2          : %.2f °C\n", temp_dht);
    Serial.printf("DHT22 Humidity       : %.1f %%\n", humi);
    Serial.printf("Dauwpunt             : %.1f °C\n", dew);
    Serial.printf("DewAlert (Temp2<Dew) : %s\n", dew_alert ? "JA" : "NEE");
    Serial.printf("DS18B20 Temp1        : %.2f °C\n", temp_ds);
    Serial.printf("Room temp            : %.1f °C (%s) %s\n", room_temp, room_temp_src, temp_melding);
    Serial.printf("Heating setpoint     : %d °C\n", heating_setpoint);
    Serial.printf("Thuis/Uit modus      : %s\n", home_mode ? "Thuis" : "Uit");
    if (tstat_enabled) {
      Serial.printf("Hardware thermostaat : %s\n", tstat_on ? "AAN" : "UIT");
    }
    Serial.printf("Effective setpoint   : %.1f °C\n", effective_setpoint);
    Serial.printf("Heating aan          : %s\n", heating_on ? "JA" : "NEE");
    if (co2_enabled) {
      Serial.printf("CO₂ (SCD41)          : %d ppm%s\n", co2, scd_ok ? "" : "  (sensor ontbreekt)");
      Serial.printf("SCD41 temp / vocht   : %.1f °C / %d %%\n", scd_temp, scd_humi);
    }
    Serial.printf("Ventilatie snelheid %%         : %d %%\n", vent_percent);
    Serial.printf("LDR (licht=100)      : %d\n", light_ldr);
    Serial.printf("MOV1 PIR trig/min    : %d\n", mov1_triggers);
    if (mov2_enabled) {
      Serial.printf("MOV2 PIR trig/min    : %d\n", mov2_triggers);
    }
    Serial.printf("MOV1 PIR licht aan   : %s\n", mov1_light ? "JA" : "NEE");
    if (mov2_enabled) {
      Serial.printf("MOV2 PIR licht aan   : %s\n", mov2_light ? "JA" : "NEE");
    }
    Serial.printf("Night mode (donker)  : %s\n", night ? "JA" : "NEE");
    Serial.printf("Bed switch           : %s\n", bed ? "AAN" : "UIT");
    if (adc_enabled) {
      Serial.printf("Generic ADC (GP3)    : %.2f V  (%s)\n", adc_volt, adc_name[0] ? adc_name : "zonder bijnaam");
    }
    Serial.printf("NeoPixel RGB         : %d, %d, %d\n", neo_r, neo_g, neo_b);
    Serial.printf("Dim snelheid (s)     : %d s\n", fade_duration);
    

    Serial.print("Pixel modi (0-3)     : ");   // v3.8a: 0 manueel, 1 MOV1, 2 MOV2, 3 nachtlampje
    for (int i = 0; i < pixels_num; i++) Serial.print((int)pxEff(i));
    Serial.println();


    Serial.printf("Pixels on (0-%d)      : ", pixels_num - 1);
      for (int i = 0; i < pixels_num; i++) {
        Serial.print(pixel_on[i] ? "1" : "0");
      }
    Serial.println();
    Serial.printf("WiFi RSSI            : %d dBm\n", WiFi.RSSI());
    Serial.printf("WiFi kwaliteit       : %d %%\n", constrain(2 * (WiFi.RSSI() + 100), 0, 100));
    Serial.printf("Free heap            : %d %%\n", (ESP.getFreeHeap() * 100) / ESP.getHeapSize());
    Serial.println("─────────────────────────────────────\n");
  }

}
