# Gastenkamer — room-controller en verlichting

Eerste room die van de Photon naar de ESP32-C6 overstapt. IP `192.168.0.75`, rij R-BandB op het Dashboard. Hetzelfde bord (Trespa-plaat) draagt ook **ACCESS3** (buitenlicht). Hardware gebouwd op 28/11/2026, kast afgewerkt op 5/12.

Regels voor Powerpixels: [ROOM_STANDAARD §1.3](ROOM_STANDAARD.md#13-pixel-line-pixels-en-powerpixels). **Schema:** [ACCESS3-BB bedrading (5/12/2026, PDF)](schema/ACCESS3-BB_bedrading_2026-12-05.pdf), zie ook §6. Dat schema is de referentie; bij een verschil met de tekst hieronder geldt het schema.

## 1. Aansluitingen

| Signaal | Wat |
|---|---|
| RoomSense | al op 3V3: DS18B20, DHT22, PIR MOV1 (AM312), LDR |
| MOV2 (Option pin 5) | HC-SR501 aan de trap, blijft op 5 V; **signaal meten** (max. 3,3 V) |
| Thermostaatcontact (Option pin 2) | blijft |
| SCD41 | bij de controller op I2C (IO13/IO11), 10–20 cm van controller en pixels, niet erboven. De CM1106 is verwijderd |
| Pixel-line (IO4) | ESP32 → Powerpixel 0 → 1 → 2 → 3 → 4 → 11 pixels (effectstrook) |

## 2. Lichtkringen

| Pixel | Powerpixel | Lichtkring (12 V) | Stroom | Zekering | Schakelaar (override) | Modus |
|---|---|---|---|---|---|---|
| 0 | TRIO, 3 kanalen parallel | **Mansardelampjes** (was "Leeslampjes"; hernoemd wegens dubbele naam in Apple Home) (nog te kiezen; elders 300 mA-drivers met 2 LED's in serie) | ≤ 2 A | 2 A | — | manueel |
| 1 | TRIO | Badkamer: glasdallen 3 A + WC 1 A | 4 A | 5 A | ✅ S3 badkamer | manueel |
| 2 | TRIO | Tafelspot (lamp nog te kiezen) | ≤ 2 A | 2 A | ✅ S2 ingangsdeur | manueel |
| 3 | TRIO, **R+G** bedlampjes, **B** matstrip (zie hieronder) | Bedlampjes (bolletjes 0,1 A) + **ledstrip vloermat ingang** (±0,4 m, ±0,5 A vol) | ±0,6 A | 2 A | — | nachtlampje (brandt 's nachts volgens de bron dag/nacht, v3.24: zonklok; uit in bed-modus) |
| 4 | TRIO | **Spanlampen** (5 × 4,5 W GU5,3) | ±1,9 A | 4 A | ✅ S1 ingangsdeur | beweging MOV1 |
| strook | 11 gewone pixels | **Podium pixels** (rond het podium) | — | — | — | zie `/settings` (config 17/12) |

- Nummering zoals op de plaat (29/11): pixel 0 = eerste Powerpixel na de gastenkamer-ESP32, de strook hangt aan de uitgang van pixel 4. Het schema van 5/12 nummert zo.
- In `/settings`: **5 gewone pixels** (eigen kleur wit) + effectstrook van **11** pixels "Podium pixels" (config 17/12 in `bin/` is de waarheid). De modus is per pixel vrij te kiezen.
- **Vervangen 5/12:** Powerpixel 1 (Badkamer) gaf de data door, maar hield alle drie de kanalen aan, ook de indicatieledjes; vermoedelijk soldeerschade aan een halfgeleider. Na vervanging werkt alles. Zelfde symptoom later: eerst de schakelaar loskoppelen, dan de Powerpixel vervangen.
- **Staande lamp (IKEA, 2 LED's, hoek WNW):** 230 V via een Edimax SP-2101W op **192.168.0.11** (vast in de stekker), volgt **pixel 2 Tafelspot** (v3.26). Veld "Stopcontacten" bij pixel 2: `E192.168.0.11:Staande lamp`; de schakelaar van de lamp zelf blijft aan. S2 (override van Maarten) bedient enkel de tafelspot, niet het stopcontact.
- **Spanlampen:** Paulmann CorDuo Mac II, zie hieronder.
- **Fix-draadjes** van de vijf Powerpixels naar **+12V**, via een eigen zekering van 2 A in het 12V-blok.
- De drie schakelaars zijn van Maarten (twee aan de ingangsdeur, één in de badkamer). Ze blijven, parallel over OUT–GND: faalveilig zonder domotica, maar de controller ziet niet dat een lamp via de schakelaar brandt.
- Bewust **niet** gedaan: de R/G/B-kanalen van één Powerpixel over drie kringen verdelen (zou 2 printjes besparen, maar maakt de sketch complexer).
- **Nog te beslissen** (met Mireille, Maarten en Céline): de ongebruikte lijnen **Douche rechts**, **Douche links** en **Leeslampje mansarde** (kleinste bed op de halve verdieping). Elk zou een eigen Powerpixel krijgen.



### Bedlampjes en matstrip (Powerpixel 3)

**Toestand 17/12:** de bedlampjes branden (Powerpixel 3 en de zekering in orde). De matstrip aan de toegangsdeur brandde niet: onder de mat staken de rode en groene draad los uit de kabel, gestript maar niet aangesloten (foto 1). Op de labovoeding brandt de strip goed, maar op 12 V te fel (foto 2).

**Oplossing (gekozen en uitgevoerd 17/12):** de strip krijgt een eigen kanaal en wordt met de pixelkleur gedimd, i.p.v. een serieweerstand (die wordt warm onder de mat, hangt af van de gemeten stroom en ligt vast).
1. **Kast boven de deur:** op Powerpixel 3 het witte brugje naar kanaal **B** verwijderen; **min van de matkabel (groen) op uitgang B**. Bedlampjes blijven op R en G (doorverbonden), rood blijft op de vaste +12 V.
2. **Onder de mat:** polariteit meten met de bedlampjes aan (rood–groen = +12 V; rood = vaste +12 V, groen = geschakelde min). Strip + aan rood, − aan groen, **solderen met krimpkous** (vocht onder de mat), kabel trekontlasten.
3. **`/settings`:** pixel 3 **eigen kleur**, start R 255, G 255, B 60; B bijregelen tot de mat goed is. Nachtlampje en bed-modus werken voor beide zoals voorheen; dimmen in Apple Home dimt beide in dezelfde verhouding.

**Resultaat 17/12:** aangesloten, werkt. Pixel 3 = nachtlampje, eigen kleur R 255, G 255, B 3: **nog veel te fel**. B 0 = uit (juist kanaal), maar **B 1 en 2 zijn ook al uit**: de Powerpixel schakelt zulke korte pulsen niet. Dimmen met B alleen lukt dus niet: er moet een **serieweerstand** in de matkabel die het maximum verlaagt, daarna regel je met B (≥ 3) bij.

**Serieweerstand bepalen (op de labovoeding, geen schatting):**
1. Strip met de matkabel op de labovoeding, stroombegrenzing op ±0,2 A.
2. Spanning zoeken waarbij de strip **zo fel is als je hem op zijn felst wil** (eerder vond je ±7 V). Spanning **U** en stroom **I** aflezen.
3. **R = (12 − U) / I**; vermogen **P = (12 − U) × I**. Kies de naastliggende **lagere** standaardwaarde (dan blijft er wat marge om met B te dimmen) en minstens **2 × P** als vermogen. Voorbeelden: 7 V bij 20 mA → 250 Ω → **220 Ω**, 0,1 W → ¼ à ½ W; 7 V bij 50 mA → 100 Ω → **100 Ω**, 0,25 W → ½ à 1 W.
4. **Plaats:** ergens in de **eigen kring van de strip**: in zijn eigen +12V-draad of in de geschakelde min (van uitgang B van Powerpixel 3 naar de strip). In serie loopt overal dezelfde stroom, dus beide werken even goed. Liefst in de kast boven de deur (droog en bereikbaar). Niet in de gemeenschappelijke +12V van de bedlampjes. Pootjes in krimpkous, in een lusterklem of Wago.
5. Waarom dit klopt: met de weerstand in serie staat de strip bij vol aan op hetzelfde werkpunt (U, I) als op de labovoeding, ongeacht hoe de strip inwendig opgebouwd is. Daarna in `/settings` B = 255 (vol) en lager voor 's avonds; de onderste stappen (1–2) blijven uit.

| Foto 1: kabel onder de mat, niet aangesloten | Foto 2: matstrip op de labovoeding | Foto 3: bedlampjes boven het bed |
|---|---|---|
| ![Matkabel](fotos/bandb_matkabel_2026-12-17.jpg) | ![Matstrip op labovoeding](fotos/bandb_matstrip_labo_2026-12-17.jpg) | ![Bedlampjes](fotos/bandb_bedlampjes_2026-12-17.jpg) |

### Spanlampen (Paulmann CorDuo Mac II, 94434)

5 spots GU5,3 met LED's van **4,5 W / 12 V** (samen ≈ 22,5 W) op **2,5 mm² geïsoleerde spandraad** (24 m besteld, 14/12), gevoed door **Powerpixel 4 op 12 V DC** (de Paulmann-trafo wordt niet gebruikt). Zelfde soort spanlampen in de **dressing** en de **gang/inkom**.

**Uitbreiden** (grens: zekering 4 A ≈ 48 W, dus ruim 25 W over, en de Powerpixel; daarna W van pixel 4 in `/settings` aanpassen; eerst één lampje testen op PWM-dimmen, sommige goedkope LED's flikkeren of zoemen):
- losse CorDuo-spots (zelfde klemmen als de 5 spots), of
- gewone 12V-lampjes met een **aftakklem per draad**: **T-tap blauw** (0,75–2,5 mm², in voorraad) of **Posi-Tap 12-18 AWG** (verschuifbaar, te bestellen). Liefst MR16-LED's in een GU5,3-fitting: gelijkrichter, polariteit vrij.

**T-tap gebruiken** (blauw, één per spandraad):
1. **Eerst testen** op een overschot spandraad: past de draad met mantel in de klem, en meet je na het dichtdrukken 0 Ω tussen draad en vlakstekker?
2. **+ markeren:** beide spandraden zien er hetzelfde uit; zet een stukje rode tape op de + bij de voeding (niet nodig bij lampjes met gelijkrichter).
3. **Plek kiezen:** het mesje snijdt in mantel en koper, dus de klem blijft op die plek (verschuiven laat een snee met blank koper: krimpkous of tape erover). Niet vlak naast een spaninrichting.
4. **Klem openklappen, spandraad in de doorlopende goot leggen**, dichtklappen en met een **platte tang recht dichtdrukken** tot het lipje klikt. Tweede klem op de andere draad, op dezelfde hoogte.
5. **Lampje:** aan elk draadje een schoentje krimpen dat in de T-tap past en erin steken. In het doosje met de T-taps zitten zo te zien **mannelijke** schoentjes (plat lipje met gaatje); vrouwelijke zitten in het andere doosje (rood/blauw, 27/12/2026). Eerst passen, dan krimpen. Zo blijft het lampje los te koppelen.
6. **Enkel voor één lampje per klem.** Niet voor een hele kring of op een zekeringblok: daar vrouwelijke vlakstekkers op gestript koper krimpen.
7. **Licht en klein houden:** het lampje hangt aan de klem; niets zwaars.

![Paulmann spot aan de spandraad](fotos/spanlampen_paulmann_spot.jpg)

![Paulmann CorDuo Mac II en losse spot (Conrad)](fotos/spanlampen_paulmann_corduo_conrad.jpg)

![T-tap-klemmen: blauw = 0,75–2,5 mm²](fotos/spanlampen_t-tap_klemmen.jpg)

## 3. Voeding en zekeringen

- **Zekeringen** (tekening 18/11; de actuele waarden staan in het schema van 5/12): sloten 2 A, leeslampjes 2 A, badkamer 5 A, tafelspot 2 A, bedlampjes + mat 2 A, spanlampen 4 A, fix-draadjes 2 A; 24 V 2 A, 5 V 2 A. Regel: ±1,25–1,5× de stroom van de kring, minstens 2 A.
- **Voedingen** centraal in metalen kastjes in de kelder, voor het hele huis: 5 V (opschrift 70 A, vermoedelijk nu 5V/20A), 12 V / 13 A, 24 V / 6,5 A. Gevoed via een kring van 230 V met een **automaat C20 ("ZLVS") in de hoofdkast aan de keldertrap** (geen 16 A, afgelezen 25/12/2026): eerst daar afzetten vóór je een kastje opent (230 V op open verdeelstrips). Stijgleidingen van 6 mm² naar de **DC-zekeringkast in de badkamer**, met zekeringen van 15 A (5 V), 20 A (12 V) en 10 A (24 V) (27/12/2026).
- **⚠️ Kleuren van de stijgleidingen (6 mm²), ook naar de andere kasten:** **zwart = + (5V, 12V of 24V)** en **groen-geel = − (min, GND)**, niet de aarding. Het is restkabel van de zonnepaneleninstallatie. Groen-geel is volgens de AREI enkel voor de aarding, dus dit is niet conform, maar de leidingen zitten vast in het gebouw en zijn niet te vervangen. **Afspraak:** de stukken die zichtbaar zijn of open liggen (bij de kasten) worden vervangen door **rood (+) en zwart (−)**, via een lusterklem; elk overblijvend groen-geel uiteinde krijgt een label **"DC − (min), GEEN aarding"**. **Nooit** een groen-gele ader van deze leidingen losmaken of als aarding gebruiken.
- **5 V, gepland (27/12/2026):** de gastenkamer komt op de omvormer 24→5 V in de verdeelkast badkamer, enkel voor controllers en kleine strips. De 5 V van de **Podium pixels** (11 stuks, ±0,7 A vol wit) rechtstreeks van de 5V-klem nemen, niet via het shield (PTC 500 mA): mogelijk mee de oorzaak van de brown-out van 9/12.
- **Aandachtspunten:** spanningsval op 5 V en 12 V over de lange stijgleiding (meten onder last); 110/220V-schakelaar van de voeding op 220V; aarding van kast en voedingen; stof uit de verluchting. Alle gastenkamer-kringen samen aan kan de 12V-voeding dicht bij 13 A brengen (in de praktijk zelden).

## 4. ACCESS3 op hetzelfde bord

Buitenlicht N2, E1, E2 via **drie 24V-drivers van 300 mA** (één per LED-paar). Getest 18/11: **N2 geeft niets** en **E1 is defect** (meestal ±20 mA, af en toe 300 mA); E2 werkt. Herstel met Maarten (ladder). Details: `ACCESS_STANDAARD.md` in de repo `ESP32C6_ACCESS`.

## 5. Montage en opstarten

*Montage (alles spanningsloos)*
1. Voedingen uit, 230V los.
2. Alles monteren en bedraden, elke draad aan beide uiteinden labelen. **Zekeringen nog niet** plaatsen, **ESP32's nog niet** insteken.
3. Weerstand meten: +5V, +12V en +24V elk tegen GND én tegen elkaar, en alle vier (ook GND) tegen de **alu-plaat**: overal open, nergens kortsluiting.
4. Polariteit nakijken van lampen, LED-drivers en LED-paren buiten.

*Opstarten, stap voor stap*

5. Voedingen aan, nog zonder zekeringen: 5V, 12V en 24V meten op de rails.
6. **5V-zekering** plaatsen: 5V meten op de aansluitingen van beide ESP32's en op de pixel-line.
7. Met de ESP32 nog los **elke signaalader** op Sense en Option meten (PIR's, reeds, PWM-ingang van de drivers): nergens boven **3,3 V**.
8. **Zekering van het fix-draadje** plaatsen: 12V meten op het fix-draadje van elke Powerpixel. Er mag geen lamp branden.
9. **Lampzekeringen één voor één** plaatsen: geen lamp mag vanzelf aangaan. Per kring Maartens schakelaar testen (aan/uit).
10. **24V-zekering** plaatsen: kijken hoe de drivers reageren zonder PWM-signaal (uit, of volledig aan?).
11. **Eerst de gastenkamer-ESP32** insteken, geflasht met de laatste ROOM-sketch (nieuw bord: `…_VOLLEDIG.bin`). `/json` nakijken. In `/settings`: kamernaam, IP .75, MOV2, SCD41 en thermostaatcontact aan; pixels zoals in §2. Elke Powerpixel apart testen. Vermogen per kring (W) invullen zodra het gemeten is. Diagnose → eenmaal "Ongebruikte NVS-gegevens wissen". SCD41 kalibreren ([aansluitingen §3](aansluitingen.md#3-bij-elke-nieuwe-scd41)). Op het Dashboard R-BandB op **actief** zetten (logging). Config downloaden naar `bin/BB_config_<datum>.json`.
12. Dan de **ACCESS3-ESP32** insteken: PWM E, PWM N2, PIR E, PIR N2 en de reeds testen.
13. Na **een uur** branden: Powerpixels, drivers en zekeringhouders voelen, schroefklemmen natrekken; **12 V meten op het bord met alle lampen aan** (spanningsval over de kabel uit de kelder).

## 6. Schema en foto's

**Schema (5/12).** De volledige bedrading van de kast boven de ingangsdeur, op één blad:
- **Bovenaan (alu-plaat, 820 × 430 mm):** de voedingen +5V, +12V en +24V met hun GND, het 12V-zekeringblok (één zekering per lichtkring), het kleine zekeringblok voor 24V (buitenleds) en 5V (controllers), de GND-blokken en links de klemmen naar de lichtkringen (12V sloten, leeslampjes, badkamer, tafelspot, bedlamp & mat, spanlampen).
- **Onderaan (Trespa-plaat, 960 × 100 mm):** links de drie 24V-drivers van 300 mA voor de buitenleds N2, E1 en E2; de PIR-printjes en het shield van ACCESS3; dan de vijf Powerpixels (4 Spanlampen → 0 Leeslampjes) met de drie schakelaars van Maarten, en rechts de gastenkamer-controller met Roomsense, thermostaat en CO2. De groene stippellijn is de pixel-line, die na pixel 4 doorloopt naar de 12 pixels rond het podium (11 pixels).
- **Rechtsboven:** de pinnen van ACCESS3 (Roomsense en Option, met meetwaarden) en een kaartje van de buitenverlichting en PIR's rond het huis (ACCESS1–3).
- **Linksboven:** het montage- en opstartplan (zoals §5).

![Schema gastenkamer en ACCESS3](schema/ACCESS3-BB_bedrading_2026-12-05.png)

Voor afdrukken of inzoomen: [de PDF](schema/ACCESS3-BB_bedrading_2026-12-05.pdf).

> **Let op:** de tekst van het opstartplan linksboven op het schema is ouder dan de tekening. Daar staat "17 pixels" en "0 Spanlamp. … 4 Leeslampjes". Geldig is: **5 gewone pixels + effectstrook van 11 ("Podium pixels")**, met **0 Leeslampjes, 1 Badkamer, 2 Tafelspot, 3 Bedlampjes, 4 Spanlampen**, zoals de tekening zelf, de labels in de kast en §2.


**Powerpixels (29/11).** Van rechts naar links: Gastenkamer-controller, dan pixel 0 Leeslampjes, 1 Badkamer, 2 Tafelspot, 3 Bedlampjes, 4 Spanlampen. De drie kanalen van elke Powerpixel zijn doorverbonden (wit). De schakelaars van Maarten hangen aan de witte klemmetjes: S3 op pixel 1 (badkamer), S2 op pixel 2 (tafelspot), S1 op pixel 4 (spanlampen). De rode draadjes zijn de fix-draadjes naar +12V (Wago "12"). Links aan pixel 4 komt de effectstrook ("Podium pixels", 11).

![Powerpixels gastenkamer](fotos/bandb_powerpixels_2026-11-29.jpg)

**Trespa-plaat (29/11).** Links ACCESS3: de drie 24V-drivers voor het buitenlicht (N2, E1, E2), het shield met de RJ45's en de ACCESS3-controller (blauw). Rechts de gastenkamer: de Powerpixels en de gastenkamer-controller. Erboven de tekening.

![Trespa-plaat gastenkamer en ACCESS3](fotos/bandb_trespa_2026-11-29.jpg)

**Bedradingskast klaar (2/12), met de tekening.** Bovenaan op de alu-plaat: links de klemmen naar de lichtkringen (deursloten, leeslampjes, badkamer, tafelspot, bedlampjes, spanlampen), het GND-blok, het 12V-zekeringblok (één zekering per kring, gelabeld), het kleine zekeringblok (buitenleds, controllers) en rechts nog een GND-blok. Onderaan op de Trespa-plaat, van links naar rechts: de klemmen naar de buitenleds (N2, E1, E2) met hun drie 24V-drivers, de shields en ACCESS3, de Powerpixels (Spanlampen → Leeslampjes, met de aansluiting "Pixelstring" voor de strook links) en het gastenkamer-shield.

![Bedradingskast gastenkamer en ACCESS3](fotos/bandb_klaar_2026-12-02.jpg)

**Kast boven de deur (8/12).** De kast op zijn plaats boven de ingangsdeur van de gastenkamer, onder het dak. Rechtsboven komen 5V, 12V en 24V binnen uit de kelder; rechts de dikke voedingskabels met lusterklemmen, met een centrale schroef op de houten wand. Links de kabels naar de lichtkringen en het buitenlicht.

![Kast boven de deur van de gastenkamer](fotos/bandb_deur_2026-12-08.jpg)
