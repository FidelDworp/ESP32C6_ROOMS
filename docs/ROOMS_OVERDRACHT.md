# Overdracht — project "Rooms" (Zarlar ROOM-controllers)

*Stand 3 december 2026 — Filip Delannoy (FiDel), Zarlardinge (BE)*

Start van een **nieuw gesprek met Claude** over de ROOM-sketch en de overstap van de Photon-rooms naar ESP32-C6. Overzicht van de documenten: [README](../README.md). Techniek: [TECHNIEK](TECHNIEK.md). Systeembreed: [`ZARLAR_OVERDRACHT.md`](https://github.com/FidelDworp/Zarlardinge-Home-Automation/blob/main/docs/ZARLAR_OVERDRACHT.md).

## 1. Werkwijze

- **Nederlands**, ESP32-C6 in de **Arduino IDE**.
- **Nooit code zonder akkoord:** eerst een kort plan, dan code na **GO**. Eén stap per versie, met versiekop, daarna testen.
- **Alles via OTA.** Terminalcommando's voor Mac/RPi kant-en-klaar geven.
- **`/json`-keys en bedieningsadressen niet wijzigen** zonder akkoord.
- **Docs bijwerken bij elke stap**, beknopt, zonder achterhaalde info: de stand in de README en hieronder, de versie in [VERSIEGESCHIEDENIS](VERSIEGESCHIEDENIS.md). De repo's zijn de enige bron. Geen sketches of `.md` in de chat tonen tenzij gevraagd.
- **Vragen één voor één**, duidelijk. Bij twijfel over IP's, namen of verschillen tussen documenten: eerst met FiDel bespreken.
- **Eén gesprek per repo tegelijk.**
- **GitHub:** Claude koppelt de repo met schrijfrechten (`add_repo`, `push`) en commit rechtstreeks naar `main`. `bin/`: laatste versie + terugval + `…_VOLLEDIG.bin` + configbestanden.

## 2. Stand

| Controller | Stand |
|---|---|
| **Eetplaats** (room80, testbord) | **v3.15** sinds 5/12 ±18:25, OTA-beveiliging getest (VOLLEDIG en foto geweigerd, gewone .bin OK). **v3.16** geflasht en getest 5/12 (`/advanced` geordend). **v3.17 + script v1.8** geïnstalleerd 5/12 ±19:10: `/json` en Sheet in groepsvolgorde, oude rijen mee verplaatst, grafiek "CO2-Vent" volgde vanzelf (Q en R). **v3.18 + script v1.9** geïnstalleerd en getest 5/12 (vermogen per lamp werkt; Pixel mode als tekst OK). v3.19 (vermogen live via `/watt`). **v3.20 + script v1.10** geïnstalleerd en getest 5/12 (kWh-teller, `pw`/`kwh` in `/json` en de Sheet). v3.12 getest (downloaden + terugzetten werkt). v3.13 nog te testen (§4) |
| **B&B** | hardware gebouwd 28/11; opstarten volgens [BANDB](BANDB.md) §5 |
| Dashboard (matrix, logging) | `.60`, v6.6 |
| RPi (portal + Apple Home-bridge) | `.50:3000`, bijgewerkt 26/11 (bridge v0.8.1, tab Lichten met namen) |
| Andere Photon-rooms | nog in productie |

## 3. Plan

**Versienummers tellen gewoon door, zonder letters** (afspraak 3/12): sketch v3.15, v3.16, … en script v1.7, v1.8, … Eén stap per versie, telkens na **GO** en met een testperiode. Komt er iets tussen, dan schuiven de nummers gewoon op.

**Voorbeelden** komen uit de sketch Vakantiehuizen ([repo](https://github.com/FidelDworp/VAKANTIEHUIZEN): `ESP32-C6_VAKANTIEHUIZEN_CONTROLLER.ino`, `GoogleScript/VAKANTIEHUIZEN_SHEETS_LOGGER.gs`, versiegeschiedenis in `docs/VERSIEGESCHIEDENIS.md`, lessen in `docs/TECHNIEK.md` §11).

| # | Versie | Soort werk | Wat | Voorbeeld / bron | Let op |
|---|---|---|---|---|---|
| 1 | – | hardware | **B&B gaat live** (5 Powerpixels + strook van 12 "Treden") | [BANDB](BANDB.md) §5 | – |
| 2 | **v3.15** ✅ 5/12 | veiligheid | **OTA-beveiliging:** `/update` weigert bestanden met `VOLLEDIG`, `merged`, `bootloader` of `partitions` in de naam, en elk bestand zonder app-beschrijving op byte 32 (magic `0xABCD5432`) | Vakantiehuizen **v1.18c** (upload-handler van `/update`) | Werkt pas **nadat** v3.15 met het gewone `.ino.bin` geflasht is. Een volledig `.bin` via OTA kan het bord anders onopstartbaar maken |
| 3 | **v3.16** ✅ 5/12 | overzicht | **`/advanced` ordenen:** één tabel **Metingen** met vaste kolommen Temp · Vocht · CO₂ · Status (DHT22, SCD41, elke DS18B20, dauwpunt), bediening bovenaan, **diagnose onderaan** | Vakantiehuizen **v1.18b** (blokken Verwarming / Metingen / Controller in `/advanced`) | De `id`'s voor de live-update (JS) behouden of mee aanpassen · ROOM heeft meer sensoren (SCD41, tot 6 DS18B20) dan Vakantiehuizen |
| 4 | script **v1.7** ✅ 5/12 (2 menupunten; testmails en alarmen pas bij v1.10) | Sheet | **Script opkuisen:** menu **"Rooms"** in de Sheet met 4 functies (Installeren / herstellen · Testmails sturen · Alarmen wissen · Kamerlijst herbouwen); al de rest intern (`_` achteraan), oude eenmalige functies weg | Vakantiehuizen Apps Script **v1.6** (`onOpen`, `installeren`, `testmailsSturen`) | Na de update **Sheet herladen** (anders geen menu) · Google vraagt **opnieuw toestemming** · hernoemde trigger-functies: Installeren moet de oude trigger vervangen, anders elk uur een foutmelding |
| 5 | **v3.17** + script **v1.8** ✅ 5/12 | Sheet | **`/json` in groepsvolgorde** (identiteit · temperaturen · vocht/lucht · licht/beweging · verlichting · diagnose) en **Sheet-kolommen in dezelfde volgorde**; `herschikKolommen_` verplaatst de bestaande kolommen (data blijft, geen archief), doPost doet het vanzelf | Vakantiehuizen **v1.18h** (`getJSON()` per groep) + script **v1.5** (`herschikKolommen_`, `needsReorder_`) | Eerst **simuleren** met de echte koppen (zoals in Vakantiehuizen) · de filter moet weg vóór het verplaatsen · grafieken op andere tabbladen nakijken · nagaan of Dashboard en RPi `/json` op sleutel lezen (niet op volgorde) |
| 6 | **v3.18** ✅ 5/12 (+ script v1.9: Pixel mode als tekst) | energie | **Vermogen per lamp** in `/settings`: watt per pixel/Powerpixel en voor de effectstrook. `/advanced` toont het **vermogen nu** per lamp en in totaal (watt × helderheid = hoogste van R, G, B / 255). Nog geen teller | [ROOM_STANDAARD](ROOM_STANDAARD.md) §1.3 (Powerpixels) | Watt per kring **meten** met een stopcontactmeter · nieuwe NVS-sleutels meteen in `CFG_LABELS` (export/terugzetten) |
| 6b | **v3.19** ✅ 5/12 | energie | **Vermogen live** op `/advanced` via `/watt` | – | geen `/json`-wijziging |
| 7 | **v3.20** + script **v1.10** ✅ 5/12 | energie | **kWh-teller per kamer + `pw` en `kwh` in `/json` en de Sheet** (akkoord FiDel 5/12): opgeteld watt × helderheid × tijd, bewaard in NVS **om het kwartier en vóór elke geplande herstart**, knop **op 0** met datum uit de browser; uitsplitsing per lamp in `/advanced`. `/json` `kwh` → Sheet-kolom (kWh, 2 decimalen). Som van de kamers te vergelijken met de P1-meter | Vakantiehuizen **v1.19** (`burnTick()`, `burnSave()`, `/burn_reset?t=`) + script **v1.7** (omrekenen naar 2 decimalen) | **NVS-slijtage:** niet vaker dan om het kwartier schrijven · bij een crash max. 15 min verlies · geen klok in de ROOM (SNTP weg sinds v3.13): de resetdatum komt van de browser · nieuwe `/json`-sleutel: akkoord vragen |
| 8 | script **v1.11** 🔨 gebouwd 5/12 (grenzen FiDel: geen gegevens > 30 min, < 10 °C, vocht > 80 %, CO₂ > 2000 ppm 30 min) | bewaking | **Waarschuwingsmails:** kamer stuurt geen gegevens meer, te koud, te vochtig, CO₂ te hoog; per kamer, met herstelmelding en max. 1 mail per 6 u. Enkel script | Vakantiehuizen Apps Script (`vorstAlarm_`, `plxAlarm_`, `uurlijkseControle`) | Grenzen per kamer kiezen · Gmail-limiet (± 100 mails/dag) · niet te gevoelig (anders mailstorm) |
| 9 | – | warmte | **Warmte per kamer: in de HVAC-sketch, niet in de rooms** (beslist 3/12). De HVAC kent per kring de echte relaisstaat (ook via TSTAT), `power_kw` en de gekoppelde room | [HVAC_OVERDRACHT](https://github.com/FidelDworp/ESP32C6_HVAC/blob/main/docs/HVAC_OVERDRACHT.md) §3 (v2.7) | – |
| 10 | later | – | **Generieke I/O** op GP1 (IO12), GP2 (IO7), GP4 (IO18): per pin uit · digitale ingang · digitale uitgang · PWM, met bijnaam; `/json` `ap`, `aq`, `as`. Pas als er een toepassing is | – | Max. 3,3 V op de pinnen |
| 11 | later | onderhoud | **Pagina's apart** in `.h`-bestanden (`/update`, `/advanced`, `/settings`), met vaste `id` per veld i.p.v. zoeken op labeltekst | – | Grote ingreep: apart testen, geen functies tegelijk wijzigen |
| 12 | – | uitrol | **Uitrol:** BADK, INKOM, KEUKEN, WASPL, ZITPL, één per één | [aansluitingen](aansluitingen.md) | Per kamer: zelfde IP als de Photon (Apple Home) |

**Overgenomen uit Vakantiehuizen (3/12):** OTA-beveiliging, geordende `/advanced`, `/json` en Sheet in groepsvolgorde met `herschikKolommen_`, script met menu, teller in NVS met reset-datum uit de browser, waarschuwingsmails. **Niet nodig:** de andere AsyncTCP-versie en de Proliphix-koppeling.

## 4. Open punten

1. **v3.13 testen:** router 2–3 min uit (niet tijdens tv-avond) → nood-AP "ROOM-Eetplaats" verschijnt; met de gsm erop blijft het staan; gsm eraf → room80 vindt de router terug, Diagnose "1 keer weggevallen". `/advanced`: DNS `192.168.0.1 · 8.8.8.8`; Dashboard-rijen blijven komen.
2. **Configbestand room80:** Pixelnamen 5–29 en de DS18B20 heten nog "Testroom …": eventueel hernoemen en de config opnieuw downloaden naar `bin/`.
3. **Browserflash testen** met een reserve-devkit (stappen 2–5 van [CONTROLLER_VERVANGEN](CONTROLLER_VERVANGEN.md)), vóór Maarten het ooit nodig heeft.
4. **Nog thuis te testen:** IO2 aan GND → Generic ADC ±0,00 V · `http://eetplaats.local/` · bewegingslamp 's avonds aan, overdag niet.
5. Pinvolgorde van de RJ45 op het shield (pin 1–8) dezelfde als de klemvolgorde op de tekening?
6. **Zelf loggen (FiDel 4/12).** Volgt het principe **"elke controller logt zelf"** (FiDel 4/12, zie [ZARLAR_OVERDRACHT §4](https://github.com/FidelDworp/zarlardinge-home-automation/blob/main/docs/ZARLAR_OVERDRACHT.md)): voorbeeld = Vakantiehuizen (`gas_url` + loginterval in `/settings`, eigen HTTPS-post). Voor ROOM: `room_script_url` en loginterval in `/settings`; het bewegingsvenster (`mov_window`, nu standaard 60 s) **valt samen met het loginterval** → `w`/`x` = triggers per interval (FiDel wil hetzelfde principe als ACCESS: per 10 min). Het bestaande Apps Script (v1.8, verwacht `{"room":…, …/json}`) kan blijven. Nu logt het Dashboard ROOM om de 5 min (5 × poll-minuten): bij omschakelen de ROOM-URL in het Dashboard leegmaken, anders dubbele rijen. Eerst nagaan: heap met HTTPS-post.

## 5. Referentie uit de Sheet (25/11, room80)

Om later mee te vergelijken:
- **Geheugen:** vrij 64–66 %, grootste blok 223–239 KB, laagste heap ooit 212–223 KB, geen daling over de versies. RSSI −54…−63 dBm.
- **Stabiliteit:** v3.6 liep 72 u zonder herstart. Enige onverwachte herstart: 23/11 ±18:12 = stroompanne; room80 kwam vanzelf terug.
- **Kamer 's avonds:** 23,2–23,7 °C, vocht 28 %, dauwpunt ±9 °C; CO2 540 → 700 ppm, ventilatie 16–37 %; SCD41 23,0–23,4 °C / 35 %.
- **Logging:** elke 5 min, kolommen kloppen; DS 2–6 leeg (room80 heeft 1 DS18B20).

## 6. Praktisch

- **Flashen van op afstand:** Mac via mobiele data + Tailscale ([TECHNIEK §1](TECHNIEK.md#1-compileren-en-flashen)).
- **RPi bijwerken:** `ssh -t fidel@192.168.0.50 'bash ~/update.sh'`.
- **Sheet** lezen via de Google Sheets-koppeling ([TECHNIEK §7](TECHNIEK.md#7-google-sheet-en-apps-script)).

## 7. Andere gesprekken

- **ACCESS** (buitenverlichting): repo `ESP32C6_ACCESS`. N2/E1-drivers in de B&B defect (met Maarten).
- **Vakantiehuizen** (Sjalay/Ysermonde): repo `VAKANTIEHUIZEN`.
- **Systeembreed** (Dashboard, RPi, bridge): repo `Zarlardinge-Home-Automation`.
