// ESP32-C6 ROOM v3.13 — 28 nov 2026 — zonder Matter
// Zarlar thuisautomatisering — Room controller (Apple Home via de RPi-bridge, niet meer via Matter op de ESP32)
// Filip Delannoy — Zarlardinge (BE)
//
// ARDUINO IDE (sinds v3.4.2): Tools → USB CDC On Boot = **Disabled**. Seriële monitor en flashen via de
//   USB-C-poort "UART" van de devkit (115200 baud). De poort "USB" (IO12/IO13) wordt niet meer gebruikt.
//
// PARTITIETABEL: Compileer met "partitions.csv" in de schetsmap (Custom partition scheme):
//   nvs (20 KB), otadata (8 KB), app0 (6 MB), app1 (6 MB), spiffs (~4 MB)
//
// v3.13 (28nov26): NETWERKLESSEN (uit VAKANTIEHUIZEN v1.14b-d, FiDel 28/11). (1) Vast IP: DNS = router + 8.8.8.8
//                 (reserve), na het verbinden en elke minuut nagekeken (leeg -> opnieuw gezet); regel "DNS" bij
//                 CONTROLLER op /advanced. (2) Setupmodus (nog geen WiFi): enkel AP (geen zoekende client die de radio
//                 van kanaal laat springen). (3) Nood-AP: zolang er iemand op het AP zit, zoekt de controller niet naar
//                 de router (geen WiFi.reconnect, autoreconnect uit); daarna weer zoals voorheen. (4) Geen SNTP meer
//                 (configTzTime crashte op het Ysermonde-bord): de datum/tijd in de kop komt van de browser.
// v3.12 (28nov26): CONFIG BEWAREN EN TERUGZETTEN (FiDel 28/11, overgenomen uit VAKANTIEHUIZEN v1.16/v1.17).
//                 (1) GET /config.json: alle sleutels van NVS "room-config" (automatisch overlopen) met label en
//                 waarde, in de volgorde van /settings; wachtwoorden als ***; blobs (px_cols, fx) als hex; ?dl=1 =
//                 download <kamer>_config_<datum>.json (datum van de browser, ?d=). (2) POST /config_restore: de
//                 browser leest het bestand, toont een voorbeeld en stuurt "sleutel<TAB>waarde"-regels; de controller
//                 schrijft met het type uit CFG_LABELS (bool/int/uchar/ulong/float/tekst/hex-blob) en herstart.
//                 Niet teruggezet: wachtwoorden, Wi-Fi-naam, DS18B20-adressen/-aantal, sleutels zonder label.
//                 (3) /settings: blok "Configuratie bewaren" (Bekijken, Downloaden, Terugzetten). Nieuwe NVS-sleutel?
//                 Eén regel in CFG_LABELS.
// v3.11 (26nov26): /ADVANCED + STROOKNAAM (FiDel 26/11). (1) Schakelaar van nachtlampjes en manuele pixels toont of
//                 de lamp echt brandt (t); bij bewegingslampen blijft het "altijd aan" (u). Ook bij verversen. (Was:
//                 nachtlampje toonde "handmatig omgeschakeld" → leek omgekeerd.) (2) Onder de rij van de strook: modus,
//                 effect, eigen kleur, snelheid, helderheid, max. stroom + "Toepassen" (/set_fx, geen herstart).
//                 Aantal pixels en naam blijven in /settings. (3) Snelheid 2–60 s per golf (was 2–20).
//                 (4) /capabilities: naam van de strook achteraan (index = aantal gewone pixels, zoals in t).
//                 Geen /json-wijziging.
// v3.10 (26nov26): LANGE EFFECTSTROOK (beslist door FiDel 26/11). Twee soorten pixels: gewone pixels/Powerpixels
//                 (max. 20, naam/modus/kleur per pixel) en daarna op dezelfde datalijn één effectstrook van N pixels
//                 (0–300, geen instellingen per pixel). Effecten: vast, samen ademen, één voor één ademen, looplicht,
//                 regenboog, kleurwissel. Max. stroom (A, standaard 4): afzwakking op basis van de geschatte stroom
//                 (60 mA per pixel bij vol wit). >100 pixels: 25 beelden/s (anders 40). Lengte ook live via
//                 "Toepassen". /json: t en u één teken extra voor de strook (index = aantal gewone pixels).
//                 Migratie: oude strook "van X tot Y" achteraan → gewone pixels = X, strook = Y−X+1.
// v3.9 (26nov26): LDR SNELLER. De LDR werd maar één keer per minuut gelezen (trage metingen) → nachtlampjes en
//                 bewegingslampen reageerden tot een minuut te laat op dag/nacht. Nu: elke 2 s lezen, uitgevlakt;
//                 "donker" met hysterese (donker onder de drempel, licht pas boven drempel + 5) en een wissel pas na
//                 10 s stabiel (geen knipperen bij iemand voor de sensor). m en o volgen mee. Geen /json-wijziging.
//                 (Versienummers vanaf nu gewoon doorlopend: v3.9, v3.10, ...)
// v3.8b.1 (26nov26): EFFECTSTROOK LIVE + SETTINGS VIA POST. De strookvelden stonden achteraan het grote
//                 instellingenformulier (GET) en kwamen nooit aan (na opslaan telkens weer −1, FiDel 26/11): de
//                 adresregel werd met 8 pixels te lang. (1) Effectstrook: eigen formulier met knop "Toepassen" →
//                 /set_fx, meteen actief en bewaard, geen herstart; bij een ander bereik krijgen de oude strookpixels
//                 hun eigen modus terug. (2) Groot formulier verstuurt via POST (lengte geen probleem meer, ook niet
//                 met 17+ pixels); /save_settings aanvaardt GET en POST. Geen /json-wijziging.
// v3.8b (26nov26): PIXEL-EFFECTEN (beslist door FiDel 26/11: één strook).
//                 (1) Effectstrook in /settings: pixel X tot Y, naam, modus (manueel / beweging MOV1 / MOV2 /
//                 nachtlampje, zoals de pixels), effect (vast · samen ademen · één voor één ademen · looplicht),
//                 kamerkleur of eigen kleur, snelheid (2–20 s per golf), max. helderheid (%). Standaard uit.
//                 (2) updateEffect(): ±40 beelden/s, enkel voor de strook; aan/uit zacht met de dimtijd. De gewone
//                 fade-engine slaat de strookpixels over.
//                 (3) Landingspagina en /advanced: één tegel/rij voor de strook; tik volgens de modus.
//                 (4) DS18B20 niet-blokkerend in de loop: conversie starten, 750 ms later uitlezen (was delay(750),
//                 dat de lus en dus elk effect telkens 0,75 s stillegde). Blokkerend enkel nog bij opstart en rescan.
//                 /json ongewijzigd (t en u bevatten de strookpixels). NVS: één key "fx" (blob).
// v3.8.1 (26nov26): VORSTBEVEILIGING NA DE OPSTART. Vóór de eerste meting gold "geen geldige temperatuur" en de
//                 vorstbeveiliging rekende haar kwartier "aan" vanaf millis() = 0 → na elke herstart kort b = 1 (Sheet
//                 25/11 22:10). Nu: de eerste 3 min na de opstart zonder geldige temperatuur geen verwarming (melding
//                 "Wacht op eerste meting"); daarna telt de vorstbeveiliging (15 min aan / 45 min uit) vanaf het moment
//                 dat er geen geldige temperatuur is. Geen /json-wijziging.
// v3.8a (25nov26): PIXELMODI (beslist door FiDel 25/11).
//                 (1) Per pixel een modus in /settings: manueel · beweging MOV1 · beweging MOV2 · nachtlampje.
//                 Standaard (geen NVS): pixel 0 = MOV1, pixel 1 = MOV2 (als MOV2 aan), rest manueel = gedrag van
//                 voorheen. Beweging: aan bij beweging in het donker, niet in BED-modus; tik = automatisch ↔ altijd
//                 aan (persistent). Nachtlampje: aan zolang donker (LDR onder de drempel), uit in BED-modus; tik =
//                 handmatig omschakelen tot de volgende dag/nacht-overgang. Meerdere pixels per PIR mogelijk.
//                 (2) Eigen kleur per pixel (optioneel); anders de kamerkleur.
//                 (3) /json u: één teken per pixel (1 = altijd aan / handmatig), was vast 2 tekens; eerste twee
//                 tekens zelfde betekenis. y/z = een MOV1-/MOV2-pixel brandt. t ongewijzigd.
//                 (4) /toggle_pixel en /toggle_pixel_mode doen hetzelfde per modus (Portal/RPi blijven werken).
//                 NVS: px_modes (string), px_ovr (string), px_cols (blob). Oude pixel_mode_0/1 eenmalig overgenomen.
// v3.8 (25nov26): VERWARMINGSLOGICA ZOALS DE SJALAY.
//                 (1) Effectief setpoint = dauwpuntbeveiliging aan (en vochtmeting) ? max(setpoint, dauwpunt + marge)
//                 : setpoint. Nieuwe /json-key ak (1 decimaal), achteraan. c blijft het ingestelde setpoint.
//                 (2) Echte hysterese: AAN onder effectief − hyst/2, UIT boven effectief + hyst/2 (was: aan onder
//                 effectief − 0,5, uit erboven, zonder band).
//                 (3) Thuis + thermostaatcontact: b = thermostaat OF dauwpuntbeveiliging (met dezelfde hysterese).
//                 (4) Veiligheid: altijd UIT vanaf 30 °C kamertemperatuur; zonder geldige temperatuur vorstbeveiliging (v3.5).
//                 (5) /settings: dauwpuntbeveiliging aan/uit (dew_en, aan), marge −10…+10 °C (was 0,5…5), hysterese
//                 0,2…5,0 °C (hyst, 1,0), minimum setpoint 2…25 °C (sp_min, 10) = onderkant van de schuifbalken;
//                 een lager opgeslagen setpoint wordt mee opgetrokken.
//                 (6) Landingspagina: "21,3° (→ 18,4°)" met het echte doel (ak), "tegen condensatie" als het dauwpunt
//                 het doel optrekt. /advanced: effectief setpoint, hysterese, condensbeveiliging.
// v3.7.1 (25nov26): TERUGVAL SCD41 OOK IN DE PAGINA'S. Landingspagina toonde "–°" als DS18B20 en DHT22 weg waren
//                 (room regelde wel op de SCD41): nu DS18B20 → DHT22 → SCD41 (al, ≠ 0), zoals /advanced. /advanced:
//                 bron en melding blijven na de automatische verversing (JS leidt ze af uit f, e, al). Mee aangepast
//                 in de overkoepelende repo: RPi index.html en Apple Home-bridge (module.js). Geen /json-wijziging.
// v3.7 (25nov26): TEMPERATUURBEWAKING (zoals de Sjalay).
//                 (1) Max. 6 DS18B20's (was 4). /json: ah, ai, aj (sensor 2–4) en NIEUW an, ao (sensor 5–6);
//                 alle vijf altijd aanwezig, null als de sensor ontbreekt of geen geldige meting heeft
//                 (vroeger weggelaten). Bijnamen en primaire keuze ook voor 5 en 6.
//                 (2) Per DS18B20 fouten op rij en totaal (CRC of buiten bereik). 3 op rij → meteen "ontbreekt"
//                 (naast de 3-min-regel van v3.5); eerste goede meting → terug. 85,0 °C (opstartwaarde) genegeerd.
//                 (3) DHT22: laatste geldige meting blijft max. 5 min geldig (één mislukte lezing gaf vroeger
//                 meteen vocht 0); fouten op rij en leeftijd in Diagnose. Vocht (h) en dauwpunt (i) vallen terug
//                 op de SCD41 als de DHT22 weg is; bron van het vocht op /advanced.
//                 (4) /advanced: tabel "Alle temperatuursensoren" (DS18B20's, DHT22, SCD41 met status).
// v3.6.3 (25nov26): CO2-REFERENTIE SCD41 INSTELBAAR. Nieuwe instelling "CO2 buitenlucht" (NVS scd_ref, 380–500 ppm,
//                 standaard 420; fabriekswaarde ASC was 400 → nachtwaarden room80 395–410 ppm). Wordt bij elke start
//                 van de SCD41 als ASC-streefwaarde gezet (niet persistent in de sensor: geen slijtage) en gebruikt door
//                 "Kalibreren in buitenlucht" (FRC, was vast 425). Diagnose toont de referentie. Geen /json-wijziging.
// v3.6.2 (25nov26): PAGINATITELS MET DE KAMERNAAM (browser-tab): landingspagina "<kamer>" (was "Zarlar"),
//                 OTA "<kamer> - OTA" (was "OTA"), status "<kamer> - Status" (was zonder streepje).
//                 Settings was al "<kamer> - Settings". Kamernaam veilig ge-escaped. Geen andere wijzigingen.
// v3.6.1 (25nov26): OTA-VOORTGANGSPAGINA (overgenomen uit Vakantiehuizen v1.13, handleOtaPage()).
//                 (1) Nieuwe route GET /ver → platte tekst "versie|uptime_s" (bv. "v3.6.1|12"). /json ongewijzigd.
//                 (2) /update: upload via JavaScript (XMLHttpRequest + FormData, veldnaam "update") naar de
//                 bestaande POST /update, met voortgangsbalk (% en KB) en meldingsregel; "Nu actief: ROOM vX".
//                 (3) Na "Update succesvol" (of een verbroken verbinding) vraagt de pagina elke 2 s /ver op:
//                 lage uptime → "Terug online: ROOM vX (na N s)" (+ waarschuwing bij dezelfde versie) en na 3 s
//                 naar /advanced; na 30 s nog de oude uptime → "herstartte niet"; na 180 s → geen antwoord.
//                 POST-handler (v3.5.1) en uploaden met curl ongewijzigd.
// v3.6 (22nov26): WIFI ROBUUSTER + mDNS TERUG.
//                 (1) Geen modem-slaap (WiFi.setSleep(false)); WiFi-hostnaam = mDNS-naam (herkenbaar in de router).
//                 (2) Zelf blijven herverbinden: zolang de verbinding weg is, elke 30 s WiFi.reconnect() (was één
//                 poging bij het wegvallen). Na 15 min zonder WiFi (en niemand op het nood-AP) → herstart; reden
//                 "WiFi weg > 15 min" in de herstartgeschiedenis.
//                 (3) AP-setupmodus (geen metingen, geen verwarming) enkel nog als er geen WiFi ingesteld is (SSID
//                 "netwerknaam" of leeg). Is er wel een SSID maar geen router (bv. na een stroompanne start de
//                 ESP32 sneller dan de router): NOOD-AP "ROOM-<naam>" op 192.168.4.1, maar de controller blijft de
//                 router proberen en sluit het nood-AP zodra de verbinding er is. Sensoren, verwarming en
//                 vorstbeveiliging blijven werken. Voorheen bleef hij dan voor altijd in AP-mode zonder verwarming.
//                 (4) mDNS terug: <kamernaam>.local (kleine letters, a-z/0-9/-, bv. "Eetplaats" → eetplaats.local), na
//                 elke (her)verbinding opnieuw gestart.
//                 (5) Diagnose: WiFi verbonden sinds, aantal keer weggevallen + laatste reden, mDNS-naam.
//                 Geen /json-wijzigingen.
// v3.5.3 (22nov26): LDR OMGEKEERD (beslist door FiDel 22/11, zoals de Sjalay).
//                 (1) /json m = licht: 100 = licht, 0 = donker (was 100 = donker). Ook op /advanced en serieel.
//                 (2) "LDR dark threshold": donker = ONDER deze waarde (was boven). De bewaarde drempel wordt
//                 bij de eerste opstart eenmalig omgerekend (nieuw = 100 − oud, NVS-vlag ldr_inv), zodat de
//                 bewegingslampen op hetzelfde lichtniveau aangaan als voorheen.
//                 (3) Nacht (o) volgt die drempel (was vast 50).
//                 Mee aangepast in de overkoepelende repo: Dashboard-Matrix v6.5 (kolom 12) en RPi matrix.html.
//                 Google Sheet: kolom N "Licht LDR" draait om vanaf de flash van v3.5.3.
// v3.5.2 (22nov26): OPRUIMEN + GENERIC ADC (beslist door FiDel 22/11).
//                 (1) Stofsensor (Sharp) volledig weg: code, instelling, /json-key l. IO12 en IO7 zijn nu
//                 gewone ingangen zonder pull-up (IO12 werd vroeger als uitgang gestuurd).
//                 (2) Zonlicht weg: /json-key n (was altijd 0 — de zon komt van S-OUTSIDE).
//                 (3) Lichtstraal ("beam") vervangen door GENERIC ADC op GP3 (IO2): spanning in volt,
//                 /json-key ar (2 decimalen) of null als hij uit staat. Instellingen: aan/uit, bijnaam
//                 (getoond op /advanced en de landingspagina) en factor voor een spanningsdeler
//                 (standaard 1,00). Meetbereik op de pin zelf 0…±3,1 V. Keys aa/ab en "Beam threshold" weg.
//                 GAS v1.6 logt l, n, aa, ab al niet meer; ar komt in kolom AP "GP3 (V)".
//                 (4) Oude NVS-keys dust_en, beam_en, beam_thresh worden bij de opstart eenmalig gewist.
//                 (5) Herstartgeschiedenis: bij een geplande herstart (OTA, /reboot, instellingen opslaan,
//                 factory reset) staat weer de echte oorzaak, niet de /json-opvraging van het Dashboard
//                 die in de 3 s wachttijd binnenkwam.
// v3.5.1 (22nov26): VEILIGE OTA (les uit Sjalay v1.10, en onze eigen Diagnose #29 van 20/11).
//                 (1) Bij de start van een upload eerst een vorige, afgebroken upload opruimen (Update.abort()).
//                 Voorheen bleef Update dan "bezig" en faalde elke volgende upload tot een /reboot.
//                 (2) Update.begin() wordt gecontroleerd; lukt dat niet, dan wordt er niets geschreven.
//                 (3) "Update succesvol" alleen als Update.end(true) echt gelukt is (vlag ota_done). Voorheen
//                 meldde een afgebroken upload "succes" (geen fout gezien) en herstartte in de oude firmware.
//                 (4) "Update mislukt!" toont de reden (eerste fout: start/schrijven/afronden/onvolledig).
//                 (5) Herstart 3 s na het antwoord vanuit loop() i.p.v. delay() in de webserver-taak, zodat het
//                 antwoord ook via een trage verbinding (4G/Tailscale) aankomt. Idem voor /reboot,
//                 'Instellingen opslaan' en /factory_reset.
//                 (6) Diagnose: aantal mislukte uploads sinds de opstart + laatste reden.
//                 Geen /json-wijzigingen.
// v3.5 (20nov26): TEMPERATUURVEILIGHEID (beslist door FiDel 20/11, melding uit het Sjalay-gesprek).
//                 (1) Grens geldige temperatuur −10…40 °C (was 5…40, vaste waarden in de code): onder 5 °C
//                 werden beide sensoren "defect", room_temp werd 0,0 en de verwarming ging eindeloos aan.
//                 Eén paar constanten SENSOR_TEMP_MIN/MAX voor regeling én weergave.
//                 (2) Terugval DS18B20 → DHT22 → SCD41-temperatuur (al), met melding en bron.
//                 (3) Geen geldige temperatuur → VORSTBEVEILIGING: verwarming 15 min per uur aan (b), rode
//                 melding. Thuis + thermostaatcontact volgt zoals voorheen de thermostaat aan de muur.
//                 (4) /json: e (DHT22) en f (DS18B20) = null bij een ongeldige meting (was 0,0); ook de extra
//                 DS18B20's (ah–aj). Dashboard, RPi-roompagina, Matter-bridge en GAS v1.6 lezen null als
//                 "geen waarde". JS op /advanced en de landingspagina vangen null op.
//                 (5) DS18B20 zonder geldige meting gedurende 3 min = ongeldig (NaN). Voorheen bleef bij een
//                 losgetrokken sensor de laatste waarde eeuwig staan (CRC-fout → "vorige waarde bewaren").
//                 Ook ds_count = 0 → ongeldig (was 0,0 °C, binnen het nieuwe bereik zou dat "geldig" zijn).
//                 (6) Dauwpuntalarm (j) vergelijkt met de kamertemperatuur in plaats van enkel de DS18B20.
// v3.4.5 (11nov26): NVS OPRUIMEN. NVS (20 KB) zat praktisch vol (496/630 vakjes; NVS houdt altijd één pagina
//                 van 126 vrij) → de herstartgeschiedenis (en mogelijk instellingen) konden niet meer bewaard
//                 worden. Vermoedelijke oorzaak: oude Matter-gegevens van vóór v3.0. Diagnose toont nu per
//                 naamruimte hoeveel vakjes ze inneemt en welke "niet van deze sketch" zijn. Knop "Ongebruikte
//                 NVS-gegevens wissen" (met bevestiging) wist alles behalve room-config (instellingen), crash-log
//                 (diagnose), nvs.* (WiFi), phy en misc; uitgevoerd in loop(), daarna herstart.
// v3.4.4 (11nov26): HERSTARTS DOOR DE DHT22 OPGELOST + NVS IN DIAGNOSE.
//                 (1) Herstart 10/11 = "Watchdog (interrupt)" tijdens "DHT22 lezen" (ook v3.2 en de Sjalay).
//                 Oorzaak: de Adafruit-bibliotheek zet de interrupts uit en wacht dan op 80 flanken met elk een
//                 time-out van 160 000 lussen, zonder te stoppen bij een fout. Hapert de sensor, dan staan de
//                 interrupts seconden uit; de C6 heeft maar één kern → interrupt-watchdog (300 ms) → herstart.
//                 Nu een eigen uitlezing (dhtRead22): tijd via de klokteller van de processor, max. 100 µs per
//                 flank, stoppen bij de eerste fout → interrupts hooguit ±5 ms uit. Bibliotheek DHT niet meer
//                 nodig. Mislukte meting = NaN, zoals voorheen; /json en Sheet ongewijzigd.
//                 Diagnose: "DHT22" met aantal mislukte metingen sinds de opstart.
//                 (2) "Vorige herstarts" bleef op #19 staan: het bewaren in NVS mislukte. Diagnose toont nu de
//                 NVS-bezetting (vakjes gebruikt/vrij) en een melding als het bewaren van de geschiedenis mislukt.
// v3.4.3 (9nov26): VENTILATIE OP CO2 INSTELBAAR. Was vast 400–800 ppm → 0–100 % (te hevig: 876 ppm gaf al 100 %).
//                 /settings, rij "Ventilatie (CO2)": "CO2 voor 0 %" (NVS co2_lo, standaard 600 ppm) en "CO2 voor
//                 100 %" (NVS co2_hi, standaard 1200 ppm), rechtlijnig daartussen. Bovenwaarde minstens 100 ppm boven
//                 de onderwaarde (gecontroleerd in de browser en bij het opslaan). Zonder geldige CO2-meting geldt
//                 de schuifbalk, zoals voorheen. /json ongewijzigd (g = ventilatie %).
// v3.4.2 (9nov26): I2C OP IO13 WERKT. Oorzaak "SCD41 ontbreekt" (en vroeger de "defecte" TSL2561): IO12 en IO13
//                 zijn op de ESP32-C6 de datalijnen D-/D+ van de ingebouwde USB (USB-serieel/JTAG). Die
//                 hield IO13 vast, zodat I2C er niet op kon. Het shield blijft zoals het is (SDA IO13, SCL IO11):
//                 (1) compileren met USB CDC On Boot = Disabled → Serial = UART0 = USB-C-poort "UART";
//                 (2) bij het opstarten de USB-functie van IO12/IO13 uitschakelen (pad + pull-ups), zodat het
//                 gewone pinnen zijn (IO13 = SDA, IO12 = stof-LED, later GP1). Compileren met CDC aan geeft
//                 nu een foutmelding. Voeding, flashen en seriële monitor via de poort "UART".
// v3.4.1 (9nov26): DIAGNOSE SCD41. Als de SCD41 niet antwoordt, toont /settings → Diagnose nu (1) bij welke
//                 stap het misliep, met de foutmelding van de Sensirion-bibliotheek, en (2) een I2C-scan:
//                 welke adressen op IO13/IO11 antwoorden (0x62 = SCD41). Zo is zonder seriële kabel te zien of
//                 het aan de sensor, de draden of de code ligt. Verder niets gewijzigd, /json ongewijzigd.
// v3.4 (9nov26): SCD41 (CO2 + temperatuur + vocht via I2C), naar voren gehaald in het verbeterplan.
//                 (1) Bibliotheek "Sensirion I2C SCD4x" (v1.1.0, + "Sensirion Core"). I2C op IO13 (SDA) /
//                 IO11 (SCL), 100 kHz, adres 0x62 — alleen gestart als de SCD41 aan staat in /settings.
//                 (2) Niet-blokkerend: de sensor meet zelf elke 5 s (periodieke meting); de loop kijkt om de
//                 5 s of er een nieuwe waarde klaarstaat en leest die in enkele ms. 3 fouten op rij of 60 s
//                 zonder geldige meting → "ontbreekt" (waarden 0); elke 60 s een nieuwe poging.
//                 (3) CO2 via PWM weg: pulseIn(), readCO2() en CO2_PWM (IO18) verdwenen; IO18 is vrij (GP4, v3.9).
//                 (4) /json: k = CO2 (ppm, stuurt de ventilatie zoals voorheen, 400–800 ppm → 0–100 %).
//                 NIEUW achteraan: al = SCD41-temperatuur (°C, 1 decimaal), am = SCD41-vocht (%). 0 = geen meting.
//                 Alle bestaande keys ongewijzigd. De DHT22 blijft de bron voor vocht en dauwpunt.
//                 (5) /advanced: extra rijen "SCD41 temp" en "SCD41 vocht". /settings: "SCD41 (CO2)" vervangt
//                 "CO2" (zelfde NVS-sleutel co2_en), ASC aan/uit (scd_asc, standaard aan), temperatuuroffset
//                 (scd_toff, standaard 4,0 °C), knop "Kalibreren in buitenlucht" (FRC 425 ppm, pas na 3 min
//                 meten; uitgevoerd in de loop, niet in de webtaak). Diagnose: SCD41-toestand, serienummer,
//                 leesfouten, laatste kalibratie. (6) Geen sensormetingen in AP-mode (en dan ook geen verwarmingsvraag).
// v3.3 (7nov26): STABILITEIT. (1) TSL2561 volledig weg: bibliotheek, I2C-start (Wire), instelling
//                 "Zonlicht" (NVS sun_en), UI-rij en loop-uitlezing. De sensor hoort niet meer op een room
//                 (ROOM-standaard v1.1); /json-key n blijft bestaan met waarde 0. Aanleiding: 4 herstarts
//                 door de interrupt-watchdog in de 48 u-test van v3.2, met een defecte TSL2561 op het testbord.
//                 (2) "LAATSTE STAP": de sketch noteert wat hij aan het doen is (loop: WiFi, pixels, DHT22,
//                 DS18B20, NVS…; web: laatste pagina/opdracht) in RTC-geheugen dat een herstart overleeft
//                 (niet een stroomonderbreking). Bij de volgende opstart wordt dat met de reden en de uptime
//                 vóór de herstart bewaard in NVS ("crash-log": h1–h3) en getoond in /settings → Diagnose
//                 ("Vorige herstarts"). Zo is de oorzaak van een watchdog of crash via de browser te zien,
//                 zonder seriële kabel. "Wissen" wist nu ook die lijst. /json en bediening ongewijzigd.
// v3.2 (5nov26): VERSIE EN DIAGNOSE ZICHTBAAR. Eén #define ROOM_VERSION, getoond onderaan de
//                 landingspagina, in de kop van /advanced, /update en /settings en bij het opstarten.
//                 /settings: blok "Diagnose" met versie, uptime, reden laatste herstart
//                 (esp_reset_reason: stroom, software/OTA, crash, watchdog, spanningsdip),
//                 aantal opstarts (NVS "crash-log"/"boots"), geheugen (vrij %, grootste blok,
//                 laagste ooit) en WiFi-signaal. De vroegere "Crashteller" heet nu "Lage-heap meldingen"
//                 (dat is wat hij telt: grootste blok < 25 KB). Geen nieuwe /json-keys, geen andere bediening.
// v3.1 (3nov26): LANDINGSPAGINA (zoals de Sjalay). "/" = eenvoudige pagina voor iedereen
//                 (landing.h): temperatuur + setpoint-schuifbalk, een tegel per lamp (pixelnamen;
//                 MOV-pixels wisselen tussen automatisch en altijd aan), kleur, bed-modus,
//                 thuis/weg, ⚙ naar de technische pagina. De vroegere statuspagina staat nu op
//                 /advanced. Menu op elke pagina: 🏠 (landingspagina) + Status (/advanced).
//                 BESTANDEN: ESP32_C6_ROOM.ino + landing.h, samen in de map ESP32_C6_ROOM.
//                 /json, endpoints en NVS ongewijzigd.
// v3.0 (3nov26): ZONDER MATTER (Master §7.9 / §16, Portal Plan F6). Weg: Matter-includes, de 8
//                 endpoints (thermostaat, vocht, MOV1, MOV2, kleurlicht, SW1-SW3) + callbacks,
//                 update_matter_sensors() + 30 s-update in loop(), matterNuclearReset() + vlag,
//                 /matter en /matter_reset + menulinks, pairing-meldingen in setup(), regel
//                 "Matter gepaard" in serial-status. Apple Home: toestel "Eetplaats" via de
//                 RPi-bridge (server.js v2.9 + matterbridge-zarlar). Verder niets gewijzigd
//                 (JSON-keys, endpoints, NVS identiek). Header: partitions.csv.
// v2.24 (8mei26): Heap-optimalisatie alternatief — shared CSS helper functie (~3-5 KB winst)
//                 Serial version string verwijderd (verwarrend bij troubleshoot)
// v2.23 (8mei26): PROGMEM experiment — werkte niet (FPSTR kopieert alsnog naar heap)
// v2.22 (1mei26): /capabilities endpoint voor Portal verlichting UI (pixel nicknames JSON)
// v2.21 (13apr26): KISS — heating_mode/vent_mode verwijderd, Matter thermostat mode=home_mode
// v2.20 (13apr26): Crash-stabiliteit — NVS crashlog fix, Matter interval 30s, CO2 timeout 50ms
//
// Hardware: ESP32-C6 32-pin clone — 192.168.0.80 (Eetplaats referentie)
// Arduino IDE: Board=ESP32C6 Dev Module, Flash=16MB, USB CDC On Boot=Enabled


// v2.9 FIX: Verplicht voor ESP32-C6 (RISC-V) in Arduino IDE — zonder dit werkt Serial niet correct
#define Serial Serial0

#include <WiFi.h>
#include <DNSServer.h>        // Toegevoegd om captive portal toe te voegen
#include <ESPmDNS.h>          // v3.6: mDNS terug (<kamer>.local)
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Update.h>           // Voor OTA update
#include "esp_cpu.h"          // v3.4.4: klokteller voor de DHT22-uitlezing
#include "driver/gpio.h"     // v3.4.4: gpio_get_level
#include "nvs.h"             // v3.4.4: NVS-bezetting in Diagnose
struct NvsNs { char name[16]; size_t used; };   // v3.4.5: hier bovenaan (vóór de automatische prototypes)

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
  {"ds_addr_*",       "DS18B20 %d: adres", 's', '-'},
  {"ds_nick_*",       "DS18B20 %d: naam", 's', 's'},
  {"ds_primary",      "Primaire DS18B20 (kamer), nummer", 's', 'i'},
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

#define ROOM_VERSION "v3.13"  // v3.2: enige plaats met het versienummer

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
char ota_err[64] = "";                        // eerste fout van de lopende/laatste upload ("" = geen)
char ota_last_fail[64] = "";                  // reden van de laatste mislukte upload (voor Diagnose)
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
// v3.7: /json-key per DS-index (0 = primair = "f")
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
int     last_dark_state = -1; // nachtlampje: overgang dag/nacht wist de handmatige omschakeling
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

void scanDS18B20() {
  Serial.println("DS18B20: scanning 1-Wire bus...");
  ds_count = 0;
  for (int i = 0; i < DS_MAX_SENSORS; i++) { temp_ds_arr[i] = NAN; ds_last_ok_ms[i] = 0; ds_err_run[i] = 0; ds_err_total[i] = 0; }  // v3.5, v3.7

  OneWireNg::Id id;
  ow.searchReset();
  while (ds_count < DS_MAX_SENSORS) {
    if (ow.search(id) != OneWireNg::EC_SUCCESS) break;
    if (id[0] != 0x28) continue;
    memcpy(ds_addrs[ds_count], id, 8);
    Serial.printf("  Sensor %d: ", ds_count + 1);
    for (int j = 0; j < 8; j++) Serial.printf("%02X ", id[j]);
    Serial.println();
    ds_count++;
  }
  Serial.printf("DS18B20: %d sensor(s) gevonden\n", ds_count);

  preferences.putInt(NVS_DS_COUNT, ds_count);
  for (int i = 0; i < ds_count; i++) {
    char akey[16]; snprintf(akey, sizeof(akey), "ds_addr_%d", i);
    preferences.putBytes(akey, ds_addrs[i], 8);
    char nkey[16]; snprintf(nkey, sizeof(nkey), "ds_nick_%d", i);
    String existing = preferences.getString(nkey, "");
    if (existing.isEmpty()) {
      char defnick[48]; snprintf(defnick, sizeof(defnick), "%s DS %d", room_id, i+1);
      preferences.putString(nkey, defnick);
      strlcpy(ds_nicknames[i], defnick, sizeof(ds_nicknames[i]));
    } else {
      strlcpy(ds_nicknames[i], existing.c_str(), sizeof(ds_nicknames[i]));
    }
  }
  ds_primary = constrain(preferences.getInt(NVS_DS_PRIMARY, 0), 0, max(ds_count - 1, 0));
  preferences.putInt(NVS_DS_PRIMARY, ds_primary);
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
  // a=uptime .. ag=ds_count, ah=Tds2, ai=Tds3 (sensor 0 = primair = zit al in f)
  // ds_primary index weggelaten uit JSON — niet nuttig voor dashboard/GAS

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
  char e_buf[12], f_buf[12];   // v3.5: temperaturen als tekst ("21.3" of "null")
  snprintf(json, sizeof(json),
    "{"
    "\"a\":%lu,"      // uptime (s)
    "\"b\":%d,"       // heating_on (0/1)
    "\"c\":%d,"       // heating_setpoint (°C)
    "\"d\":%d,"       // tstat_on (0/1)
    "\"e\":%s,"       // temp_dht °C (Temp1 DHT22)  — v3.5: null als ongeldig
    "\"f\":%s,"       // temp_ds °C  (Temp2 DS18B20 primair) — v3.5: null als ongeldig
    "\"g\":%d,"       // vent_percent (%)
    "\"h\":%d,"       // humi (%)  — NaN→0 via guard hieronder; zonder guard geeft (int)round(NaN) = INT_MAX
    "\"i\":%.1f,"     // dew °C
    "\"j\":%d,"       // dew_alert (0/1)
    "\"k\":%d,"       // co2 (ppm)
    "\"m\":%d,"       // light_ldr (0-100)
    "\"o\":%d,"       // night (0/1)
    "\"p\":%d,"       // bed (0/1)
    "\"q\":%d,"       // neo_r (0-255)
    "\"r\":%d,"       // neo_g (0-255)
    "\"s\":%d,"       // neo_b (0-255)
    "\"t\":\"P=%s\"," // pixel_on_str — P= prefix voorkomt getal-conversie in Sheets
    "\"u\":\"%s\","   // pixel_mode_str
    "\"v\":%d,"       // home_mode (0/1)
    "\"w\":%d,"       // mov1_triggers (/min)
    "\"x\":%d,"       // mov2_triggers (/min)
    "\"y\":%d,"       // mov1_light (lamp aan 0/1)
    "\"z\":%d,"       // mov2_light (lamp aan 0/1)
    "\"ac\":%d,"      // wifi_rssi (dBm)
    "\"ad\":%d,"      // free_heap (%)
    "\"ae\":%u,"      // largest_block (KB)
    "\"af\":%u,"      // min_free_heap (KB)
    "\"ag\":%d",      // ds_count — geen trailing comma, DS-temps of } volgt
    (unsigned long)uptime_sec,
    heating_on, heating_setpoint, tstat_on,
    jsonTemp(temp_dht, e_buf),   // v3.5: "21.3" of "null"
    jsonTemp(temp_ds,  f_buf),
    vent_percent,
    isnan(humi) ? 0 : (int)round(humi),  // v2.7: NaN-guard — anders INT_MAX (2147483647) in JSON
    isnan(dew)  ? 0.0f : dew,
    dew_alert,
    co2, light_ldr, night, bed,
    (int)neo_r, (int)neo_g, (int)neo_b,
    pixel_on_str, pixel_mode_str,
    home_mode, mov1_triggers, mov2_triggers,
    mov1_light, mov2_light,
    (int)WiFi.RSSI(),
    (int)((ESP.getFreeHeap() * 100) / ESP.getHeapSize()),
    (unsigned)(ESP.getMaxAllocHeap() / 1024),
    (unsigned)(ESP.getMinFreeHeap() / 1024),
    ds_count
  );

  // Extra DS18B20 sensoren vanaf index 1 (index 0 = primair, zit al in "f")
  // v3.7: ah, ai, aj, an, ao (sensor 2–6), altijd aanwezig; null als de sensor ontbreekt of ongeldig is
  for (int i = 1; i < DS_MAX_SENSORS; i++) {
    char ds_entry[24];
    char t_buf[12];
    snprintf(ds_entry, sizeof(ds_entry), ",\"%s\":%s", DS_JSON_KEY[i], jsonTemp(i < ds_count ? temp_ds_arr[i] : NAN, t_buf));
    strncat(json, ds_entry, sizeof(json) - strlen(json) - 1);
  }
  // v3.4: SCD41 — al = temperatuur (°C), am = vocht (%); 0 = geen meting. Altijd achteraan.
  {
    char scd_entry[32];
    snprintf(scd_entry, sizeof(scd_entry), ",\"al\":%.1f,\"am\":%d", scd_temp, scd_humi);
    strncat(json, scd_entry, sizeof(json) - strlen(json) - 1);
  }
  // v3.5.2: ar = Generic ADC op GP3 in volt; null als hij uit staat
  {
    char adc_entry[24];
    if (adc_enabled && !isnan(adc_volt)) snprintf(adc_entry, sizeof(adc_entry), ",\"ar\":%.2f", adc_volt);
    else strcpy(adc_entry, ",\"ar\":null");
    strncat(json, adc_entry, sizeof(json) - strlen(json) - 1);
  }
  // v3.8: ak = effectief setpoint (°C, 1 decimaal)
  {
    char ak_entry[20];
    snprintf(ak_entry, sizeof(ak_entry), ",\"ak\":%.1f", eff_setpoint);
    strncat(json, ak_entry, sizeof(json) - strlen(json) - 1);
  }
  strncat(json, "}", sizeof(json) - strlen(json) - 1);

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
  preferences.end();
  Serial.printf("[CONFIG] %d instellingen teruggezet, %d overgeslagen\n", ok, skipped);
  char msg[480];
  snprintf(msg, sizeof(msg), "%d instellingen teruggezet. Niet teruggezet (%d): %s. De controller herstart nu.",
           ok, skipped, skip.length() ? skip.c_str() : "-");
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
  // v3.5.2: oude keys van stof en lichtstraal eenmalig wissen
  { const char* oud[] = { "dust_en", "beam_en", "beam_thresh" };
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
    String tmp = preferences.getString(nickkey, "");
    if (tmp.isEmpty()) {
      // Genereer default nickname
      snprintf(pixel_nicknames[i], sizeof(pixel_nicknames[i]), "%s Pixel %d", room_id, i);
      preferences.putString(nickkey, pixel_nicknames[i]);
    } else {
      strlcpy(pixel_nicknames[i], tmp.c_str(), sizeof(pixel_nicknames[i]));
    }
  }
  


  // === PIXEL STATES LADEN UIT NVS ===
  for (int i = 0; i < pixels_num; i++) {
    char pukey[24]; snprintf(pukey, sizeof(pukey), "%s%d", NVS_PIXEL_USER_ON_BASE, i);
    pixel_user_on[i] = preferences.getBool(pukey, false);
    pixel_on[i] = pixel_user_on[i];   // startwaarde, auto-logica kan dit overschrijven
  }



  // v3.8a: pixelmodi, "altijd aan" en eigen kleuren
  loadPixelModes();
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
      p->print(F("],adc:\""));        // v3.5.2: bijnaam Generic ADC ("" = niet in gebruik)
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
      "<div class=\"group-title\">HVAC</div>"
      "<table>"
      "<tr><td class=\"label\">Room temp</td><td class=\"value\">"));
    // v3.5: "—" zonder geldige temperatuur; bron en melding erbij
    if (room_temp_ok) p->printf("%.1f &deg;C", room_temp); else p->print(F("&mdash;"));
    {
      char tb1[12], tb2[12];
      p->printf("<br><small>(DHT %s, DS %s)%s%s</small>",
        tempValid(temp_dht) ? (snprintf(tb1, 12, "%.1f", temp_dht), tb1) : "&mdash;",
        tempValid(temp_ds)  ? (snprintf(tb2, 12, "%.1f", temp_ds),  tb2) : "&mdash;",
        room_temp_src[0] ? " &middot; bron " : "", room_temp_src);
      if (temp_melding[0]) p->printf("<br><small style=\"color:%s;font-weight:bold;\">%s</small>",
        room_temp_ok ? "#c60" : "#c00", temp_melding);
    }
    p->print(sensorWarn(!tempValid(temp_ds)));
    p->print(sensorWarn(!tempValid(temp_dht)));
    p->print(F("</td><td class=\"control\"></td></tr>"
      "<tr><td class=\"label\">Humidity</td><td class=\"value\">"));
    if (humi_ok) p->printf("%.0f %%", humi); else p->print(F("&mdash;"));   // v3.7: bron in het sensoroverzicht
    // v2.8: warn als DHT22 vocht buiten bereik (ook 0 = was NaN)
    p->print(sensorWarn(!humi_ok || (int)humi < SENSOR_HUMI_MIN || (int)humi > SENSOR_HUMI_MAX));
    p->print(F("</td><td class=\"control\"></td></tr>"
      "<tr><td class=\"label\">Dauwpunt</td><td class=\"value\">"));
    p->printf("%.1f &deg;C", dew);
    // v2.8: oranje warn als dauwpunt-alarm actief (functioneel alarm, geen sensordefect)
    p->print(sensorWarn(dew_alert == 1, false));
    p->print(F("</td><td class=\"control\"></td></tr>"
      "<tr><td class=\"label\">Dauwpunt alarm</td><td class=\"value\">"));
    // v2.12: dot — rood als alarm actief, grijs als ok
    p->printf("<span class='dot' style='background:%s'></span>", dew_alert ? "#c00" : "#bbb");
    p->print(F("</td><td class=\"control\"></td></tr>"));
    if (co2_enabled) {
      p->print(F("<tr><td class=\"label\">CO&#8322;</td><td class=\"value\">"));
      p->printf("%d ppm", co2);
      p->print(sensorWarn(co2 == 0));  // v2.8: 0 ppm = sensor leest niet
      p->print(F("</td><td class=\"control\"></td></tr>"));
      // v3.4: SCD41 temperatuur en vocht (extra; de DHT22 blijft de bron voor vocht en dauwpunt)
      p->printf("<tr><td class=\"label\">SCD41 temp</td><td class=\"value\">%.1f &deg;C</td><td class=\"control\"></td></tr>", scd_temp);
      p->printf("<tr><td class=\"label\">SCD41 vocht</td><td class=\"value\">%d %%</td><td class=\"control\"></td></tr>", scd_humi);
    }
    p->print(F("<tr><td class=\"label\">Heating setpoint</td><td class=\"value\">"));
    p->printf("%d &deg;C", heating_setpoint);
    p->printf("</td><td class=\"control\"><form action=\"/set_setpoint\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\"><input type=\"range\" class=\"slider\" name=\"setpoint\" min=\"%d\" max=\"30\" value=\"%d\" onchange=\"submitAjax(this.form);\"></form></td></tr>", sp_min, heating_setpoint);
    // v3.8: effectief setpoint, hysterese, condensbeveiliging
    p->printf("<tr><td class=\"label\">Effectief setpoint</td><td class=\"value\">%.1f &deg;C%s</td><td class=\"control\"></td></tr>",
      eff_setpoint, dew_raises ? " <small>(tegen condensatie)</small>" : "");
    p->printf("<tr><td class=\"label\">Hysterese</td><td class=\"value\">&plusmn;%.1f &deg;C</td><td class=\"control\"></td></tr>", heat_hyst / 2.0f);
    p->printf("<tr><td class=\"label\">Condensbeveiliging</td><td class=\"value\">%s</td><td class=\"control\"></td></tr>",
      dew_prot_en ? (humi_ok ? "aan" : "aan (geen vochtmeting)") : "uit");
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
    p->print(F("<tr><td class=\"label\">Verwarming aan</td><td class=\"value\">"));
    // v2.12: dot — oranje als verwarming actief
    p->printf("<span class='dot' style='background:%s'></span>", heating_on ? "#e05c00" : "#bbb");
    p->print(F("</td><td class=\"control\"></td></tr>"
      "</table>"));
    // v3.7: overzicht van alle temperatuursensoren
    p->print(F("<div class=\"group-title\">ALLE TEMPERATUURSENSOREN</div><table>"));
    for (int i = 0; i < ds_count; i++) {
      bool ok = tempValid(temp_ds_arr[i]);
      p->print(F("<tr><td class=\"label\">"));
      printEsc(p, ds_nicknames[i]);
      p->printf("%s</td><td class=\"value\">", i == ds_primary ? " <small>(primair)</small>" : "");
      if (ok) p->printf("%.1f &deg;C", temp_ds_arr[i]);
      else p->print(F("<b style=\"color:#c00\">ontbreekt</b>"));
      p->printf("<br><small>DS18B20 %d &middot; %s = %s &middot; fouten op rij %u, totaal %u</small></td><td class=\"control\"></td></tr>",
        i + 1, DS_JSON_KEY[i], ok ? "ok" : "null", ds_err_run[i], (unsigned)ds_err_total[i]);
    }
    if (ds_count == 0) p->print(F("<tr><td class=\"label\">DS18B20</td><td class=\"value\"><b style=\"color:#c00\">geen gevonden</b></td><td class=\"control\"></td></tr>"));
    p->print(F("<tr><td class=\"label\">DHT22</td><td class=\"value\">"));
    if (tempValid(temp_dht)) p->printf("%.1f &deg;C &middot; %.0f %%", temp_dht, dht_h_last);
    else p->print(F("<b style=\"color:#c00\">geen geldige meting</b>"));
    p->printf("<br><small>fouten op rij %u &middot; laatste goede meting %s</small></td><td class=\"control\"></td></tr>",
      (unsigned)dht_err_run, dht_last_ok_ms ? (String((millis() - dht_last_ok_ms) / 1000) + " s geleden").c_str() : "nooit");
    if (co2_enabled) {
      p->print(F("<tr><td class=\"label\">SCD41</td><td class=\"value\">"));
      if (scd_ok && tempValid(scd_temp) && scd_temp != 0.0f) p->printf("%.1f &deg;C &middot; %d %%", scd_temp, scd_humi);
      else p->print(F("<b style=\"color:#c00\">geen geldige meting</b>"));
      p->print(F("<br><small>reserve voor temperatuur en vocht</small></td><td class=\"control\"></td></tr>"));
    }
    p->printf("<tr><td class=\"label\">Gebruikt</td><td class=\"value\">temperatuur: <b>%s</b> &middot; vocht: <b>%s</b></td><td class=\"control\"></td></tr></table>",
      room_temp_src[0] ? room_temp_src : "geen (vorstbeveiliging)", humi_src[0] ? humi_src : "geen");
    p->print(F("<div class=\"group-title\">VERLICHTING</div>"
      "<table>"));
    p->print(F("<tr><td class=\"label\">LDR (licht=100)</td><td class=\"value\">"));
    p->print(light_ldr);
    p->print(F("</td><td class=\"control\"></td></tr>"
      "<tr><td class=\"label\">MOV1</td><td class=\"value\">"));
    // v2.16: dot — rood als recent beweging (triggers>0), ongeacht licht
    p->printf("<span class='dot' style='background:%s'></span>", mov1_triggers > 0 ? "#c00" : "#bbb");
    p->print(F("</td><td class=\"control\"></td></tr>"));
    if (mov2_enabled) {
      p->print(F("<tr><td class=\"label\">MOV2</td><td class=\"value\">"));
      p->printf("<span class='dot' style='background:%s'></span>", mov2_triggers > 0 ? "#c00" : "#bbb");
      p->print(F("</td><td class=\"control\"></td></tr>"));
    }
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
      p->printf("<tr data-px=\"%d\" data-c=\"%s\" data-m=\"%s\"><td class=\"label\">%s <small style=\"font-weight:normal;color:#888\">(%s)</small></td><td class=\"value\">%s</td>"
        "<td class=\"control\"><form action=\"%s\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\"><label class=\"switch\">"
        "<input type=\"checkbox\" %s onchange=\"submitAjax(this.form);\"><span class=\"slider-switch\"></span></label></form></td></tr>",
        i, pxh, (em == PXM_MOV1 || em == PXM_MOV2) ? "1" : "0", label, mtxt, dotSpan, action,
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

    p->print(F("</table>"
      "<div class=\"group-title\">BEWEGING</div>"
      "<table>"
      "<tr><td class=\"label\">MOV1 PIR trig/min</td><td class=\"value\">"));
    p->print(mov1_triggers);
    p->print(F("</td><td class=\"control\"></td></tr>"));
    if (mov2_enabled) {
      p->print(F("<tr><td class=\"label\">MOV2 PIR trig/min</td><td class=\"value\">"));
      p->print(mov2_triggers);
      p->print(F("</td><td class=\"control\"></td></tr>"));
    }
    p->print(F("</table>"));
    if (adc_enabled) {   // v3.5.2: Generic ADC op GP3
      p->print(F("<div class=\"group-title\">ALGEMENE INGANG</div>"
        "<table>"
        "<tr><td class=\"label\">"));
      printEsc(p, adc_name[0] ? adc_name : "Generic ADC");
      p->print(F(" (GP3)</td><td class=\"value\">"));
      if (isnan(adc_volt)) p->print(F("&mdash;")); else p->printf("%.2f V", adc_volt);
      p->print(F("</td><td class=\"control\"></td></tr></table>"));
    }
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
        "td.innerHTML=(rt!==null?rt.toFixed(1)+' \u00b0C':'\u2014')+'<br><small>(DHT '+fx(data.e)+', DS '+fx(data.f)+')'+(src?' \u00b7 bron '+src:'')+'</small>'"
        "+(mel?'<br><small style=\"color:'+(rt!==null?'#c60':'#c00')+';font-weight:bold;\">'+mel+'</small>':'')"
        "+sw(!ok(data.f))+sw(!ok(data.e));}"
      "else if(lbl.includes('Humidity')) td.innerHTML=Math.round(data.h)+' %'"
        "+sw(data.h==0||data.h<10||data.h>99);"
      "else if(lbl.includes('Dauwpunt')&&!lbl.includes('alarm')) td.innerHTML=data.i.toFixed(1)+' \u00b0C'"
        "+sw(data.j==1,false);"
      "else if(lbl.includes('alarm')) td.innerHTML=dot(data.j,'#c00');"
      "else if(lbl.includes('CO')) td.innerHTML=data.k+' ppm'+sw(data.k==0);"
      // v3.4: SCD41-rijen
      "else if(lbl==='SCD41 temp') td.innerHTML=(data.al||0).toFixed(1)+' \u00b0C';"
      "else if(lbl==='SCD41 vocht') td.innerHTML=(data.am||0)+' %';"
      "else if(lbl.includes('Stof')) td.innerHTML=data.l+sw(data.l==0);"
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
      "else if(lbl==='MOV1'){var sp=td.querySelector('.dot');if(sp)sp.style.background=data.w>0?'#c00':'#bbb';}"
      "else if(lbl==='MOV2'){var sp=td.querySelector('.dot');if(sp)sp.style.background=data.x>0?'#c00':'#bbb';}"
      "else if(lbl.includes('MOV1 PIR trig')) td.textContent=data.w;"
      "else if(lbl.includes('MOV2 PIR trig')) td.textContent=data.x;"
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
      "const homeT=document.querySelector('td.control form[action=\"/toggle_home\"] input');"
      "if(homeT) homeT.checked=(data.v==1);"
      // v2.16: uptime opslaan voor updateClock(), header update zit in updateClock()
      "lastUptime=data.a;"
      "}).catch(e=>console.error(e));}"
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
      if (Update.isRunning()) {              // v3.5.1: vorige (afgebroken) upload opruimen
        Serial.println("[OTA] Vorige onvolledige upload afgebroken");
        Update.abort();
      }
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
        Update.printError(Serial);
        snprintf(ota_err, sizeof(ota_err), "start mislukt: %s", Update.errorString());
      }
    }
    if (ota_err[0] == 0 && Update.write(data, len) != len) {
      Update.printError(Serial);
      snprintf(ota_err, sizeof(ota_err), "schrijven mislukt: %s", Update.errorString());
    }
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 1000) {
      lastPrint = millis();
      Serial.printf("Geüpload: %u/%u bytes\n", index + len, request->contentLength());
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

  p->print(F("<tr><td class=\"lbl\">Room naam</td><td class=\"inp\"><input type=\"text\" name=\"room_id\" value=\""));
  p->print(room_id);
  p->print(F("\" required></td></tr>"
    "<tr><td class=\"lbl\">WiFi SSID</td><td class=\"inp\"><input type=\"text\" name=\"wifi_ssid\" value=\""));
  p->print(wifi_ssid);
  p->print(F("\" required></td></tr>"
    "<tr><td class=\"lbl\">WiFi wachtwoord</td><td class=\"inp\"><input type=\"password\" name=\"wifi_pass\" value=\""));
  p->print(wifi_pass);
  p->print(F("\"></td></tr>"
    "<tr><td class=\"lbl\">Static IP</td><td class=\"inp\"><input type=\"text\" name=\"static_ip\" value=\""));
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
    "<tr><td class=\"lbl\">Aantal gewone pixels</td><td class=\"inp\"><input type=\"number\" name=\"pixels\" min=\"1\" max=\"20\" value=\"%d\"> <span style=\"font-size:12px;color:#666;\">(1&ndash;20, Powerpixels inbegrepen; de effectstrook staat onderaan)</span></td></tr>",
    ldr_dark_threshold, pixels_num);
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
      "<input type=\"color\" name=\"px_col_%d\" value=\"#%02x%02x%02x\" style=\"width:44px;padding:0;vertical-align:middle;\"></div>",
      i, px_col_en[i] ? " checked" : "", i, px_col[i][0], px_col[i][1], px_col[i][2]);
  }
  p->print(F("<span style=\"font-size:12px;color:#666;\">Beweging: aan bij beweging in het donker (niet in bed-modus), tik = altijd aan. "
    "Nachtlampje: aan zolang het donker is, uit in bed-modus, tik = handmatig tot de volgende dag/nacht-overgang. "
    "Zonder eigen kleur volgt de pixel de kamerkleur. MOV2-pixels werken enkel als MOV2 aan staat.</span></td></tr>"));


  p->printf("<tr><td class=\"lbl\">Optionele sensoren</td><td class=\"inp\">"
    "<label><input type=\"checkbox\" name=\"co2\"%s> SCD41 (CO&#8322;)</label> "
    "<label><input type=\"checkbox\" name=\"mov2\"%s> MOV2</label> "
    "<label><input type=\"checkbox\" name=\"tstat\"%s> Thermostaat</label>"
    "</td></tr>",
    co2_enabled ? " checked" : "",
    mov2_enabled ? " checked" : "",
    tstat_enabled ? " checked" : "");
  // v3.5.2: Generic ADC op GP3 (IO2)
  p->printf("<tr><td class=\"lbl\">Generic ADC (GP3/IO2)</td><td class=\"inp\">"
    "<label><input type=\"checkbox\" name=\"adc_en\"%s> in gebruik</label><br>"
    "Bijnaam: <input type=\"text\" name=\"adc_name\" maxlength=\"20\" style=\"width:160px;\" value=\"",
    adc_enabled ? " checked" : "");
  printEsc(p, adc_name);
  p->printf("\"> &nbsp; Factor: <input type=\"number\" name=\"adc_fac\" step=\"0.01\" min=\"0.01\" max=\"100\" value=\"%.2f\" style=\"width:80px;\">"
    "<br><span style=\"font-size:12px;color:#666;\">Spanning op de pin 0&hellip;&plusmn;3,1 V. Hogere spanning enkel via een spanningsdeler; "
    "factor = (R1+R2)/R2, bv. 10k/10k &rarr; 2,00. Uit = leeg in /json (ar) en de Sheet.</span></td></tr>", adc_factor);
  // v3.4: SCD41-instellingen + kalibratie in buitenlucht
  p->printf("<tr><td class=\"lbl\">SCD41</td><td class=\"inp\">"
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

  // DS18B20 sectie
  p->printf("<p style=\"margin:12px 0 4px 0;\"><b>DS18B20</b> &mdash; %d sensor(s) gevonden", ds_count);
  if (ds_count == 0) p->print(F(" <span style=\"color:#c00;\">&mdash; controleer bedrading</span>"));
  p->print(F("</p>"));
  for (int i = 0; i < ds_count; i++) {
    p->print(F("<div style=\"margin:4px 0;padding:6px;background:#f5f5f5;border-radius:4px;\">"
      "<code style=\"font-size:12px;color:#666;\">"));
    for (int j = 0; j < 8; j++) {
      p->printf("%02X%s", ds_addrs[i][j], j < 7 ? ":" : "");
    }
    p->print(F("</code>"));
    if (!isnan(temp_ds_arr[i])) {   // v3.5: NAN = geen geldige meting
      p->printf(" <b style=\"color:#369;\">%.1f &deg;C</b>", temp_ds_arr[i]);
    } else {
      p->print(F(" <b style=\"color:#c00;\">geen meting</b>"));
    }
    p->printf("<br><label style=\"font-size:13px;\">Nickname: "
      "<input type=\"text\" name=\"ds_nick_%d\" value=\"%s\" style=\"width:180px;margin-top:3px;\"></label></div>",
      i, ds_nicknames[i]);
  }

  p->print(F("<div style=\"margin:8px 0;\"><label><b>Primaire sensor: </b><select name=\"ds_primary\" style=\"padding:4px;\">"));
  for (int i = 0; i < ds_count; i++) {
    p->printf("<option value='%d'%s>%s", i, i == ds_primary ? " selected" : "", ds_nicknames[i]);
    if (!isnan(temp_ds_arr[i])) p->printf(" (%.1f \xC2\xB0""C)", temp_ds_arr[i]);  // v3.5
    p->print(F("</option>"));
  }
  p->print(F("</select></label>"
    " &nbsp; <a href=\"/rescan_ds\" onclick=\"return confirm('Rescan uitvoeren?');\" "
    "style=\"background:#369;color:#fff;padding:6px 14px;border-radius:5px;text-decoration:none;font-size:13px;\">Rescan 1-Wire</a>"
    "</div>"
    "<div style=\"text-align:center;margin-top:16px;\">"
    "<button type=\"submit\" class=\"btn\">Opslaan &amp; Reboot</button>"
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
    "controleer het voorbeeld en bevestig. Wachtwoorden, WiFi-naam en DS18B20-adressen worden niet overschreven. Daarna herstart de controller.</p>"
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
    int prim = constrain(request->arg("ds_primary").toInt(), 0, DS_MAX_SENSORS - 1);
    preferences.putInt(NVS_DS_PRIMARY, prim);
  }

  request->send(200, "text/html",
    "<h2 style='text-align:center;padding:50px;color:#336699;'>Instellingen opgeslagen!<br>Rebooting...</h2>");
  restart_cause = CW_SAVE;         // v3.5.2
  restart_at = millis() + 1500UL;  // v3.5.1: herstart vanuit loop()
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





  // NeoPixel aansturing — gesaneerd & deterministisch
  crumbL(CL_PIXLOGIC);

  {  // v3.8a: per pixel volgens de modus
    bool dark = is_dark;   // v3.9: LDR elke 2 s met hysterese (was: waarde van de laatste minuutmeting)
    if (last_dark_state != (int)dark) {             // overgang dag/nacht → handmatige omschakeling nachtlampjes vervalt
      if (last_dark_state != -1) for (int i = 0; i < pixels_num; i++) if (pxEff(i) == PXM_NIGHT) px_ovr[i] = 0;
      if (last_dark_state != -1 && fxEff() == PXM_NIGHT) fx_ovr = 0;   // v3.8b
      last_dark_state = dark;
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
        on = fx_ovr ? fx_ovr_on : (dark && bed != 1);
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
        on = px_ovr[i] ? px_ovr_on[i] : (dark && bed != 1);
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
    Serial.printf("[RESCAN] DS18B20: %d sensor(s) gevonden\n", ds_count);
  }

  // v3.5.1: geplande herstart (na geslaagde OTA of /reboot)
  if (restart_at && (long)(millis() - restart_at) >= 0) {
    if (restart_cause) crumbW(restart_cause);   // v3.5.2: echte oorzaak in de herstartgeschiedenis
    Serial.println("[RESTART] Geplande herstart");
    Serial.flush();
    ESP.restart();
  }

  // v3.4.5: NVS opruimen op vraag, daarna herstart
  if (nvs_cleanup_requested) {
    nvs_cleanup_requested = false;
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
