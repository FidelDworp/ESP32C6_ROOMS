# ESP32C6_ROOMS — Zarlar ROOM-controllers

Room-controllers van het Zarlar-thuisautomatiseringssysteem (Zarlardinge): een ESP32-C6 op het Zarlar shield, met **één sketch voor alle kamers**. Kamernaam, pixels en opties stel je per controller in via `/settings` (bewaard in NVS).

- **Wat er in een room zit (en wat niet):** [`docs/ROOM_STANDAARD.md`](docs/ROOM_STANDAARD.md). Eerst lezen.
- **Ombouw per room, B&B in detail:** [`docs/aansluitingen.md`](docs/aansluitingen.md).
- **Nieuw gesprek met Claude:** [`docs/ROOMS_OVERDRACHT.md`](docs/ROOMS_OVERDRACHT.md).
- **Systeembreed:** [Master-overnamedocument](https://github.com/FidelDworp/Zarlardinge-Home-Automation/blob/main/docs/Zarlar_Master_Overnamedocument.md) §7 (ROOM).

## Status (28 november 2026)

| | |
|---|---|
| **Sketch** | **v3.13** — map `ESP32_C6_ROOM/`, klaar om te uploaden: `bin/ESP32_C6_ROOM_v3.12.ino.bin`, daarna `v3.13` (na elkaar testen); v3.11 = terugval. Nieuw bord: `bin/ESP32_C6_ROOM_v3.13_VOLLEDIG.bin` |
| **Controller vervangen** | Stappenplan voor Maarten: [`docs/CONTROLLER_VERVANGEN.md`](docs/CONTROLLER_VERVANGEN.md) (firmware via de browser, configbestand terugzetten) |
| **Draait op** | room80: `192.168.0.80` · `http://eetplaats.local/` — testbord met alle sensoren, rij R-EETPL op de Dashboard-matrix |
| **Volgende room** | B&B (`.75`, R-BandB), in montage |
| **Apple Home** | Via de RPi-bridge (`matterbridge-zarlar`), toestel "Eetplaats". Geen Matter op de ESP32 |
| **Logging** | Het Dashboard (`.60`) haalt `/json` op en post **elke 5 min** naar de Sheet "R-ROOMS Log". De room post zelf niets. Een nieuwe room verschijnt pas in de Sheet als hij op het Dashboard → `/settings` op **actief** staat |
| **Portal (RPi)** | `192.168.0.50:3000` gebruikt `/json`, `/capabilities`, `/toggle_pixel_mode`, `/toggle_pixel`, `/setcolor`, `/set_home` |

## Wat de sketch doet

- **Temperatuur:** DS18B20 (max. 6, één primair), terugval op DHT22 en daarna SCD41; zonder geldige meting vorstbeveiliging (15 min per uur verwarmen). Geldig bereik −10…40 °C.
- **Verwarming:** effectief setpoint = max(setpoint, dauwpunt + marge) als de dauwpuntbeveiliging aan staat; hysterese (standaard 1,0 °C); altijd uit vanaf 30 °C; bij Thuis + thermostaatcontact volgt hij de thermostaat of de dauwpuntbeveiliging.
- **Ventilatie:** volgens CO2 van de SCD41 (0 % bij 600, 100 % bij 1200 ppm, instelbaar).
- **Pixels:** per pixel manueel, beweging MOV1/MOV2 of nachtlampje, eigen kleur optioneel; bed-modus houdt beweging- en nachtlampjes uit. Max. 20 gewone pixels, daarna één **effectstrook** van 0–300 pixels (vast, samen ademen, één voor één ademen, looplicht, regenboog, kleurwissel) met stroomgrens.
- **Generic ADC** op GP3 (IO2), in volt, met bijnaam en factor.
- **Betrouwbaarheid:** zelf herverbinden met WiFi, nood-AP zonder router (normale werking blijft), veilige OTA, herstartgeschiedenis met de laatste stap.

## Pagina's

| Adres | Voor wie | Inhoud |
|---|---|---|
| `/` | iedereen | **Landingspagina:** temperatuur met het echte doel en schuifbalk, 🔥 = verwarming vraagt warmte, een tegel per lamp (beweging: tik = automatisch ↔ altijd aan; nachtlampje: tik = handmatig), kleur, 🛏️ bed-modus, 🏠 thuis/weg |
| `/advanced` | FiDel | Alle metingen, overzicht van alle temperatuursensoren |
| `/settings` | FiDel | Instellingen + **Diagnose** (versie, herstarts met laatste stap, geheugen, WiFi, mDNS, SCD41, DHT22, OTA, NVS) |
| `/set_fx` | `/settings` | Effectstrook meteen toepassen en bewaren (sinds v3.8b.1) |
| `/update` | FiDel | OTA met voortgangsbalk; meldt "Terug online" en gaat naar `/advanced` |
| `/ver` | OTA-pagina | `versie\|uptime_s` |
| `/json` | Dashboard, Portal, RPi-bridge | Live-gegevens (zie hieronder) |

## Compileren en uploaden

**Arduino IDE:** ESP32C6 Dev Module · Flash Size **16 MB** · Partition: `partitions.csv` in de schetsmap (automatisch) · **USB CDC On Boot = Disabled** (anders foutmelding) · Core Debug Level None. Bibliotheken: ESPAsyncWebServer, AsyncTCP, OneWireNg, Adafruit NeoPixel, Sensirion I2C SCD4x (+ Sensirion Core). Geen DHT-bibliotheek (eigen uitlezing).

**USB:** voeding, eerste flash en seriële monitor (115200) via de poort **"UART"** van de devkit, nooit via "USB" (IO12/IO13 zijn shield-pinnen).

**Uploaden (OTA):** enkel `ESP32_C6_ROOM.ino.bin` (niet `.bootloader`, `.partitions` of `.merged`) op `http://<ip>/update`, of de `.bin` uit `bin/`.

**Van op afstand** (Mac via mobiele data + Tailscale; **niet** via de wifi in Nieuwpoort, die gebruikt ook 192.168.0.x). Download naar Downloads en upload via de OTA-pagina, of rechtstreeks met curl:
```
curl -L -o ~/Downloads/room.bin https://raw.githubusercontent.com/FidelDworp/ESP32C6_ROOMS/main/bin/ESP32_C6_ROOM_v3.11.ino.bin
ls -l ~/Downloads/room.bin
curl -F "update=@$HOME/Downloads/room.bin" http://192.168.0.80/update
```

**Nieuw bord zonder Arduino IDE:** `bin/…_VOLLEDIG.bin` (bootloader + partitietabel + firmware) op adres `0x0` via https://espressif.github.io/esptool-js/ in Chrome/Edge — zie [`docs/CONTROLLER_VERVANGEN.md`](docs/CONTROLLER_VERVANGEN.md).

**Config bewaren (v3.12):** `/settings` → "Configuratie bewaren" → **Downloaden** (`<kamer>_config_<datum>.json`, wachtwoorden als `***`) en in `bin/` zetten; **Terugzetten** op een nieuwe controller. Na elke wijziging in `/settings` opnieuw downloaden. Nieuwe NVS-sleutel in de sketch: één regel in `CFG_LABELS`.

**Nieuwe room of overstap van een oude sketch:** `/settings` → Diagnose → eenmaal "Ongebruikte NVS-gegevens wissen".

## `/json` (contract)

Keys en bedieningsadressen wijzigen alleen met uitdrukkelijk akkoord: Dashboard, Portal, RPi-bridge en Sheet hangen ervan af. Nieuwe keys komen achteraan.

| Key | Inhoud | Key | Inhoud |
|---|---|---|---|
| `a` | uptime (s) | `t` | stand per pixel (`P=0101…`), laatste teken = effectstrook (als die er is) |
| `b` | verwarming vraagt (0/1) | `u` | per pixel: 1 = altijd aan / handmatig |
| `c` | ingesteld setpoint (°C) | `v` | thuis (0/1) |
| `d` | thermostaatcontact (0/1) | `w`, `x` | MOV1/MOV2 triggers per min |
| `e` | DHT22-temp (°C of `null`) | `y`, `z` | een MOV1-/MOV2-pixel brandt |
| `f` | DS18B20 primair (°C of `null`) | `ac` | WiFi RSSI (dBm) |
| `g` | ventilatie (%) | `ad` | vrij geheugen (%) |
| `h` | vocht (%, DHT22, anders SCD41) | `ae`, `af` | grootste blok, laagste heap (KB) |
| `i` | dauwpunt (°C) | `ag` | aantal DS18B20 |
| `j` | dauwpuntalarm | `ah`–`aj`, `an`, `ao` | DS18B20 2–6 (°C of `null`) |
| `k` | CO2 (ppm, SCD41) | `ak` | effectief setpoint (°C) |
| `m` | LDR: 100 = licht, 0 = donker | `al`, `am` | SCD41-temp (°C), -vocht (%) |
| `o` | nacht (0/1) | `ar` | Generic ADC GP3 (V of `null`) |
| `p` | bed (0/1) | *gepland* | `ap`, `aq`, `as` = GP1, GP2, GP4 (v3.9) |
| `q`, `r`, `s` | kamerkleur RGB | | |

## Google Sheet

Sheet "R-ROOMS Log", tabblad **"Data"** (GAS v1.6, `GoogleScript/ROOM_GoogleScript.gs`): één rij per room per 5 min, kamerfilter in **C1**. Ontbrekende meting of `null` = lege cel.
- **Kolom N "Licht LDR":** vóór 22/11 21:07 = 100 donker, erna = 100 licht.
- **Script wijzigen:** Apps Script → Implementeren → Implementaties beheren → potlood → **Nieuwe versie** (nooit "Nieuwe implementatie": dan verandert de URL). Na een kolomwijziging `archiveerEnNieuweKoppen()` of `setupHeaders()` uitvoeren.

## Plan

**Spelregels:** één versie per stap · plan, dan code na GO · na elke flash testen (Sheet: geheugen en herstarts) · `/json` is een contract · README en versiekop bij elke stap bijwerken.

Versienummers lopen vanaf v3.9 gewoon door (v3.10, v3.11, …).

| # | Versie | Doel | Voor |
|---|---|---|---|
| 1 | **v3.9** | **LDR sneller:** elke 2 s lezen, uitgevlakt, donker met hysterese (+5) en 10 s stabiliteit → nachtlampjes en bewegingslampen reageren binnen ±10 s (was tot een minuut) — ✅ geflasht 26/11 | alle rooms |
| 2 | **v3.10** | **Lange effectstrook:** twee soorten pixels: **gewone pixels/Powerpixels (max. 20)**, met naam, modus en kleur, en daarna op dezelfde datalijn **één effectstrook van N pixels (0–300)**, zonder instellingen per pixel. Effecten: vast, samen ademen, één voor één ademen, looplicht, **regenboog**, **kleurwissel**; één kleur voor de strook, snelheid, helderheid, **max. stroom (A, standaard 4)** met automatische afzwakking; ±25 beelden/s bij lange stroken. `/json`: `t` en `u` krijgen één teken extra voor de strook (akkoord 26/11). room80 omgezet naar 5 gewone pixels + strook van 3 — ✅ geflasht 26/11 | B&B, BADK |
| 3 | **v3.11** | **/advanced + strooknaam:** schakelaar van nachtlampjes en manuele pixels toont of de lamp echt brandt (was omgekeerd); strookinstellingen live onder de strookrij (modus, effect, kleur, snelheid, helderheid, max. stroom); snelheid tot 60 s; `/capabilities` geeft de strooknaam achteraan → RPi-tab Lichten toont de echte namen — 🔨 gebouwd 26/11 | alle rooms |
| 4 | → | **B&B gaat live** (5 Powerpixels + strook van 12 treden; opstarten volgens `aansluitingen.md` §2.4) | B&B |
| 4b | ✅ **v3.12** | **Config-export `/config.json`** (idee Filip 28/11, zelfde plan als VAKANTIEHUIZEN v1.16): alle NVS-instellingen van `room-config` automatisch overlopen met `nvs_entry_find` en als JSON-download geven (`<kamer>_config_<datum>.json`), met label per sleutel in de volgorde van `/settings` (kleine labeltabel); geheimen (Wi-Fi-wachtwoord e.d.) als `"***"`; achter login/admin; knop "Config downloaden" op `/settings`. Enkel exporteren (terugzetten later). Doel: een defecte controller snel en juist vervangen. ±60 regels, geen extra RAM. Bewaren in de repo (map `config/`) | alle rooms |
| 4c | ✅ **v3.13** | **Netwerklessen** uit VAKANTIEHUIZEN: DNS-reserve 8.8.8.8 + regel DNS, setup als enkel AP, nood-AP zoekt niet naar de router zolang er een bezoeker is, geen SNTP (klok van de browser) | alle rooms |
| 5 | later | **Generieke I/O** op GP1 (IO12), GP2 (IO7), GP4 (IO18): per pin uit · digitale ingang · digitale uitgang · PWM, met bijnaam; `/json` `ap`, `aq`, `as`. Pas als er een toepassing is | alle rooms |
| 6 | later | **Pagina's apart** in `.h`-bestanden (`/update`, `/advanced`, `/settings`), met vaste `id` per veld i.p.v. zoeken op labeltekst. Onderhoud | alle rooms |
| 7 | — | **Uitrol:** elke Photon-room krijgt een ESP32 met deze sketch (na de B&B: BADK, INKOM, KEUKEN, WASPL, ZITPL) | |

## Versiegeschiedenis

| Versie | Datum | Wat |
|---|---|---|
| **v3.13** | 28/11 | **Netwerklessen:** vast IP met DNS router + 8.8.8.8 (nagekeken na verbinden en elke minuut), regel DNS op /advanced; setupmodus enkel AP; nood-AP pauzeert het zoeken naar de router zolang er iemand op zit; SNTP weg (datum/tijd in de kop van de browser) |
| **v3.12** | 28/11 | **Config bewaren en terugzetten:** `/config.json` (alle NVS-sleutels met label, volgorde van /settings, wachtwoorden `***`, blobs hex), `POST /config_restore` (type uit `CFG_LABELS`), blok "Configuratie bewaren" op /settings; `bin/…_VOLLEDIG.bin` + `docs/CONTROLLER_VERVANGEN.md` |
| v3.11 | 26/11 | /advanced: schakelaar nachtlampje = echte stand, strookinstellingen live onder de strookrij; snelheid tot 60 s; strooknaam in `/capabilities` |
| v3.10 | 26/11 | **Lange effectstrook:** max. 20 gewone pixels + strook 0–300 op dezelfde lijn, regenboog en kleurwissel, stroomgrens, lengte live; `t`/`u` één teken extra |
| v3.9 | 26/11 | LDR elke 2 s, donker met hysterese en 10 s stabiliteit (nachtlampjes reageren binnen ±10 s) |
| v3.8b.1 | 26/11 | Effectstrook live instellen (eigen formulier, `/set_fx`, geen herstart); instellingen via POST (strookvelden kwamen via GET nooit aan) |
| v3.8b | 26/11 | **Pixel-effecten:** effectstrook met 4 effecten, één tegel; DS18B20 niet-blokkerend (geen 0,75 s stilstand van de lus meer) |
| v3.8.1 | 26/11 | Vorstbeveiliging pas 3 min na de opstart (geen verwarmingsvraag meer bij een herstart), ritme telt vanaf het begin van de storing |
| v3.8a | 25/11 | **Pixelmodi** per pixel (manueel, beweging MOV1/MOV2, nachtlampje), eigen kleur per pixel; `u` één teken per pixel |
| v3.8 | 25/11 | **Verwarmingslogica zoals de Sjalay:** effectief setpoint `ak`, hysterese, dauwpuntbeveiliging aan/uit, minimum setpoint, 30 °C-veiligheid |
| v3.7–v3.7.1 | 25/11 | **Temperatuurbewaking:** max. 6 DS18B20's (`an`, `ao`), fouten per sensor, DHT22 5 min geldig, vocht valt terug op de SCD41, sensoroverzicht; SCD41-terugval ook op de landingspagina |
| v3.6–v3.6.3 | 22–25/11 | **WiFi robuuster + mDNS** (nood-AP met normale werking), OTA-voortgangspagina + `/ver`, paginatitels met de kamernaam, CO2-referentie SCD41 instelbaar (420 ppm) |
| v3.5–v3.5.3 | 20–22/11 | **Temperatuurveiligheid** (−10 °C, terugval, `null`, vorstbeveiliging), veilige OTA, opruimen (stof, zon, lichtstraal weg; Generic ADC `ar`), LDR omgekeerd (100 = licht) |
| v3.4–v3.4.5 | 9–11/11 | SCD41 via I2C (`al`, `am`), I2C op IO13 (USB CDC uit), ventilatie op CO2 instelbaar, eigen DHT22-uitlezing (einde van de watchdog-herstarts), NVS opruimen |
| v3.0–v3.3 | 3–7/11 | Matter weg (grootste vrije blok van ±30 naar ±245 KB), landingspagina, versie + diagnose, TSL2561 weg |

Details per versie staan in de kop van `ESP32_C6_ROOM.ino`.
