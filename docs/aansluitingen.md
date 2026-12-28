# Zarlar ROOM: aansluitingen bij de overstap van Photon naar ESP32-C6

*v0.6 — 28 nov 2026 — Filip Delannoy (FiDel).*
> **De standaard staat in [`ROOM_STANDAARD.md`](ROOM_STANDAARD.md)**; bij twijfel geldt de standaard. **De gastenkamer** staat apart in [`BANDB.md`](BANDB.md). Bron: `Zarlar_Photon_inventaris_v3.xlsx` (Photon-sketches R1–R8).

De Photons in de rooms worden vervangen door een ESP32-C6 op het Zarlar shield. **Een ESP32-pin mag nooit meer dan 3,3 V zien.** Dit document beschrijft wat er per room aangesloten wordt (§1), wat er per room aan de bestaande sensoren moet gebeuren (§2) en wat er bij een nieuwe SCD41 te doen is (§3). ACCESS (buitenlicht) staat in de repo `ESP32C6_ACCESS`.

---

## 1. Rooms (R1–R7)

Photon-pinnen nagekeken in de productiesketches; ESP32-IO volgens de shield-mapping van ROOM v3.1.

| Signaal | Photon | Connector | ESP32-C6 | Toestel / spanning | R1 gastenkamer | R2 BADK | R3 INKOM | R4 KEUK | R5 WASPL | R6 EETPL | R7 ZITPL |
|---|---|---|---|---|---|---|---|---|---|---|---|
| DS18B20 | D3 | RoomSense | IO3 | 3,3 V | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ |
| DHT22 | D6 | RoomSense | IO6 | 3,3 V | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ |
| PIR MOV1 | D5 | RoomSense | IO5 | AM312, 3,3 V | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ |
| LDR kamerlicht | A3 | RoomSense | IO1 | 3,3 V (analoog) | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ |
| Pixels / Powerpixels | D4 | Pixel-line | IO4 | 5 V-strip, data 3,3 V | ✅ 5 Powerpixels + strook 12 | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ 2 Powerpixels + 12 klokpixels |
| **SCD41** CO2 + temp + vocht | — | I2C bij de controller | IO13 SDA / IO11 SCL | 3,3 V | ✅ | ✅ | — | — | — | — | ✅ tv-wand |
| Thermostaatcontact | A6 | Option pin 2 | IO10 | contact naar GND | ✅ | ✅ | ✅ | via HVAC | ✅ | via HVAC | via HVAC |
| (vrij) | A4 | Option pin 4 | IO18 | — | reserve (GP4) |||||||
| PIR MOV2 | A5 | Option pin 5 | IO19 | HC-SR501 op 5 V (uitgang 3,3 V), alleen of via PIReX-diodebordje | ✅ trap | — | ✅ toilet + vestiaire | — | ✅ 2× plafond | — | — |

**Vervalt:**
- CO2 via PWM (CM1106 / MH-Z19), want de SCD41 meet via I2C;
- de stofsensor Sharp (D7/A2) en de alert-LDR (A7);
- de TSL2561 als vaste room-sensor: waar hij komt, ligt nog open (zie ROOM_STANDAARD: een ROOM- of ACCESS-controller bij een raam met zicht op de hemel, die de waarde doorgeeft);
- de 2 relais van R7 (D2/A0), want die worden Powerpixels;
- de vaste DS18B20-adressen.

**SCD41:** 4× GY-SCD41 (5 nov). De sensor komt bij de controller op de I2C-bus (IO13/IO11): minstens 10–20 cm van de controller en de pixels, en niet erboven. Hij vervangt de CM1106 in de gastenkamer en op de TESTROOM; de keukensensor verhuist naar de tv-wand in de ZITPL. De DHT22 blijft.

**Thermostaat:** KEUK, EETPL en ZITPL zijn rechtstreeks bedraad naar de HVAC. Gastenkamer, BADK, INKOM en WASPL sturen een bericht naar de HVAC (Photon: via de Particle-cloud). **Na de overstap op ESP32** stuurt de RPi dat bericht (server.js v2.17, 28/12/2026): zet de kamer aan op `/hvac.html` van de portal zodra haar Photon weg is.

**HC-SR501:** voeding 5 V, maar de uitgang is 3,3 V (er zit een 3,3 V-regelaar op het moduletje). Een serieweerstand met klemdiodes volstaat dus als bescherming.

## 2. Per room: wat doen met de bestaande sensoren

### 2.1 Twee regels voor alle rooms

1. **RoomSense-kant op 3,3 V.** Shield-jumper Sense pin 8 op **3V3** en elke RoomSense-box ombouwen zoals de gastenkamer: PIR → **AM312**, DHT22 en LDR op 3V3. De oude boxen hangen vermoedelijk op 5 V (de Photon-sketch waarschuwt: LDR "not 5V tolerant, 22k series resistor"). Dan zouden DHT22 (IO6) en LDR (IO1) boven 3,3 V uitkomen.
2. **Option-kant: voeding mag 5 V blijven, de signalen niet.** De Option-kabel levert zowel 5 V (pin 1) als 3V3 (pin 8). De MOV2-PIR's (HC-SR501) blijven op 5 V, alleen of samengevoegd via een PIReX-diodebordje. Hun uitgang is 3,3 V. Controle: **meten** (§2.3).

### 2.2 Per room

| Room | RoomSense-kant | Option-kant | Nieuw |
|---|---|---|---|
| **R1 gastenkamer** | ✅ al op 3V3 | TSTAT: blijft. MOV2 (HC-SR501, trap): blijft op 5 V, signaal meten. CM1106: **verwijderd**. | SCD41 bij de controller. 5 Powerpixels (TRIO) + strook van 11 ("Podium pixels"), zie [BANDB](BANDB.md). |
| **R2 BADK** | werkt volgens FiDel al op 3V3 (25/12/2026), nameten | TSTAT: blijft. | SCD41 bij de controller. |
| **R3 INKOM** | ombouwen naar 3V3; **stofsensor (Sharp) loskoppelen** | TSTAT: blijft. MOV2 (toilet + vestiaire, 2 PIR's): blijft op 5 V, signaal meten. **Alert-LDR loskoppelen.** | — |
| **R4 KEUK** | ombouwen naar 3V3 | niets (TSTAT via HVAC); Option-kabel niet nodig | — (CO2 verhuist naar ZITPL) |
| **R5 WASPL** | ombouwen naar 3V3 | TSTAT: blijft. MOV2 (2 PIR's plafond): blijft op 5 V, signaal meten. | — |
| **R6 EETPL** | ombouwen naar 3V3 | niets (TSTAT via HVAC) | — |
| **R7 ZITPL** | **nieuwe RoomSense-box** (nog niet in gebruik, bevestigd door FiDel 25/12/2026). Aan het plafond, naast de CO-sensor, komen 8 UTP-draden uit: RJ45-stekker eraan zetten, elke draad eerst doormeten, en pin 7 (GND) en 8 (3V3) controleren vóór het insteken | niets (TSTAT via HVAC) | SCD41 bij de controller (tv-wand, naast de tv); 2 Powerpixels + 12 klokpixels in de plaats van de 2 relais (die schakelen nu 12 V: muurspots, 4 lampen, en RGB-strip rond de tv). |

**R4 KEUK, pixel-line** (gezien in de kast 27/12/2026; gaat voor op de tekening): PowerPixel 0 = klok (R) · vrij (G) · raam (B); PowerPixel 1 = spots + raamstrip (kanalen parallel). **Gepland:** klok = eiken klokkast aan de oostmuur (slingerruimte + strip bovenop); eiland = strip onder de zitplaatsen, kabel ligt er maar is niet aangesloten, kanaal G is vrij. De drie kanalen van één PowerPixel gaan in de ROOM-sketch samen aan: apart bedienen = per kring een eigen PowerPixel (standaard §1.3).

**R5 WASPL, thermostaat** (briefje op het shield, gezien 27/12/2026): op de Photon werkte de thermostaat niet met de interne pull-up, enkel met een weerstand van **10 kΩ**. De ESP32 gebruikt op Option pin 2 (IO10) ook een interne pull-up: bij de ombouw testen, en zo nodig 10 kΩ naar **3V3** zetten (nooit naar 5 V). De ControlPiXels: 0 = wasplaats, 1 = vestiaire + wc (R, G, B en GND naar de PWM-ingang van de 24V-drivers).

### 2.3 Meten vóór je de ESP32 aansluit

**Eerst de 5 V op de klem van de controller:** minstens **4,7 V**, met alle lampen van de kast aan ([standaard](ROOM_STANDAARD.md) §1.3). Gemeten op 27/12/2026, vóór het splitsen van de 5 V: KEUK 4,63 V (lampen uit) en 4,34 V (aan), EETPL 4,57 V, BADK 4,64 V, WASPL 4,64 V. Na een korte onderbreking van de 5 V (zekering vervangen, 13:49) bleef de Photon van de wasplaats hangen; pas na een reset om 22 uur weer online. Te laag? Eerst oplossen.

Daarna per room, met de kabels aangesloten op de sensoren maar **nog niet op het shield**:

1. Voeding aanleggen zoals het shield die zal geven: RoomSense pin 8 = 3V3; Option pin 1 = 5 V en pin 8 = 3V3. Kan ook met de labovoeding.
2. Op elke **signaalader** van beide RJ45's tegen GND meten: in rust, en bij beweging voor de PIR's.
3. **Nooit meer dan 3,3 V.** Een MOV2 via PIReX-diodebordje geeft ±3 V bij beweging: in orde (drempel ESP32 ±2,5 V).
4. Hoger? Niet aansluiten: eerst de oorzaak zoeken (sensor op 5 V, pull-up naar 5 V).

Tip: een **1 kΩ in serie** op de MOV2-ader (bv. in het klemmenbordje) beschermt de ESP32 als er toch eens iets misloopt, en hindert de werking niet.

### 2.4 Pixellatten voor slaapkamer en eetplaats (ontwerp 27/12/2026)

16 aluminium latten met elk **29 adresseerbare leds** (5 V, WS2812-type), in serie op de muur, onder aan de bruine betonplexplank.

- **Richting:** de rode pijl op het deksel wijst van ingang naar uitgang. **Ingang** (DI, kant van het klemmetje): rood = +5 V, **geel = data**, zwart = min. **Uitgang** (DO): rood = +5 V, **wit = data**, zwart = min. Van lat naar lat: wit op geel.
- **Stroom:** één lat vol wit 1,7 A; alle 16 samen 28 A. Max. stroom van de strook in `/settings`: **6 A per kamer**.
- **Hoogstens 300 pixels per controller** = 10 latten. De 16 latten dus over twee controllers.
- **5 V injecteren om de 2 latten**, op rood én zwart, vanaf een doorlopende draad van 2,5 mm² langs de plank. De dunne draadjes van de latten mogen niet de stroom van de hele reeks dragen.
- **5 V uit de kelder** (linkerstrip verdeelkast badkamer, zekering 15 A), met een eigen zekering per kamer (7,5 A). Niet van de controllers-5 V.
- **Min van de strip verbinden met de min van de controller**, anders werkt de data niet.
- Eerst één lat testen, dan pas de reeks vastschroeven. Flikkert de eerste led: 74AHCT125 op de data.

## 3. Bij elke nieuwe SCD41

1. **Draadkleuren doormeten** van het meegeleverde kabeltje (op de print: SDA – SCL – GND – VCC). Niet vertrouwen op rood = VCC. VCC op **3,3 V**. Extra pull-ups zijn niet nodig (3,3 kΩ op het shield).
2. **Een kwartier in buitenlucht**: hij hoort rond de ingestelde "CO2 buitenlucht" (standaard 420 ppm) te lezen. Zo niet: knop **"Kalibreren in buitenlucht"** in `/settings`.
3. **ASC** (automatische kalibratie): **aan** in kamers die regelmatig gelucht worden, **uit** in afgesloten ruimtes; daar af en toe in buitenlucht kalibreren.

## 4. Uitrol

1. Gastenkamer als eerste room: opstarten volgens [BANDB](BANDB.md) §5.
2. De andere rooms één per één: RoomSense ombouwen naar 3V3, meten (§2.3), ESP32 in de plaats van de Photon, zelfde sketch. Na het instellen het configbestand downloaden naar `bin/`.

## 5. Idee: radar LD2420 in de RoomSense in plaats van de AM312 (28/12/2026)

**Waarom:** een radar ziet ook iemand die stilzit, een AM312 niet. Eerste kandidaat: boven de zetel in de zitplaats, zodat het licht niet uitgaat tijdens het tv-kijken. Vier stuks besteld (21/12), om te proberen.

| Gegeven (fabrikant) | Waarde |
|---|---|
| Voeding | 3,0–3,6 V, gemiddeld 50 mA |
| Frequentie · hoek | 24 GHz · ±60° |
| Bereik aan de muur | beweging 8 m · kleine beweging 6 m |
| Bereik aan het plafond | beweging 5 m · kleine beweging 4 m |
| Uitgang aanwezigheid | 3,3 V = iemand aanwezig, 0 V = niemand |
| Instellen (afstand, gevoeligheid, wachttijd) | via UART, 115200 baud |
| Afmetingen | 20 × 20 mm |

**Aansluiten (te proberen):** 3V3 → RoomSense 8 · GND → RoomSense 7 · OT2 → RoomSense 2 (IO5). Eerst meten welke pin de aanwezigheid geeft: dat kan per firmware verschillen.

**Werkt nog niet met ROOM v3.26.** De sketch reageert op de overgang van hoog naar laag. Bij een AM312 is dat het einde van de korte puls, dus de lamp gaat enkele seconden te laat aan. De radar blijft hoog zolang er iemand is: de lamp zou pas aangaan als die persoon weggaat. Nodig (na GO, versie nog te bepalen): reageren zodra het signaal hoog wordt, en de lichttijd blijven verlengen zolang het hoog is. Dat maakt ook de AM312 sneller.

**Let op:** radar kijkt door hout, gips en kunststof (dus ook door het kastje), maar niet door metaal. Hij kan mensen in de kamer ernaast zien, en bewegende gordijnen of een ventilator als aanwezigheid nemen.

## 6. Open punt

- Is de pinvolgorde van de RJ45 op het shield (pin 1–8) dezelfde als de klemvolgorde op de tekening?
