# Een defecte room-controller vervangen

Stap voor stap, zonder programmeerkennis. Reken op een halfuur per controller. Je hebt **geen** Arduino-software nodig.

Werkt het ergens niet, stop dan en vraag het aan Filip (of aan Claude, met een foto of de foutmelding).

---

## De rooms

| Room | Vast IP | Adres in de browser | Configbestand in `bin/` |
|---|---|---|---|
| Eetplaats (room80) | `192.168.0.80` | http://eetplaats.local/ | `Eetplaats_config_2026-12-17.json` |
| Gastenkamer | `192.168.0.75` | http://b-b.local/ (of het IP) | `BB_config_2026-12-17.json` |
| Keuken | `192.168.0.78` | http://keuken.local/ | `Keuken_config_2026-12-28.json` (nog niet in de kast geplaatst) |
| Badkamer · Inkom · Wasplaats · Zitplaats | `.76` · `.77` · `.79` · `.81` | `http://<kamernaam>.local/` | na hun overstap op de ESP32 |

De adres-naam (`….local`) volgt uit de kamernaam: kleine letters, spaties en tekens worden een streepje. Het IP-adres werkt altijd.

**Waar zit de controller?** In een kast op de muur rond de schuur, achter de beplanking, zoals die van de gastenkamer boven de buitendeur (foto's in [BANDB](BANDB.md) §6). Schroef enkele planken los en neem de eiken planken weg. Kijk eerst of het probleem niet via het netwerk op te lossen is (herstart via `/settings`, opnieuw flashen via `/update`): dan hoeft de kast niet open.

**Belangrijk:** de nieuwe controller moet **hetzelfde IP-adres** krijgen als de oude. Dan blijven het Dashboard, de Portal op de RPi en **Apple Home** (via de RPi-bridge) gewoon werken, zonder iets opnieuw te koppelen. Het configbestand zet dat IP vanzelf terug (stap 5).

---

## Wat je nodig hebt

- Een **nieuwe ESP32-C6-devkit met 16 MB**, hetzelfde type als de oude (QSZNTEC / DOIT ESPC6-32, twee USB-C-poorten: "UART" en "USB"). Een bord met 4 MB werkt **niet**.
- Een **USB-C-kabel die data doorgeeft** (niet enkel een laadkabel).
- Een **laptop met Google Chrome of Microsoft Edge** (Safari werkt niet).
- Uit de GitHub-repo **FidelDworp/ESP32C6_ROOMS**, map `bin/`, deze twee bestanden (klik erop → knop "Download raw file"):
  - de firmware: `ESP32_C6_ROOM_v…_VOLLEDIG.bin` (de nieuwste versie);
  - het configbestand van de room, bv. `Eetplaats_config_….json`.
- Het **Wi-Fi-wachtwoord** van thuis.

---

## 1. Oude controller eruit

1. **Stroom eraf**: haal de voedingsstekker van de controller uit.
2. **Neem een foto** van de controller op het shield (de printplaat op de Trespa-plaat), met alle stekkers (RoomSense, pixels, thermostaat).
3. Trek de devkit voorzichtig recht uit het shield. De stekkers en het shield blijven zitten.

## 2. Firmware op de nieuwe devkit zetten

1. Steek de USB-C-kabel in de poort **"UART"** van de nieuwe devkit en in de laptop.
2. Open in Chrome **https://espressif.github.io/esptool-js/**.
3. Klik **Connect**, kies de poort in de lijst (iets met "USB" of "usbmodem") en klik **Verbinden**. Er moet "ESP32-C6" verschijnen.
   - Lukt dat niet: hou de knop **BOOT** op de devkit ingedrukt, druk kort op **RESET**, laat BOOT los en probeer opnieuw.
4. Bij **Flash Address** staat `0x0` (laat dat zo). Kies bij **Choose a file** het bestand `…_VOLLEDIG.bin`.
5. Klik **Program** en wacht tot de voortgang klaar is en de tekst stopt (±1 minuut).
6. Kabel eruit.

## 3. Nieuwe controller plaatsen en opstarten

1. Steek de devkit in het shield, **zoals op je foto**.
2. Stroom erop.
3. Wacht een halve minuut.

## 4. Wi-Fi instellen

De nieuwe controller kent het Wi-Fi nog niet en maakt zijn eigen netwerk.

1. Verbind je gsm of laptop met het Wi-Fi-netwerk **"ROOM-Testroom"** (open, geen wachtwoord).
2. Er opent vanzelf een pagina. Zo niet: surf naar **http://192.168.4.1/settings**.
3. Vul **enkel** in:
   - **Room naam**: de naam uit de tabel hierboven (bv. `Eetplaats`);
   - **WiFi SSID** en **wachtwoord** van thuis.
4. Klik **Opslaan & Reboot**.
5. Verbind je gsm of laptop terug met het **gewone Wi-Fi van thuis**.

## 5. Alle instellingen terugzetten

1. Surf naar **http://<kamernaam>.local/settings** (bv. http://eetplaats.local/settings).
   - Werkt dat niet: zoek het IP-adres van de controller in de Telenet-app of op Mijn Telenet bij "Verbonden toestellen" en surf naar `http://<dat-adres>/settings`.
2. Helemaal onderaan, bij **Configuratie bewaren → Terugzetten**: klik **Bestand kiezen** en kies het configbestand van de room.
3. Er verschijnt een lijst met alle instellingen. Kijk één ding na: **"Vast IP"** moet het adres uit de tabel hierboven zijn.
4. Klik **"Deze … instellingen terugzetten"** en bevestig. De controller herstart.
5. Wacht een halve minuut en surf naar het vaste IP, bv. **http://192.168.0.80/**.

**Wachtwoorden en de Wi-Fi-naam staan niet in het configbestand en worden niet overschreven.** De Wi-Fi blijft dus werken zoals je hem in stap 4 instelde.

## 6. Controleren

- De **landingspagina** toont temperatuur en lampen; een lamp aan- en uitzetten werkt.
- Op **/advanced** staat bij "CONTROLLER" een regel **DNS**, en onderaan de firmwareversie.
- Het **Dashboard** (`http://192.168.0.60/`) toont de room weer in de matrix.
- **Apple Home**: de lampen van de room reageren.
- Binnen 5 minuten komt er een nieuwe rij van de room in de Google Sheet "R-ROOMS Log" (het Dashboard post die).

Klaar. Laat Filip weten dat de controller vervangen is.

---

## Als het niet lukt

| Probleem | Oplossing |
|---|---|
| Chrome vindt de devkit niet | Andere USB-C-kabel (veel kabels laden enkel op); poort **"UART"** gebruiken; BOOT + RESET (stap 2.3) |
| De controller herstart telkens, of valt uit als de lampen aangaan | Meet de 5 V op de schroefklem van het shield, met alle lampen aan: minstens 4,7 V. Kijk de 5V-zekeringen na. **Nooit 12 V op die klem** |
| "ROOM-Testroom" verschijnt niet | 1 minuut wachten; stroom eraf en terug erop |
| Na stap 4 geen verbinding met het Wi-Fi van thuis | Wachtwoord fout getypt: de controller maakt na een halve minuut een nood-netwerk "ROOM-<naam>"; daarmee verbinden en stap 4 herhalen |
| Na het terugzetten onbereikbaar | Surf naar het vaste IP uit de tabel; lukt dat niet: Filip bellen |
| Een sensor heeft de verkeerde naam | `/settings` → "Temperatuursensoren": de juiste naam en de kamersensor kiezen → Opslaan (namen volgen het adres) |
| Apple Home reageert niet | Kijk of de controller echt op het vaste IP uit de tabel staat; anders Filip bellen (de RPi-bridge verwacht dat adres) |
