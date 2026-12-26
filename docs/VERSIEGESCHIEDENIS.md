# Versiegeschiedenis

Samengevat. Elke versie in detail: de git-geschiedenis van de repo. Versienummers lopen vanaf v3.9 gewoon door (v3.10, v3.11, …).

## Sketch `ESP32_C6_ROOM`

| Versie | Datum | Wat |
|---|---|---|
| **v3.26** | 26/12/2026 | **Slimme stopcontacten per lamp** (Shelly en Edimax SP-2101W, max. 3 per gewone pixel): veld "Stopcontacten" in `/settings`, volgen de lamp aan/uit in een eigen taak met herkansing; `/json` ongewijzigd |
| **v3.25** | 17/12/2026 | **Oude pixel-restjes in NVS opgeruimd** bij de opstart: `pixel_nick_N` en `pixel_user_on_N` vanaf het aantal pixels, `pixel_on_N` boven de strook (`pixel_on_<FXI>` blijft); namen enkel voor de gewone pixels |
| **v3.24** | 17/12/2026 | **Bron dag/nacht voor het nachtlampje** zoals ACCESS: LDR (kamer, standaard), zonklok (NOAA Zarlardinge, klok uit de Date-header van google.com) of ACCESS (`nt`); bewegingspixels blijven op LDR-donker; `/json` ongewijzigd |
| **v3.23** | 17/12/2026 | **Opslaan zonder herstart** waar het kan (herstart enkel voor kamernaam, Wi-Fi, IP, aantal pixels, optionele sensoren, SCD41-instellingen; label "(herstart nodig)"), vakjes R/G/B bij de eigen kleur per pixel |
| **v3.22** | 12/12/2026 | **DS18B20 op adres, met rol** (kamer · meetpunt): Herscan houdt nummers, ontbrekende sensor "vergeten", config terugzetten via adres, `/json` `f` = kamer en `ah`…`ao` = meetpunten (fout weg: sensor dubbel bij kamer ≠ 1), DS-tabel in `/settings` |
| **v3.21** | 12/12/2026 | **OTA enkel ROOM-firmware:** herkenningstekst in de firmware, `/update` breekt af zonder (na de vergissing met de VAKANTIEHUIZEN-sketch op de gastenkamer, 11/12) |
| v3.20 | 5/12 | **kWh-teller** per lamp en totaal (NVS om het kwartier en vóór een herstart, knop "Op 0"); `/json` `pw` en `kwh` |
| v3.19 | 5/12 | Vermogen live op `/advanced` via nieuw adres `/watt` (elke 3 s); geen `/json`-wijziging |
| v3.18 | 5/12 | **Vermogen per lamp:** W per pixel en voor de strook in `/settings` (NVS `px_watt`, ook in de config-export); `/advanced` toont vermogen nu per lamp en het totaal |
| v3.17 | 5/12 | **`/json` in groepsvolgorde** (identiteit · temperaturen · vocht/lucht · verwarming · licht/beweging · verlichting · in/uitgangen · diagnose); zelfde 38 sleutels en waarden |
| v3.16 | 5/12 | **`/advanced` geordend** (zoals VAKANTIEHUIZEN v1.18b): Verwarming en ventilatie · Verlichting · **Metingen** (één tabel Temp/Vocht/CO₂/Status) · Licht en beweging (MOV met triggers/min) · Controller |
| v3.15 | 5/12 | **OTA-beveiliging** (zoals VAKANTIEHUIZEN v1.18c): `/update` weigert VOLLEDIG/merged/bootloader/partitions op naam, en elk bestand zonder app-beschrijving (byte 32 magic `0xABCD5432`) |
| v3.14 | 28/11 | Oude NVS-sleutel `sun_en` (zonlichtsensor) wordt bij de opstart gewist; kop van de sketch ingekort (changelog staat hier) |
| **v3.13** | 28/11 | **Netwerklessen** (uit VAKANTIEHUIZEN v1.14b–d): vast IP met DNS router + 8.8.8.8, nagekeken na verbinden en elke minuut, regel DNS op /advanced; setupmodus enkel AP; nood-AP zoekt niet naar de router zolang er iemand op zit; geen SNTP (datum/tijd in de kop van de browser) |
| **v3.12** | 28/11 | **Config bewaren en terugzetten** (zoals VAKANTIEHUIZEN v1.16/v1.17): `/config.json` (alle NVS-sleutels met label, volgorde van /settings, wachtwoorden `***`, blobs hex), `POST /config_restore` (type uit `CFG_LABELS`), blok "Configuratie bewaren" op /settings; `…_VOLLEDIG.bin` + CONTROLLER_VERVANGEN |
| v3.11 | 26/11 | /advanced: schakelaar van nachtlampjes en manuele pixels = echte stand (leek omgekeerd); live strookinstellingen onder de strookrij; snelheid 2–60 s; strooknaam achteraan in `/capabilities` |
| v3.10 | 26/11 | **Lange effectstrook:** max. 20 gewone pixels + strook 0–300 op dezelfde lijn; regenboog en kleurwissel; max. stroom met afzwakking; lengte live; `t`/`u` één teken extra; migratie van de v3.8b-strook |
| v3.9 | 26/11 | LDR elke 2 s, uitgevlakt, donker met hysterese (+5) en 10 s stabiliteit (nachtlampjes reageren binnen ±10 s, was tot een minuut) |
| v3.8b.1 | 26/11 | Effectstrook live (eigen formulier, `/set_fx`, geen herstart); instellingenformulier via POST (strookvelden kwamen via GET nooit aan) |
| v3.8b | 26/11 | **Pixel-effecten:** één effectstrook met 4 effecten en één tegel; DS18B20 niet-blokkerend (geen 0,75 s stilstand van de lus meer) |
| v3.8.1 | 26/11 | Vorstbeveiliging pas 3 min na de opstart (geen verwarmingsvraag meer bij een herstart) |
| v3.8a | 25/11 | **Pixelmodi** per pixel (manueel, beweging MOV1/MOV2, nachtlampje), eigen kleur per pixel; `u` één teken per pixel |
| v3.8 | 25/11 | **Verwarmingslogica zoals de Sjalay:** effectief setpoint `ak`, hysterese, dauwpuntbeveiliging aan/uit, minimum setpoint, 30 °C-veiligheid |
| v3.7–v3.7.1 | 25/11 | **Temperatuurbewaking:** max. 6 DS18B20's (`an`, `ao`), fouten per sensor, DHT22 5 min geldig, vocht valt terug op de SCD41, sensoroverzicht; SCD41-terugval ook op de landingspagina |
| v3.6–v3.6.3 | 22–25/11 | **WiFi robuuster + mDNS** (nood-AP met normale werking), OTA-voortgangspagina + `/ver`, paginatitels met de kamernaam, CO2-referentie SCD41 instelbaar (420 ppm) |
| v3.5–v3.5.3 | 20–22/11 | **Temperatuurveiligheid** (−10 °C, terugval, `null`, vorstbeveiliging), veilige OTA, opruimen (stof, zon, lichtstraal weg; Generic ADC `ar`), LDR omgekeerd (100 = licht) |
| v3.4–v3.4.5 | 9–11/11 | SCD41 via I2C (`al`, `am`), I2C op IO13 (USB CDC uit), ventilatie op CO2 instelbaar, eigen DHT22-uitlezing (einde van de watchdog-herstarts), NVS opruimen |
| v3.0–v3.3 | 3–7/11 | **Matter weg** (grootste vrije blok van ±30 naar ±245 KB), landingspagina, versie + diagnose, TSL2561 weg |
| v2.x | tot mei 2026 | Matter-tijdperk op de ESP32 (Apple Home rechtstreeks): `/capabilities` (v2.22), geheugenwinst met char-buffers en gestreamde pagina's (v2.5–v2.10), crash-stabiliteit (v2.20) |

## Apps Script `ROOM_GoogleScript.gs`

| Versie | Datum | Wat |
|---|---|---|
| **v1.11** | 5/12/2026 | **Waarschuwingsmails** (installeren en testmails nog te bevestigen) per kamer: geen gegevens > 30 min, < 10 °C, vocht > 80 %, CO₂ > 2000 ppm gedurende 30 min; herstelmail, max. 1 per 6 u; menu + Testmails sturen, Alarmen wissen |
| v1.10 | 5/12 | Kolommen "Vermogen (W)" en "Verbruik (kWh)" na "Bed" (45 kolommen) |
| v1.9 | 5/12 | "Pixel mode" (`u`) als tekst (apostrof ervoor): de nullen vooraan blijven |
| v1.8 | 5/12 | **Kolommen in groepsvolgorde**, zoals `/json` v3.17; `herschikKolommen_` verplaatst de bestaande kolommen met hun data (eerste post of Installeren / herstellen); A–C en de filter blijven |
| v1.7 | 5/12 | Menu **"Rooms"** in de Sheet (zoals VAKANTIEHUIZEN v1.6): Installeren / herstellen · Kamerlijst herbouwen, met melding rechtsonder; `archiveerEnNieuweKoppen` weg, `setupHeaders` intern; kop ingekort |
| v1.6a | 28/11 | Kamerfilter begint op rij 1 (zwarte balk): de filterknopjes staan niet meer in de kolomkoppen (zoals VAKANTIEHUIZEN v1.3b). Criterium = formule "koprij of gekozen kamer" |
| v1.6 | 20/11 | 43 kolommen uit één lijst (stof, zon en lichtstraal weg; DS 4–6, `ak`, SCD41, GP1–GP4 erbij), `null` = lege cel, altijd naar tabblad "Data", kamerfilter in C1, `archiveerEnNieuweKoppen()` (oude rijen naar "Archief v1.5") |
| v1.1–v1.5 | maart 2026 | Schema a..ak (37 kolommen), `P=`-pixelstring, opmaak koppen, 2 bevroren rijen |
