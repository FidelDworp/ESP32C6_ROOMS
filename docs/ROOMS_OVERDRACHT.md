# Overdracht — project "Rooms" (Zarlar ROOM-controllers)

*Stand 5 december 2026 — Filip Delannoy (FiDel), Zarlardinge (BE)*

Start van een **nieuw gesprek met Claude** over de ROOM-sketch en de overstap van de Photon-rooms naar ESP32-C6. Overzicht: [README](../README.md) · techniek: [TECHNIEK](TECHNIEK.md) · versies: [VERSIEGESCHIEDENIS](VERSIEGESCHIEDENIS.md) · systeembreed: [`ZARLAR_OVERDRACHT.md`](https://github.com/FidelDworp/Zarlardinge-Home-Automation/blob/main/docs/ZARLAR_OVERDRACHT.md).

## 1. Werkwijze

- **Nederlands**, ESP32-C6 in de **Arduino IDE**.
- **Nooit code zonder akkoord:** eerst een kort plan, dan code na **GO**. Eén stap per versie, met versiekop, daarna testen door FiDel.
- **Versienummers tellen gewoon door**, zonder letters: sketch v3.21, v3.22, … · script v1.12, v1.13, …
- **Alles via OTA.** Terminalcommando's voor Mac/RPi kant-en-klaar geven, met de verwachte bestandsgrootte.
- **Flashen: bij elke nieuwe versie twee ingevulde Terminal-commando's** (FiDel 26/12, geldt voor alle Zarlar-projecten): downloaden van GitHub met `ls -l` en de verwachte grootte, daarna `curl -H "Expect:" … /update` met het juiste IP. Vorm: [ZARLAR_OVERDRACHT §1](https://github.com/FidelDworp/Zarlardinge-Home-Automation/blob/main/docs/ZARLAR_OVERDRACHT.md).
- **`/json`-sleutels en bedieningsadressen niet wijzigen** zonder akkoord. Dashboard, RPi en Apps Script lezen op sleutel, niet op volgorde.
- **Vóór een Sheet-wijziging simuleren** met de echte koprij (Claude leest de Sheet zelf via de Google Sheets-koppeling).
- **Docs bijwerken bij elke stap**, beknopt, zonder achterhaalde info. De repo's zijn de enige bron. Geen sketches of `.md` in de chat tonen tenzij gevraagd.
- **Vragen één voor één.** Bij twijfel over IP's, namen of verschillen tussen documenten: eerst met FiDel bespreken.
- **Eén gesprek per repo tegelijk.** Claude koppelt de repo met schrijfrechten en commit rechtstreeks naar `main`. `bin/`: laatste versie + terugval + `…_VOLLEDIG.bin` + configbestanden.
- **Voorbeeld voor nieuwe functies:** de sketch en het script van [VAKANTIEHUIZEN](https://github.com/FidelDworp/VAKANTIEHUIZEN). Niet blind overnemen: eerst nagaan of het voor de rooms nodig is.

## 2. Stand

| Wat | Stand |
|---|---|
| **Eetplaats** (room80, testbord) | **v3.23**, getest 17/12 |
| **Apps Script** (Sheet "R-ROOMS Log") | **v1.11** (waarschuwingsmails) gebouwd 5/12; installeren en "Testmails sturen" nog te bevestigen |
| **Gastenkamer** | **v3.26** sinds 26/12, staande lamp volgt de Tafelspot via de Edimax (v3.23 sinds 17/12, v3.22 sinds 14/12 via OTA vanuit de per vergissing geflashte VAKANTIEHUIZEN-sketch); config van 17/12 in `bin/`; kast boven de deur (9/12). Werken: Badkamer, Bedlampjes (zonder vloermat), Leeslampjes; bediening via de gastenkamer-pagina OK. Nog niet: Spanlampen, Tafelspot (bedradingsprobleem), vloermat, RoomSense- en Option-kabel |
| **Andere rooms** | nog op de Photon |
| Dashboard · RPi | `.60` v6.6 (logt de rooms elke 5 min) · `.50:3000` server.js v2.15 + bridge v0.10: **Gastenkamer in Apple Home met aparte toestellen** (elke lamp, thermostaat, vocht, beweging, CO₂-test), gebouwd 9/12, nog te testen. Eetplaats blijft één samengesteld toestel |

## 3. To-do

| # | Wat | Wie | Let op |
|---|---|---|---|
| 1 | **Script v1.11 bevestigen:** Installeren / herstellen (toestemming Google), Testmails sturen | FiDel | Daarna hier en in VERSIEGESCHIEDENIS als getest zetten |
| 2 | **Gastenkamer live:** aansluiten en opstarten volgens [BANDB](BANDB.md) §5, config downloaden naar `bin/` | FiDel | Pixelvolgorde = labels in de kast (0 Leeslampjes … 4 Spanlampen) |
| 2a | **Gastenkamer: nakijken na het herstel (14/12).** Terug op ROOM v3.22 via OTA: VAKANTIEHUIZEN-AP → thuis-Wi-Fi ingevuld → `sjalay.local` → `curl -H "Expect:" … /update` (zonder `-H "Expect:"` brak de upload af). Config 14/12 vergeleken met 9/12: niets verloren (enkel eigen wijzigingen). Nog: `/settings` → **Ongebruikte NVS-gegevens wissen** (`sjalay-cfg` 91 vakjes van de VAKANTIEHUIZEN-sketch); DS18B20 hernoemen (heet nog "Testroom DS 1") | FiDel | Vanaf v3.21 weigert de controller elke niet-ROOM-firmware |
| 2c | **OTA-herkenningstekst (v3.21, getest 12/12) ook voorstellen aan VAKANTIEHUIZEN** (eigen tekst), zodat daar geen ROOM-bin op kan | Claude, in het VAKANTIEHUIZEN-gesprek | |
| 2b | **Gastenkamer nakijken (9/12):** (1) **brown-out** op 9/12 bij het schakelen van pixels → 5V op het shield meten met alle lampen uit en aan; oplossing: 5V-voeding iets hoger, elco 1000–2200 µF bij de controller, of eigen 12→5V-omvormer in de kast; max. stroom strook naar 1 A. (2) **LDR** geeft andere waarden dan de Eetplaats: vermoedelijk 22 kΩ-serieweerstand in de oude RoomSense (van 5V-tijd) → overbruggen, of drempel lager; ook richting testen (afdekken → 0). (3) oude PIR (werkt niet op 3V3) vervangen door een AM312. (4) effectstrook: "Podium pixels", 11 pixels (config 17/12). Gedaan 14/12: W per lamp, pixelmodi (Spanlampen MOV1), SCD41 en MOV2 uit tot ze aangesloten zijn | FiDel | Daarna config opnieuw downloaden |
| 2d | 🔨 **gebouwd 12/12, draait op de Eetplaats (config 12/12 in `bin/`: 1 sensor, kamer), tests nog te doen thuis.** **v3.22: DS18B20 op adres, met rol** (FiDel 12/12), zoals VAKANTIEHUIZEN v1.23: naam en rol (**kamer** = stuurt de verwarming, precies één · **meetpunt** = tonen en loggen) horen bij het ROM-adres; Rescan houdt bekende sensoren op hun plaats, nieuwe achteraan; ontbrekende = "geen antwoord" + knop "vergeten" (niet voor de kamersensor); `/settings` per sensor adres, temperatuur, status; config terugzetten via het adres. Bestaande rooms: de huidige primaire sensor wordt "kamer", de andere meetpunten. **Test op de Eetplaats:** /settings toont de sensortabel; tweede DS18B20 bijsteken → Herscan → komt als sensor 2 (meetpunt, `ah`), sensor 1 blijft kamer; hem uittrekken → "geen antwoord" → vergeten; config downloaden en terugzetten → namen blijven. Aanleiding: zitplaats met 2 extra sensoren (collector vloerverwarming aanvoer/retour) | Claude, na GO | Geen nieuwe `/json`-sleutels of kolommen: `f` = kamer, `ah`…`ao` = meetpunten in vaste volgorde (lost nu ook een fout op: bij primair ≠ 1 stond één sensor dubbel en ontbrak een andere). Betekenis van Tds2–Tds6 per room in de README. Collectortemperaturen horen bij de ROOM van de zitplaats (kort bij de RoomSense); de HVAC leest ze later via `/json` van room81. De twee houtkachels (schuur en woning van Maarten) komen op de ECO-boiler (4 extra sensoren, waar ze in de boiler gaan): zie HVAC to-do 6c en ECO open punt 5 |
| 2f | ✅ **getest 17/12 (Eetplaats en gastenkamer). v3.23: Opslaan zonder herstart** (FiDel 17/12): herstart enkel voor kamernaam, Wi-Fi, IP, aantal pixels, SCD41/MOV2/thermostaat/ADC aan-uit, SCD41-instellingen; vakjes R/G/B bij de eigen kleur. **Test op de Eetplaats:** eigen kleur of modus van een pixel wijzigen → "Toegepast", lamp volgt zacht, uptime loopt door; aantal pixels wijzigen → melding "Herstart nodig voor: aantal pixels" en herstart; kWh-teller blijft staan | Claude bouwt, FiDel test | Daarna naar de gastenkamer |
| 2g | 🔨 **gebouwd 17/12, nog te testen. v3.24: bron dag/nacht zoals ACCESS** (FiDel 17/12). **Test:** `/settings` → zonklok → Opslaan (zonder herstart) → "nacht · zonklok (op 08:41 · onder 16:40)"; nachtlampje brandt na zonsondergang; voet van de landingspagina toont de bron. Gastenkamer: zonklok. Instelling "Bron dag/nacht": **zonklok** (NOAA Zarlardinge + marge, klok uit de Date-header van google.com, geen SNTP), **ACCESS <ip>** (`nt` als die `lb` = 0 heeft, anders zonklok), **LDR (kamer)** (= nu, standaard voor bestaande rooms); geen werkende bron = altijd nacht. **Nachtlampje volgt de bron**, MOV-pixels blijven op LDR-donker. Bron en zontijden op `/settings` en de landingspagina. `/json` `o` blijft LDR-donker; extra sleutels enkel na voorstel | Claude, na GO | Gastenkamer: zonklok. Voorbeeld: ACCESS v0.3.11, ACCESS_STANDAARD §2.2 |
| 2e | 🔨 **gebouwd 17/12, nog te testen** (na flashen: config downloaden → geen `pixel_nick_5…29`, geen `pixel_on_6…29`; `pixel_on_5` blijft). **v3.25: oude pixel-restjes in NVS opruimen** (FiDel 12/12). Bij de opstart enkel `pixel_nick_N` voor de gewone pixels aanmaken (nu altijd 0–29) en `pixel_nick_N` ≥ aantal pixels wissen; `pixel_on_N` > `FXI` wissen. **`pixel_on_<FXI>` blijft:** dat is de aan/uit van de effectstrook (Eetplaats: `pixel_on_5`). Eetplaats: weg `pixel_nick_5…29`, `pixel_on_6`, `pixel_on_7` | Claude, na GO en na de test van v3.22 | Meer pixels instellen geeft de nieuwe pixels gewoon een standaardnaam |
| 2h | ✅ **schakelen getest 26/12 op de gastenkamer (Edimax volgt de Tafelspot). v3.26: slimme stopcontacten per lamp** (FiDel 26/12), zie [TECHNIEK](TECHNIEK.md) en [BANDB](BANDB.md) §2. **Test:** Edimax in de hoek WNW (onderste led knippert traag groen = Wi-Fi; geen verbinding: de stekker is vast ingesteld op één router en kanaal 1) → `/settings` pixel 2 `E192.168.0.11:Staande lamp` → Opslaan → "(1 herkend)"; Tafelspot aan/uit → lamp volgt binnen ±1 s; stekker uittrekken → `/advanced` "geen antwoord", andere lampen blijven vlot; terug in → volgt binnen ±30 s. Daarna config downloaden naar `bin/` | FiDel | Nog niet getest: stekker uittrekken en terug insteken, en een echte Shelly. Nog te doen: config downloaden naar `bin/`, telnet op de Edimax sluiten. Eve-stekkers: enkel Apple Home |
| 3 | **Vermogen per kring** meten op de zekeringen en invullen in `/settings` (W) | FiDel | Zonder W telt een lamp niet mee in `pw`/`kwh` |
| 4 | **Zelf loggen** (versienummer bij de bouw). Elke room post zelf naar het Apps Script, zoals Vakantiehuizen (`gas_url` + loginterval in `/settings`, eigen HTTPS-post). MOV-triggers `w`/`x` per loginterval i.p.v. per minuut (zoals ACCESS, bv. 10 min) | Claude, na GO | Eerst nagaan: heap met HTTPS-post. Bij omschakelen de ROOM-URL in het Dashboard leegmaken, anders dubbele rijen. Het script kan blijven (verwacht `{"room":…, …/json}`) |
| 4b | **Script v1.12: geheugenalarm.** Mail als het vrije geheugen (`ad`, Mem %) onder **30 %** zakt, met herstelmail (zoals de andere alarmen in v1.11) | Claude, na GO | Nu 58–59 %; "Heap min" (`af`) is een laagwaterlijn sinds de opstart en daalt na elke herstart even: niet daarop alarmeren |
| 4c | **Apple Home: Eetplaats als aparte toestellen** zoals de gastenkamer: `apart: true` voor room80 in `ROOMS_APPLE` (server.js). Elke nieuwe room bij de uitrol meteen apart. | Claude, na GO (umbrella-repo) | Eetplaats-toestellen daarna opnieuw aan de kamer toewijzen in Apple Home. Principe: **Apple Home: elk element een apart toestel (FiDel 9/12).** Elke lamp, sensor of schakelaar van een room of systeem verschijnt als **apart toestel met eigen naam**, niet als onderdeel van één samengesteld toestel (Apple toont de namen van onderdelen niet). Gedaan: buitenlichten (bridge v0.9.1), gastenkamer (bridge v0.10, `apart: true` in `ROOMS_APPLE`). De bridge staat in de umbrella-repo (`matterbridge-zarlar`). |
| 5 | **Uitrol:** BADK, INKOM, KEUKEN, WASPL, ZITPL, één per één | FiDel | [aansluitingen](aansluitingen.md); zelfde IP als de Photon (Apple Home). Per room: id in `ROOMS_ESP` (portal `index.html`) en in `ROOMS_APPLE` met `apart: true` (server.js) |
| 5a | **Keuken, later:** licht in de eiken klokkast (slingerruimte + strip bovenop) en strip onder het kookeiland (kabel aansluiten, vervangt de losse strip met eigen controller en voeding) | FiDel | [aansluitingen](aansluitingen.md) §2.2. Klok, eiland en raam apart bedienen vraagt een eigen PowerPixel per kring |
| 5b | **Lessen uit VAKANTIEHUIZEN (18/12) toepassen, telkens na akkoord, één per versie:** (a) **OTA-controle op de juiste sketch** (herkenningstekst in de bin; aanleiding: Gastenkamer 11/12) — eerst; (b) **DS18B20-namen en -rollen aan het adres** i.p.v. volgnummer (VH v1.23; overnametekst al gegeven); (c) **NVS-schrijfacties nalopen**: elke `put…` binnen `begin`/`end` (VH v1.25 schreef buiten een open blok → mislukte zonder melding, fix v1.29); (d) **`snprintf`-buffers in `/json` nalopen** waar meerdere sleutels samen in één buffer gaan (VH v1.25: 1380 → 13, fix v1.27); (e) **verouderde sensorwaarden niet gebruiken**: DHT22 > 15 min stil → dauwpunt `null`, geen sturing op een oude waarde (VH v1.24); (f) **Google-POST** 10 s wachten + aparte teller "te laat" (VH v1.24; na v3.21 zelf loggen); (g) **landingspagina taalloos** met dezelfde symbolen (🔥 🚿 ⚡ 🛏 🔄/✋) en decimale komma (VH v1.25–v1.28) | Claude | Details in VAKANTIEHUIZEN `docs/VERSIEGESCHIEDENIS.md` v1.23–v1.29 |
| 6 | later: **Generieke I/O** op GP1, GP2, GP4 (uit · in · uit · PWM, met bijnaam; `/json` `ap`, `aq`, `as`) | Claude | Pas als er een toepassing is |
| 7 | later: **Pagina's apart** in `.h`-bestanden, met vaste `id` per veld i.p.v. zoeken op labeltekst | Claude | Grote ingreep: apart testen, geen functies tegelijk wijzigen |

**Beslist, niet in de rooms:** warmte per kamer hoort in de HVAC-sketch (die kent de echte relaisstaat en `power_kw`), zie [HVAC_OVERDRACHT](https://github.com/FidelDworp/ESP32C6_HVAC/blob/main/docs/HVAC_OVERDRACHT.md).

## 4. Nog te testen (als het past)

1. **Nood-AP (v3.13):** router 2–3 min uit → "ROOM-Eetplaats" verschijnt; met de gsm erop blijft het staan; gsm eraf → room80 vindt de router terug, Diagnose "1 keer weggevallen"; Dashboard-rijen blijven komen.
2. **Browserflash** met een reserve-devkit (stappen 2–5 van [CONTROLLER_VERVANGEN](CONTROLLER_VERVANGEN.md)), vóór Maarten het ooit nodig heeft.
3. **Kleine dingen:** IO2 aan GND → Generic ADC ±0,00 V · `http://eetplaats.local/` · bewegingslamp 's avonds aan, overdag niet.

## 5. Referentie (room80, 25/11)

Om later mee te vergelijken: vrij geheugen 64–66 %, grootste blok 223–239 KB, laagste heap 212–223 KB, geen daling over de versies; RSSI −54…−63 dBm; v3.6 liep 72 u zonder herstart. Kamer 's avonds 23–24 °C, vocht ±30 %, CO₂ 540–700 ppm.

## 6. Andere gesprekken

- **ACCESS** (buitenverlichting): repo `ESP32C6_ACCESS`. N2/E1-drivers in de gastenkamer defect (met Maarten).
- **Vakantiehuizen** (Sjalay/Ysermonde): repo `VAKANTIEHUIZEN`.
- **Systeembreed** (Dashboard, RPi, bridge): repo `Zarlardinge-Home-Automation`.
