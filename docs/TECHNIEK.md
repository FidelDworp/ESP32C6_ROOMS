# Techniek — ROOM-sketch

Gemeenschappelijk voor alle rooms. Wat er in een room zit (pinnen, opties): [ROOM_STANDAARD](ROOM_STANDAARD.md).

## 1. Compileren en flashen

**Arduino IDE:** ESP32C6 Dev Module · Flash Size **16 MB** · Partition: `partitions.csv` in de schetsmap (automatisch, Custom) · **USB CDC On Boot = Disabled** (anders foutmelding) · Core Debug Level None. Bibliotheken: ESPAsyncWebServer, AsyncTCP, OneWireNg, Adafruit NeoPixel, Sensirion I2C SCD4x (+ Sensirion Core). Geen DHT-bibliotheek (eigen uitlezing).

**USB:** voeding, eerste flash en seriële monitor (115200) via de poort **"UART"** van de devkit, nooit via "USB" (IO12/IO13 zijn shield-pinnen).

**OTA:** enkel `ESP32_C6_ROOM.ino.bin` (of de `.bin` uit `bin/`) op `http://<ip>/update`. De pagina toont een voortgangsbalk, meldt "Terug online" en gaat naar `/advanced`. Een volledig bestand (`…_VOLLEDIG`, `.merged`, `.bootloader`, `.partitions`) kan via OTA het bord onopstartbaar maken: `/update` weigert het op naam en op inhoud (byte 32 = magic `0xABCD5432`), vóór er iets geschreven wordt. **Sinds v3.21** aanvaardt `/update` enkel ROOM-firmware: de herkenningstekst `ROOM_FW_ID` ("ZARLAR-ROOM-FW-ID") moet in het bestand staan, anders `Update.abort()` vóór `Update.end()` (de oude firmware blijft draaien). Gevolg: een ROOM-versie van vóór v3.21 kan niet meer via OTA teruggezet worden, enkel via USB. De app-beschrijving helpt hier niet: bij Arduino heeft elke sketch dezelfde projectnaam.

**Van op afstand** (Mac via mobiele data + Tailscale; **niet** via de wifi in Nieuwpoort, die gebruikt ook 192.168.0.x):
```
curl -L -o ~/Downloads/room.bin https://raw.githubusercontent.com/FidelDworp/ESP32C6_ROOMS/main/bin/ESP32_C6_ROOM_v3.26.ino.bin
ls -l ~/Downloads/room.bin
curl -H "Expect:" --max-time 300 -F "update=@$HOME/Downloads/room.bin" http://192.168.0.80/update
```
`-H "Expect:"` is nodig: zonder wacht curl op een akkoord van de controller en breekt de upload bij zwak Wi-Fi af ("Broken pipe", gastenkamer 14/12).

**Nieuw bord zonder Arduino IDE:** `bin/…_VOLLEDIG.bin` (bootloader + partitietabel + firmware) op adres `0x0` via https://espressif.github.io/esptool-js/ in Chrome/Edge, zie [CONTROLLER_VERVANGEN](CONTROLLER_VERVANGEN.md).

**Nieuwe room of overstap van een oude sketch:** `/settings` → Diagnose → eenmaal "Ongebruikte NVS-gegevens wissen".

**In een Claude-sessie** (arduino-cli zonder ctags): de map kopiëren, prototypes vóór de eerste functie zetten (`tools/gen_protos.py <in.ino> <out.ino>`), dan `arduino-cli compile --fqbn esp32:esp32:esp32c6:FlashSize=16M,PartitionScheme=custom,CDCOnBoot=default --build-property "runtime.tools.ctags.path=<lege map>"`. Structs en macro's staan daarom bovenaan de sketch. JavaScript in de pagina's nakijken met `node --check`; `…_VOLLEDIG.bin` = `.merged.bin` ingekort tot het einde van de firmware.

## 2. Pagina's en adressen

| Adres | Voor wie | Inhoud |
|---|---|---|
| `/` | iedereen | **Landingspagina:** temperatuur met het echte doel en schuifbalk, 🔥 = verwarming vraagt warmte, een tegel per lamp (beweging: tik = automatisch ↔ altijd aan; nachtlampje: tik = handmatig), kleur, 🛏️ bed-modus, 🏠 thuis/weg |
| `/advanced` | FiDel | Van boven naar onder: **Verwarming en ventilatie** (bediening, regeling) · **Verlichting** (schakelaar per lamp; onder de strookrij de live strookinstellingen) · **Metingen** (één tabel Temp/Vocht/CO₂/Status: Regeling, DHT22, SCD41, elke DS18B20, dauwpunt) · **Licht en beweging** (LDR, MOV1/MOV2 met triggers/min, GP3) · **Controller** |
| `/settings` | FiDel | Instellingen (POST; **Opslaan** past meteen toe, herstart enkel voor velden met "(herstart nodig)", v3.23), effectstrook, **Configuratie bewaren**, **Diagnose** (versie, herstarts met laatste stap, geheugen, WiFi, mDNS, SCD41, DHT22, OTA, NVS) |
| `/update` · `/ver` | FiDel · OTA-pagina | OTA · `versie\|uptime_s` |
| `/watt` | `/advanced` | Per lamp `W;kWh`, dan totaal W en kWh: `6.0;0.12,,1.2;0.03\|7.2\|0.15` (leeg = geen W ingevuld), elke 3 s ververst |
| `/kwh_reset?t=` | `/advanced` (knop "Op 0") | kWh-teller op 0; `t` = lokale tijd van de browser (s sinds 1970) |
| `/json` | Dashboard, Portal, RPi-bridge | Live-gegevens (§5) |
| `/capabilities` | Portal, RPi-bridge | `{"pixels":[namen…]}`; de strooknaam staat achteraan (index = aantal gewone pixels, zoals in `t`) |
| `/toggle_pixel?idx=N` · `/toggle_pixel_mode?idx=N` | landingspagina, Portal | Tik op lamp N, gedrag volgens de modus (beide doen hetzelfde) |
| `/setcolor?r=&g=&b=` · `/set_home` | Portal | Kamerkleur · thuis/weg |
| `/set_fx` | `/settings`, `/advanced` | Effectstrook meteen toepassen en bewaren, geen herstart |
| `/config.json` · `POST /config_restore` | `/settings` | Configuratie bekijken/downloaden · terugzetten (§6) |

## 3. Wat de sketch doet

- **Temperatuur:** DS18B20 (max. 6), elk met een rol: precies één **kamer** (stuurt de verwarming) en verder **meetpunten** (enkel tonen en loggen, geldig over het hele sensorbereik −55…125 °C). Kamer: terugval op DHT22 en daarna SCD41, geldig bereik −10…40 °C. Zonder geldige meting: vorstbeveiliging (15 min per uur verwarmen), pas 3 min na de opstart.
- **DS18B20 op adres (v3.22):** naam en rol horen bij het ROM-adres (NVS `ds_addr_N`, `ds_nick_N`, `ds_primary` = nummer van de kamersensor). Herscan houdt bekende sensoren op hun nummer, nieuwe komen achteraan; een ontbrekende blijft staan ("geen antwoord") tot je hem in `/settings` **vergeet** (niet de kamersensor; de nummers erboven schuiven op). `/json`: `f` = kamer, `ah`…`ao` = de meetpunten in volgorde van hun nummer. Een andere kamersensor kiezen verschuift dus de meetpunten in `/json` en de Sheet.
- **Verwarming:** effectief setpoint `ak` = max(setpoint, dauwpunt + marge) als de dauwpuntbeveiliging aan staat, nooit onder het minimum setpoint; hysterese (standaard 1,0 °C); altijd uit vanaf 30 °C. Bij Thuis + thermostaatcontact volgt hij de thermostaat of de dauwpuntbeveiliging.
- **Ventilatie:** volgens CO2 van de SCD41 (0 % bij 400, 100 % bij 1200 ppm, instelbaar).
- **Licht (LDR):** elke 2 s gelezen en uitgevlakt; "donker" onder de drempel, "licht" pas boven drempel + 5, een wissel pas na 10 s stabiel.
- **Pixels:** max. 20 gewone pixels/Powerpixels, elk met naam, modus (manueel · beweging MOV1 · beweging MOV2 · nachtlampje) en optioneel een eigen kleur. Bed-modus houdt beweging- en nachtlampjes uit. Tik (landingspagina, `/advanced`, Portal) via `pxTap()`: beweging = automatisch ↔ altijd aan, nachtlampje = handmatig tot de volgende dag/nacht-wissel, manueel = aan/uit.
- **Effectstrook:** na de gewone pixels op dezelfde datalijn één strook van 0–300 pixels, zonder instellingen per pixel: modus zoals een pixel, effect (vast, samen ademen, één voor één ademen, looplicht, regenboog, kleurwissel), kamerkleur of eigen kleur, snelheid 2–60 s per golf, helderheid, **max. stroom** (A, standaard 4; afzwakking op basis van 60 mA per pixel bij vol wit). ±40 beelden/s, ±25 boven 100 pixels. Voor tegels, tik, `t` en `u` is de strook één lamp met index `FXI` = aantal gewone pixels. NVS: blob `fx` (`FxCfg`).
- **Vermogen en verbruik:** per lamp het vermogen bij vol aan (W, in `/settings`; strook = vol wit). Vermogen nu = W × hoogste kanaal/255 (strook: gemiddelde van het beeld), dus dimmen en effecten tellen mee. Elke seconde opgeteld tot kWh per lamp; bewaard in NVS om het kwartier en vóór elke geplande herstart (bij een panne max. 15 min verlies). Knop "Op 0" op `/advanced`, met de datum van de browser (de ROOM heeft geen klok). De teller gaat niet mee in het configbestand. `/json` `pw` en `kwh`; per lamp live via `/watt`. Som van de kamers is te vergelijken met de P1-meter.
- **Generic ADC** op GP3 (IO2), in volt, met bijnaam en factor.
- **WiFi:** zelf herverbinden (elke 30 s; herstart na 15 min zonder WiFi). Zonder router een **nood-AP** `ROOM-<naam>` (192.168.4.1) met normale werking; zolang er iemand op zit, zoekt hij niet naar de router. Setupmodus (nog geen SSID) = enkel AP, zonder metingen of verwarming (`ap_mode_active`; nood-AP = `ap_rescue`). mDNS-naam uit de kamernaam. Vast IP: DNS = router + 8.8.8.8, elke minuut nagekeken. Geen SNTP: datum en tijd in de kop komen van de browser.
- **Betrouwbaarheid:** veilige OTA (afgebroken upload opgeruimd, volledige bestanden geweigerd), herstartgeschiedenis met de laatste stap (`crumbW`), DS18B20 niet-blokkerend.

## 4. Regels in de code

- **IO12/IO13 = USB D−/D+** van de C6: compileren met CDC uit + `releaseUsbPins()`; I2C (SCD41) op IO13/IO11.
- **DHT22** alleen met de eigen uitlezing (`dhtRead22`), nooit de Adafruit-bibliotheek (interrupt-watchdog).
- **Bron dag/nacht voor het nachtlampje (v3.24):** `/settings` → "Nachtlampje: dag/nacht" (NVS `dn_src`, `dn_peer`, `sun_marge`): **LDR (kamer)** = vroeger, standaard; **zonklok** = berekende zonsondergang tot -opgang voor Zarlardinge (NOAA), marge in minuten; **ACCESS** = `nt` van die ACCESS als die een werkende luxsensor heeft (`lb` = 0), anders zonklok. Klok uit de Date-header van `http://www.google.com/generate_204` (bij de start en elke 6 u, geldig 48 u; **geen SNTP**). Zonder klok: nacht. Enkel het **nachtlampje** volgt de bron; bewegingspixels blijven op het LDR-donker. `/json` `o` blijft LDR-donker. Bron en zontijden op `/settings` en in de voet van de landingspagina. Zelfde code als ACCESS v0.3.11.
- **Pixelnamen in NVS (v3.25):** enkel voor de gewone pixels; bij de opstart worden `pixel_nick_N`/`pixel_user_on_N` vanaf het aantal pixels en `pixel_on_N` boven de strook gewist (`pixel_on_<FXI>` = aan/uit van de strook blijft).
- **Opslaan zonder herstart (v3.23):** `/save_settings` vergelijkt eerst met de huidige waarden. Herstart enkel bij kamernaam, Wi-Fi, vast IP, aantal pixels, SCD41/MOV2/thermostaat/ADC aan-uit of een SCD41-instelling (de melding noemt welke). Anders bewaren en `applyLiveSettings()` in `loop()`: verwarming, dauwpunt, CO2-grenzen, LDR-drempel, standaardkleur, pixelmodi/-kleuren/-W/-namen, ADC-naam/factor, serieel, DS18B20-namen en kamersensor. De kWh-teller wordt daarbij niet herladen.
- **Slimme stopcontacten per lamp (v3.26):** `/settings` → pixel N → "Stopcontacten" (NVS `plug_N`, ook in het configbestand): `ip:naam`, meerdere met een komma (max. 3 per pixel, 12 samen; enkel gewone pixels, niet de strook). Zonder voorvoegsel = **Shelly** (`/relay/0?turn=on|off`, bij 404 `/rpc/Switch.Set`), met **`E`** voor het IP = **Edimax SP-2101W** (POST poort 10000, fabriekslogin). Ze volgen `pixel_on[]`: aan = aan, uit = uit, dimmen telt niet. Versturen in een eigen FreeRTOS-taak (`plugTask`, start pas als er een stopcontact is), zodat een dood stopcontact `loop()` niet ophoudt; mislukt = na 5 s en daarna elke 30 s opnieuw. Na een herstart van de room wordt de stand eenmaal verstuurd. De stand wordt niet teruggelezen: wie op het stopcontact zelf drukt, wordt pas bij de volgende schakeling van de lamp gecorrigeerd. Vermogen: optellen bij de W van de lamp. `/advanced` toont per stopcontact de laatste opdracht of "geen antwoord".
- **Geplande herstarts** (OTA, /reboot, instellingen) via `restart_at` in `loop()`, met `restart_cause`. Nooit `delay()` of `ESP.restart()` in een webserver-callback.
- **Lange formulieren via POST** (`/save_settings` aanvaardt GET en POST); een GET-adresregel met veel pixels werd te lang.
- **/advanced-JavaScript** zoekt rijen op labeltekst, behalve pixelrijen (`data-px`, `data-c`, `data-m`) en de tabel Metingen (`id` `m_…`, DS18B20 via `data-k` = /json-sleutel). Een nieuw label mag geen bestaand zoekwoord bevatten (bv. "Dauwpunt", "CO", "Pixel").
- **Nieuwe NVS-sleutel:** één regel in `CFG_LABELS` (label, plaats, type voor terugzetten).

## 5. `/json` (contract)

Volgorde in groepen: identiteit (`a`) · temperaturen (`f`, `ah`–`ao`, `ag`, `e`, `al`) · vocht en lucht (`h`, `am`, `i`, `j`, `k`, `g`) · verwarming (`c`, `ak`, `b`, `d`, `v`) · licht en beweging (`m`, `o`, `w`–`z`) · verlichting (`t`, `u`, `q`–`s`, `p`, `pw`, `kwh`) · in/uitgangen (`ar`) · diagnose (`ac`–`af`). De Sheet-kolommen volgen dezelfde volgorde.

- **Contract:** sleutels en bedieningsadressen wijzigen alleen met uitdrukkelijk akkoord (Dashboard, Portal, RPi-bridge en Sheet hangen ervan af). Een nieuwe sleutel komt in zijn groep; alle lezers zoeken op sleutel, niet op plaats.
- **Lengte:** het Dashboard leest max. 699 tekens (`last_json[700]`); nu ±330.
- Een uitgeschakelde optie houdt haar sleutels (0, leeg of `null`).

| Key | Inhoud | Key | Inhoud |
|---|---|---|---|
| `a` | uptime (s) | `t` | stand per lamp (`P=0101…`), laatste teken = effectstrook (als die er is) |
| `b` | verwarming vraagt (0/1) | `u` | per lamp: 1 = altijd aan / handmatig |
| `c` | ingesteld setpoint (°C) | `v` | thuis (0/1) |
| `d` | thermostaatcontact (0/1) | `w`, `x` | MOV1/MOV2 triggers per min |
| `e` | DHT22-temp (°C of `null`) | `y`, `z` | een MOV1-/MOV2-lamp brandt |
| `f` | DS18B20 kamer (°C of `null`) | `ac` | WiFi RSSI (dBm) |
| `g` | ventilatie (%) | `ad` | vrij geheugen (%) |
| `h` | vocht (%, DHT22, anders SCD41) | `ae`, `af` | grootste blok, laagste heap (KB) |
| `i` | dauwpunt (°C) | `ag` | aantal DS18B20 |
| `j` | dauwpuntalarm | `ah`–`aj`, `an`, `ao` | DS18B20 meetpunten 1–5 (°C of `null`) |
| `k` | CO2 (ppm, SCD41) | `ak` | effectief setpoint (°C) |
| `m` | LDR: 100 = licht, 0 = donker | `al`, `am` | SCD41-temp (°C), -vocht (%) |
| `o` | nacht (0/1) | `ar` | Generic ADC GP3 (V of `null`) |
| `p` | bed (0/1) | *later* | `ap`, `aq`, `as` = GP1, GP2, GP4 (generieke I/O) |
| `q`, `r`, `s` | kamerkleur RGB | `pw` | vermogen nu (W, lampen met W) |
| | | `kwh` | verbruik sinds reset (kWh) |

## 6. Configuratie bewaren en terugzetten

`/settings` → "Configuratie bewaren":
- **Bekijken / Downloaden:** `/config.json` overloopt alle sleutels van NVS `room-config`, met label, in de volgorde van `/settings`. Wachtwoorden als `***`, blobs (`px_cols`, `px_watt`, `fx`) als hex. Download = `<kamer>_config_<datum>.json` → in `bin/` zetten. Na elke wijziging in `/settings` opnieuw downloaden.
- **Terugzetten:** de browser leest het bestand, toont een voorbeeld en stuurt `sleutel<TAB>waarde`-regels naar `POST /config_restore`. De controller schrijft met het type uit `CFG_LABELS` en herstart. Niet teruggezet: wachtwoorden, Wi-Fi-naam, DS18B20-adressen en -aantal, de kWh-teller, sleutels zonder label. DS18B20-namen en de kamersensor gaan naar de sensor met **hetzelfde adres** (bestand zonder adressen: op nummer); een onbekende kamersensor laat de huidige keuze staan.

## 7. Google Sheet en Apps Script

Sheet "R-ROOMS Log" (`1UiaexdpgpL3XjPWHNdMEbJ18_H9yp1w_VN8VBdVCpY0`), tabblad **"Data"**, Apps Script v1.11 (`GoogleScript/ROOM_GoogleScript.gs`), met menu **"Rooms"** in de Sheet: *Installeren / herstellen* (koppen, opmaak, kamerlijst, filter ALL, trigger elke 10 min; data blijft) · *Kamerlijst herbouwen* (namen uit kolom C) · *Testmails sturen* · *Alarmen wissen*. Het **Dashboard** (`.60`) haalt `/json` op en post elke 5 min één rij per room; de room post zelf niets. Een nieuwe room verschijnt pas als hij op het Dashboard → `/settings` op **actief** staat. Kamerfilter: keuzelijst in **C1** (ALL of één kamer; verbergt rijen, wist niets), filter vanaf rij 1 zodat de knopjes in de zwarte balk staan; ontbrekende meting of `null` = lege cel; nieuwste rij onderaan.
- **Grafiek voor één kamer:** (a) grafiek op een ander tabblad van kolom A + de meting (bv. Q = CO₂) volgt de keuze in C1, als "Verborgen en gefilterde gegevens weergeven" uit staat; of (b) vast per kamer: nieuw tabblad met `=QUERY(Data!A3:Q; "select A, Q where C = 'Eetplaats'"; 0)` in A1 en daarop een lijndiagram.
- **Waarschuwingsmails** (v1.11) naar filip.delannoy@gmail.com, per kamer: geen gegevens > 30 min (controle elke 10 min) · temperatuur < 10 °C (herstel vanaf 11,5) · vocht > 80 % (herstel onder 75) · CO₂ > 2000 ppm gedurende 30 min (herstel onder 1800). Herstelmail; max. 1 mail per 6 u per alarm; lege of 0-waarden geven geen alarm. Toestand in de Script Properties (*Alarmen wissen* zet alles op nul). Grenzen bovenaan het alarmblok in het script (`ALARM_CHECKS`).
- **Kolommen** in de volgorde van `/json`: A Tijdstempel · B Uptime · C Kamer · D–L temperaturen · M–R vocht en lucht (Q = CO₂) · S–W verwarming · X–AC licht en beweging · AD–AK verlichting (AJ Vermogen, AK Verbruik) · AL–AO GP1–GP4 · AP–AS diagnose. Een nieuwe kolom in `COLUMNS` zetten volstaat: `herschikKolommen_` voegt hem in en verplaatst de bestaande kolommen met hun data (vanzelf bij een post of via Installeren / herstellen). Grafieken op andere tabbladen volgen mee (tabblad "CO2-Vent" = Q en R).
- **Oude data:** "Licht LDR" vóór 22/11 21:07 = 100 donker, erna 100 licht. "Pixel mode" vóór 5/12 is een getal (nullen vooraan verloren). Rijen vóór 20/11: tabblad "Archief v1.5".
- **Script wijzigen:** Implementeren → Implementaties beheren → potlood → **Nieuwe versie** (nooit "Nieuwe implementatie": dan verandert de URL). Daarna de Sheet herladen (menu). Na een kolomwijziging: menu Rooms → Installeren / herstellen.

## 8. Netwerk

- **IP-plan:** .50 RPi · .60 Dashboard · .70 HVAC · .71 ECO · .73 S-ENERGY · .75 gastenkamer · .76 Badkamer · .77 Inkom · .78 Keuken · .79 Wasplaats · .80 Eetplaats · .81 Zitplaats · .82/.83/.84 ACCESS1/2/3.
- **Vaste IP's onder .100**, buiten de DHCP-reeks. Ze staan in de controller zelf (Telenet laat geen DHCP-reservering toe).
- **Apple Home** via de RPi-bridge (`matterbridge-zarlar`), geen Matter op de ESP32. De Portal (`192.168.0.50:3000`) gebruikt `/json`, `/capabilities`, de toggle-adressen, `/setcolor` en `/set_home`.

## 9. Geleerde lessen (kort)

- **Matter** op de ESP32 weg (v3.0): grootste vrije blok van ±30 naar ±245 KB.
- **TSL2561** was verdacht van herstarts (defecte sensor op het testbord). Plaats nog open: zie ROOM_STANDAARD.
- **Adafruit-DHT** gaf interrupt-watchdog-herstarts → eigen uitlezing (v3.4.4).
- **DS18B20 blokkerend** (`delay(750)`) legde de lus en dus elk effect stil → niet-blokkerend (v3.8b).
- **Vakantiehuizen 26–28/11:** de problemen van het Ysermonde-bord kwamen door het netwerk (vast IP in de DHCP-reeks, DNS van de router antwoordde niet). Overgenomen in v3.13: DNS-reserve, setup enkel AP, nood-AP pauzeert bij een bezoeker, geen SNTP. **Niet** overgenomen: een andere AsyncTCP-versie.
