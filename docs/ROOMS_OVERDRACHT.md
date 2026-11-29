# Overdracht — project "Rooms" (Zarlar ROOM-controllers)

*Stand 29 november 2026 — Filip Delannoy (FiDel), Zarlardinge (BE)*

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
| **Eetplaats** (room80, testbord) | **v3.14** sinds 28/11 ±22:25 (sun_en gewist, config opnieuw in `bin/`). v3.12 getest (downloaden + terugzetten werkt). v3.13 nog te testen (§4) |
| **B&B** | hardware gebouwd 28/11; opstarten volgens [BANDB](BANDB.md) §5 |
| Dashboard (matrix, logging) | `.60`, v6.6 |
| RPi (portal + Apple Home-bridge) | `.50:3000`, bijgewerkt 26/11 (bridge v0.8.1, tab Lichten met namen) |
| Andere Photon-rooms | nog in productie |

## 3. Plan

| # | Wat | Voor |
|---|---|---|
| 1 | **B&B gaat live** (5 Powerpixels + strook van 12 "Treden") | B&B |
| 1b | **OTA-beveiliging** (zoals Vakantiehuizen v1.18b, 29/11): `/update` weigert bestanden met `VOLLEDIG`, `merged`, `bootloader` of `partitions` in de naam en controleert of de inhoud een firmware is (anders kan een volledig `.bin` via OTA het bord onopstartbaar maken). Een paar regels; eerst GO vragen | alle rooms |
| 2 | later: **Generieke I/O** op GP1 (IO12), GP2 (IO7), GP4 (IO18): per pin uit · digitale ingang · digitale uitgang · PWM, met bijnaam; `/json` `ap`, `aq`, `as`. Pas als er een toepassing is | alle rooms |
| 3 | later: **Pagina's apart** in `.h`-bestanden (`/update`, `/advanced`, `/settings`), met vaste `id` per veld i.p.v. zoeken op labeltekst. Onderhoud | alle rooms |
| 4 | **Uitrol:** BADK, INKOM, KEUKEN, WASPL, ZITPL, één per één volgens [aansluitingen](aansluitingen.md) | |

**Bewust niet:** de andere lessen uit Vakantiehuizen (bv. een andere AsyncTCP-versie) zijn voor ROOM niet nodig.

## 4. Open punten

1. **v3.13 testen:** router 2–3 min uit (niet tijdens tv-avond) → nood-AP "ROOM-Eetplaats" verschijnt; met de gsm erop blijft het staan; gsm eraf → room80 vindt de router terug, Diagnose "1 keer weggevallen". `/advanced`: DNS `192.168.0.1 · 8.8.8.8`; Dashboard-rijen blijven komen.
2. **Configbestand room80:** Pixelnamen 5–29 en de DS18B20 heten nog "Testroom …": eventueel hernoemen en de config opnieuw downloaden naar `bin/`.
3. **Browserflash testen** met een reserve-devkit (stappen 2–5 van [CONTROLLER_VERVANGEN](CONTROLLER_VERVANGEN.md)), vóór Maarten het ooit nodig heeft.
4. **Nog thuis te testen:** IO2 aan GND → Generic ADC ±0,00 V · `http://eetplaats.local/` · bewegingslamp 's avonds aan, overdag niet.
5. Pinvolgorde van de RJ45 op het shield (pin 1–8) dezelfde als de klemvolgorde op de tekening?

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
