# ESP32C6_ROOMS — Zarlar ROOM-controllers

De room-controllers van de Zarlar-thuisautomatisering in Zarlardinge. Elke room heeft een ESP32-C6 op het Zarlar shield, en alle rooms gebruiken **één sketch**. Die regelt verwarming en ventilatie, bedient de lampen (pixels, Powerpixels en een effectstrook) en meet temperatuur, vocht, CO2, beweging en licht. Wat per room verschilt, zijn **keuzes in `/settings`**, geen aparte sketches. Apple Home loopt via de RPi-bridge. Het Dashboard logt elke 5 minuten naar de Google Sheet "R-ROOMS Log", die mailt als een kamer te koud, te vochtig of te benauwd wordt of niets meer stuurt.

## Stand (5/12/2026)

| Controller | Adres | Stand |
|---|---|---|
| **Eetplaats** (room80, testbord met alle sensoren) | `192.168.0.80` · http://eetplaats.local/ | **v3.21** |
| **Gastenkamer** | `192.168.0.75` | kast klaar 5/12, aansluiten en opstarten volgens [BANDB](docs/BANDB.md) |
| Badkamer · Inkom · Keuken · Wasplaats · Zitplaats | `.76` · `.77` · `.78` · `.79` · `.81` | nog op de Photon; overstap volgens [aansluitingen](docs/aansluitingen.md) |

**Firmware:** `bin/ESP32_C6_ROOM_v3.25.ino.bin` (OTA via `http://<ip>/update`), v3.24 als terugval (ook via OTA), `…_v3.25_VOLLEDIG.bin` voor een nieuw bord via de browser (**nooit** via OTA; vanaf v3.15 weigert `/update` het).

## Instellingen per room

Zoals ze nu in `/settings` staan. De volledige lijst staat in de configbestanden in `bin/`. Het Wi-Fi-wachtwoord staat bewust **niet** in deze publieke repo.

| Instelling (`/settings`) | Eetplaats | Gastenkamer (gepland) |
|---|---|---|
| Kamernaam · mDNS | `Eetplaats` · `eetplaats.local` | `B&B` |
| Vast IP | `192.168.0.80` | `192.168.0.75` |
| SCD41 · MOV2 · thermostaatcontact | ja · ja · ja (testbord) | ja · ja (trap) · ja |
| Generic ADC (GP3) | uit | uit |
| Setpoint standaard / minimum | 20 / 10 °C | nog te bepalen |
| Dauwpuntbeveiliging · marge · hysterese | aan · 2 °C · 1 °C | idem |
| Ventilatie op CO2 (0 % / 100 %) | 400 / 1200 ppm | idem |
| SCD41: ASC · offset · buitenlucht | aan · 4 °C · 420 ppm | idem, na kalibratie |
| LDR donker-drempel | 50 | nog te bepalen |
| Gewone pixels | 5: Pir 1 verlichting (MOV1), Pir 2 verlichting (MOV2), Muurspots zuid (MOV1), Staande lampen 1 (MOV2), Staande lampen 2 (nachtlampje) | 5 Powerpixels: 0 Leeslampjes, 1 Badkamer, 2 Tafelspot (manueel), 3 Bedlampjes + vloermat (nachtlampje), 4 Spanlampen (MOV1); eigen kleur wit |
| Effectstrook | 3 pixels (test) | 11 pixels "Podium pixels" |
| Vermogen per lamp (W bij vol aan) | 20 · 30 · 18 · 20 · 20, strook 60 (schattingen) | nog te meten per zekering |
| DS18B20 (rol) | 1 (kamer) | 1 (kamer) |

**DS18B20-meetpunten** (`/json` `ah`…`ao` = Sheet Tds2…Tds6, in de volgorde van de sensornummers, kamersensor overgeslagen): nog geen. Gepland: ZITPL collector vloerverwarming aanvoer/retour. De twee houtkachels (schuur en woning) worden op de ECO-boiler gemeten, waar ze in de boiler gaan.

## Documenten

| Document | Voor wie | Inhoud |
|---|---|---|
| [`docs/ROOM_STANDAARD.md`](docs/ROOM_STANDAARD.md) | FiDel, Maarten | **Wat er in een room zit** (en wat bewust niet): pinnen, opties, Powerpixels, generieke I/O, spelregels tegen feature creep |
| [`docs/BANDB.md`](docs/BANDB.md) | FiDel, Maarten | **Gastenkamer:** lichtkringen en Powerpixels, zekeringen, voedingen, montage- en opstartplan, ACCESS3 op hetzelfde bord, schema en foto's |
| [`docs/aansluitingen.md`](docs/aansluitingen.md) | FiDel | **Overstap van de andere Photon-rooms:** wat per room aangesloten wordt, ombouw, meten vóór aansluiten, nieuwe SCD41 |
| [`docs/CONTROLLER_VERVANGEN.md`](docs/CONTROLLER_VERVANGEN.md) | **Maarten**, iedereen | **Defecte controller vervangen**, zonder programmeerkennis (firmware via de browser, configbestand terugzetten) |
| [`docs/TECHNIEK.md`](docs/TECHNIEK.md) | FiDel, Claude | Compileren en OTA, pagina's, wat de sketch doet, `/json`-sleutels, Sheet en Apps Script, config bewaren, netwerk, geleerde lessen |
| [`docs/ROOMS_OVERDRACHT.md`](docs/ROOMS_OVERDRACHT.md) | Claude (nieuw gesprek) | Werkwijze, stand, **to-do** en wat nog te testen is |
| [`docs/VERSIEGESCHIEDENIS.md`](docs/VERSIEGESCHIEDENIS.md) | FiDel, Claude | Alle versies van de sketch en het Apps Script |
| `docs/Zarlar_Photon_inventaris_v3.xlsx` | FiDel | Bron: de Photon-sketches R1–R8 en hun pinnen |

Systeembreed: [`ZARLAR_OVERDRACHT.md`](https://github.com/FidelDworp/Zarlardinge-Home-Automation/blob/main/docs/ZARLAR_OVERDRACHT.md).

## Repo

| Map / bestand | Inhoud |
|---|---|
| `ESP32_C6_ROOM/` | sketch (`.ino`, versie in `ROOM_VERSION`), `landing.h` (landingspagina), `partitions.csv` (16 MB); rechtstreeks te openen in de Arduino IDE |
| `bin/` | firmware: laatste versie + terugval, `…_VOLLEDIG.bin` voor een nieuw bord, en per room het laatste **configbestand** (`<kamer>_config_<datum>.json`) |
| `GoogleScript/ROOM_GoogleScript.gs` | Apps Script **v1.11** voor de Sheet "R-ROOMS Log" |
| `tools/gen_protos.py` | hulpje om in de Claude-sessie te compileren (zie [TECHNIEK §1](docs/TECHNIEK.md#1-compileren-en-flashen)) |
| `docs/` | documentatie (tabel hierboven) |
