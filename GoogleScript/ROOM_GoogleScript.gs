// ============================================================
// ROOM CONTROLLER DATA LOGGER - Google Apps Script v1.11
// Ontvangt JSON-push van de Zarlar Dashboard (room controllers)
// en logt naar Google Sheet, tabblad "Data" — één tabblad voor alle kamers.
//
// v1.11 (5dec26): waarschuwingsmails per kamer (zoals VAKANTIEHUIZEN): geen gegevens > 30 min (trigger elke 10 min),
//   te koud < 10 °C, vocht > 80 %, CO2 > 2000 ppm gedurende 30 min; herstelmelding; max. 1 mail per 6 u per alarm.
//   Menu: + Testmails sturen, Alarmen wissen. Installeren maakt de trigger (Google vraagt toestemming: mail, triggers).
// v1.10 (5dec26): twee kolommen na "Bed": "Vermogen (W)" (pw) en "Verbruik (kWh)" (kwh, 2 decimalen), van ROOM v3.20.
//   herschikKolommen_ voegt ze in bij de eerste post; de kolommen erna schuiven op met hun data.
// v1.9 (5dec26): "Pixel mode" (u) als tekst: apostrof ervoor, zodat de nullen vooraan blijven ("000000" i.p.v. 0).
// v1.8 (5dec26): kolommen in groepsvolgorde (identiteit · temperaturen · vocht/lucht · verwarming · licht/beweging ·
//   verlichting · in/uitgangen · diagnose), zoals /json van ROOM v3.17. herschikKolommen_ verplaatst de bestaande
//   kolommen met hun data (zoals VAKANTIEHUIZEN v1.5): vanzelf bij de eerste doPost, of via Installeren / herstellen.
//   A Tijdstempel, B Uptime, C Kamer blijven staan (keuzelijst en filter ongewijzigd).
// v1.7 (5dec26): menu "Rooms" in de Sheet (zoals VAKANTIEHUIZEN v1.6): Installeren / herstellen ·
//   Kamerlijst herbouwen. Melding rechtsonder. archiveerEnNieuweKoppen weg (eenmalig voor v1.6);
//   setupHeaders intern (setupHeaders_). Loggen, kolommen en filter ongewijzigd.
// v1.6a (28nov26): kamerfilter begint op rij 1 (filterknopjes niet in de kolomkoppen).
//
// Alle versies: docs/VERSIEGESCHIEDENIS.md in de repo ESP32C6_ROOMS.
//
// ⚠️  DEPLOYMENT INSTRUCTIE (BELANGRIJK):
//   Gebruik bij elke update: "Implementeren" → "Implementaties beheren"
//   → potlood-icoon (Bewerken) → Versie: "Nieuwe versie" → Implementeren
//   De URL blijft dan DEZELFDE → Zarlar Dashboard hoeft niet aangepast!
//   "Nieuwe implementatie" geeft ALTIJD een nieuwe URL → updates stoppen.
//
// ============================================================

// ============================================================
// ⚙️  CONFIGURATIE — pas hier aan zonder de rest aan te raken
// ============================================================
const SHEET_NAME   = "Data";          // tabblad waar gelogd wordt
const MAX_ROWS     = 20000;           // maximum aantal datarijen (excl. koppen)
const HEADER_ROWS  = 2;               // rij 1 = keuzelijst (C1) + titel (D1), rij 2 = kolomtitels
const FILTER_CELL  = "C1";            // keuzelijst kamerfilter (boven de kolom "Kamer")
const ROOM_COL     = 3;               // kolom C = Kamer
// ============================================================

// Kolomlijst: [titel, JSON-key, soort]
//   "num0"  ontbrekend → 0      (tellers, vlaggen, standen)
//   "leeg"  ontbrekend/null → lege cel (metingen)
//   "tekst" ontbrekend → lege cel
//   speciale keys: "_ts" (tijdstempel), "room", "t" (pixelstring)
const COLUMNS = [   // v1.8: groepsvolgorde, zelfde als /json van ROOM v3.17
  // identiteit
  ["Tijdstempel",   "_ts",  "tekst"],  // A
  ["Uptime (s)",    "a",    "num0"],   // B
  ["Kamer",         "room", "tekst"],  // C  (keuzelijst in C1)
  // temperaturen
  ["Temp2 (°C)",    "f",    "leeg"],   // D  DS18B20 primair
  ["Tds2 (°C)",     "ah",   "leeg"],   // E
  ["Tds3 (°C)",     "ai",   "leeg"],   // F
  ["Tds4 (°C)",     "aj",   "leeg"],   // G
  ["Tds5 (°C)",     "an",   "leeg"],   // H
  ["Tds6 (°C)",     "ao",   "leeg"],   // I
  ["DS count",      "ag",   "num0"],   // J
  ["Temp1 (°C)",    "e",    "leeg"],   // K  DHT22
  ["SCD temp (°C)", "al",   "leeg"],   // L
  // vocht en lucht
  ["Vocht (%)",     "h",    "leeg"],   // M
  ["SCD vocht (%)", "am",   "leeg"],   // N
  ["Dauwpt (°C)",   "i",    "leeg"],   // O
  ["Dew Alert",     "j",    "num0"],   // P
  ["CO2 (ppm)",     "k",    "leeg"],   // Q
  ["Vent (%)",      "g",    "num0"],   // R
  // verwarming
  ["Set (°C)",      "c",    "num0"],   // S
  ["Eff. set (°C)", "ak",   "leeg"],   // T
  ["HEAT",          "b",    "num0"],   // U
  ["TSTAT",         "d",    "num0"],   // V
  ["Thuis",         "v",    "num0"],   // W
  // licht en beweging
  ["Licht LDR",     "m",    "num0"],   // X
  ["Nacht",         "o",    "num0"],   // Y
  ["MOV1",          "w",    "num0"],   // Z
  ["MOV2",          "x",    "num0"],   // AA
  ["MOV1 licht",    "y",    "num0"],   // AB
  ["MOV2 licht",    "z",    "num0"],   // AC
  // verlichting
  ["Pixels aan",    "t",    "tekst"],  // AD
  ["Pixel mode",    "u",    "tekst"],  // AE
  ["R",             "q",    "num0"],   // AF
  ["G",             "r",    "num0"],   // AG
  ["B",             "s",    "num0"],   // AH
  ["Bed",           "p",    "num0"],   // AI
  ["Vermogen (W)",  "pw",   "leeg"],   // AJ  v1.10
  ["Verbruik (kWh)","kwh",  "kwh"],    // AK  v1.10: afgerond op 2 decimalen
  // algemene in- en uitgangen
  ["GP1",           "ap",   "leeg"],   // AL
  ["GP2",           "aq",   "leeg"],   // AM
  ["GP3 (V)",       "ar",   "leeg"],   // AN
  ["GP4",           "as",   "leeg"],   // AO
  // diagnose
  ["RSSI (dBm)",    "ac",   "num0"],   // AP
  ["Mem (%)",       "ad",   "num0"],   // AQ
  ["Heap block",    "ae",   "num0"],   // AR
  ["Heap min",      "af",   "num0"],   // AS
];
const NCOLS = COLUMNS.length;  // 45 (v1.10)


// ============================================================
// ONTVANGEN — elke 5 minuten per room, vanuit de Zarlar Dashboard
// ============================================================
function doPost(e) {
  try {
    const data  = JSON.parse(e.postData.contents);
    const sheet = getDataSheet_();
    if (needsReorder_(sheet)) herschikKolommen_(sheet);   // v1.8: eenmalig na de update

    const timestamp = Utilities.formatDate(new Date(), "Europe/Brussels", "yyyy-MM-dd HH:mm:ss");
    const room = data.room || "?";

    const row = COLUMNS.map(function (col) {
      const key = col[1], kind = col[2];
      if (key === "_ts")  return timestamp;
      if (key === "room") return room;
      if (key === "t")    return data.t || "P=00000000";  // "P=" → leading zeros blijven bewaard
      if (key === "u")    return "'" + (data.u || "0");    // v1.9: apostrof = tekst (onzichtbaar), nullen blijven
      const v = data[key];
      if (v === undefined || v === null || v === "") return (kind === "num0") ? 0 : "";
      if (kind === "kwh") return Math.round(Number(v) * 100) / 100;   // v1.10: 2 decimalen
      return v;
    });

    sheet.appendRow(row);

    // MAX_ROWS bewaking: verwijder oudste datarij (rij 3) als limiet overschreden
    if (sheet.getLastRow() - HEADER_ROWS > MAX_ROWS) {
      sheet.deleteRow(HEADER_ROWS + 1);
    }

    // Kamerfilter: nieuwe room in de keuzelijst, actief filter ook op de nieuwe rij
    const lijstGewijzigd = addRoomToList_(sheet, room);
    const keuze = String(sheet.getRange(FILTER_CELL).getValue() || "ALL");
    if (keuze !== "ALL" || lijstGewijzigd) applyRoomFilter_(sheet, keuze);

    try { roomAlarm_(data); } catch (err) { Logger.log("alarm fout: " + err); }   // v1.11

    return ContentService
      .createTextOutput(JSON.stringify({ status: "success", message: "Room data gelogd",
                                         timestamp: timestamp, room: room, uptime: data.a || 0 }))
      .setMimeType(ContentService.MimeType.JSON);

  } catch (error) {
    Logger.log("doPost fout: " + error.toString());
    return ContentService
      .createTextOutput(JSON.stringify({ status: "error", message: error.toString() }))
      .setMimeType(ContentService.MimeType.JSON);
  }
}


// ============================================================
// KAMERFILTER — keuzelijst in C1
// ============================================================

// Simple trigger: draait vanzelf als iemand de Sheet bewerkt.
function onEdit(e) {
  if (!e || !e.range) return;
  const sheet = e.range.getSheet();
  if (sheet.getName() !== SHEET_NAME) return;
  if (e.range.getA1Notation() !== FILTER_CELL) return;
  applyRoomFilter_(sheet, String(e.value || "ALL"));
}

// Filter op kolom C: één room tonen, of alles (ALL). Verbergt alleen rijen, wist niets.
function applyRoomFilter_(sheet, keuze) {
  const bestaand = sheet.getFilter();
  if (bestaand) bestaand.remove();
  if (!keuze || keuze === "ALL") return;
  // v1.6a: filter vanaf rij 1, zodat de filterknopjes in de zwarte balk staan en niet in de koppen (rij 2).
  // Rij 2 valt dan binnen de gefilterde rijen: de formule laat de koprij altijd staan.
  // Geen komma's of puntkomma's in de formule (werkt in elke taalinstelling van de Sheet).
  const lastRow = Math.max(sheet.getLastRow(), HEADER_ROWS + 1);
  const range = sheet.getRange(1, 1, lastRow, NCOLS);
  const kol = columnLetter_(ROOM_COL);
  const kop = String(COLUMNS[ROOM_COL - 1][0]).replace(/"/g, '""');
  const kamer = String(keuze).replace(/"/g, '""');
  const formule = '=(($' + kol + '2="' + kop + '")+($' + kol + '2="' + kamer + '"))>0';
  range.createFilter().setColumnFilterCriteria(ROOM_COL,
    SpreadsheetApp.newFilterCriteria().whenFormulaSatisfied(formule).build());
}

// Kolomnummer (1 = A) naar letter(s), bv. 3 -> "C", 43 -> "AQ".
function columnLetter_(n) {
  let s = "";
  while (n > 0) { const m = (n - 1) % 26; s = String.fromCharCode(65 + m) + s; n = Math.floor((n - 1) / 26); }
  return s;
}

// Voeg een room toe aan de keuzelijst als die nog niet bestaat. Geeft true als de lijst wijzigde.
function addRoomToList_(sheet, room) {
  if (!room || room === "?") return false;
  const props = PropertiesService.getDocumentProperties();
  const rooms = JSON.parse(props.getProperty("rooms") || "[]");
  if (rooms.indexOf(room) !== -1) return false;
  rooms.push(room);
  rooms.sort();
  props.setProperty("rooms", JSON.stringify(rooms));
  setRoomDropdown_(sheet, rooms);
  return true;
}

function setRoomDropdown_(sheet, rooms) {
  const cell = sheet.getRange(FILTER_CELL);
  const rule = SpreadsheetApp.newDataValidation()
    .requireValueInList(["ALL"].concat(rooms), true)
    .setAllowInvalid(false)
    .build();
  cell.setDataValidation(rule);
  if (!cell.getValue()) cell.setValue("ALL");
}


// ============================================================
// MENU "Rooms" — verschijnt bij het openen van de Sheet (simple trigger)
// ============================================================
function onOpen() {
  SpreadsheetApp.getUi().createMenu("Rooms")
    .addItem("Installeren / herstellen", "installeren")
    .addItem("Kamerlijst herbouwen", "kamerlijstHerbouwen")
    .addItem("Testmails sturen", "testmailsSturen")
    .addItem("Alarmen wissen", "alarmenWissen")
    .addToUi();
}

function melding_(tekst) {
  Logger.log(tekst);
  try { SpreadsheetApp.getActiveSpreadsheet().toast(tekst, "Rooms", 8); } catch (e) {}
}

// Installeren / herstellen: koppen en opmaak (rij 1 en 2), kamerlijst, filter op ALL.
// De data blijft staan. Veilig om opnieuw uit te voeren.
function installeren() {
  const sheet = getDataSheet_();
  const verplaatst = needsReorder_(sheet);
  if (verplaatst) herschikKolommen_(sheet);   // v1.8
  setupHeaders_();
  const n = bouwKamerlijst_(sheet);
  applyRoomFilter_(sheet, "ALL");
  // v1.11: controle "geen gegevens" elke 10 minuten (oude trigger eerst weg)
  ScriptApp.getProjectTriggers().forEach(function (t) {
    if (t.getHandlerFunction() === "controleGeenGegevens") ScriptApp.deleteTrigger(t);
  });
  ScriptApp.newTrigger("controleGeenGegevens").timeBased().everyMinutes(10).create();
  melding_((verplaatst ? "Kolommen herschikt. " : "") + "Koppen en opmaak hersteld (" + NCOLS + " kolommen), kamerlijst: " + n +
    " kamers, filter: ALL. Controle elke 10 min aan; mails naar " + ALARM_MAIL + ".");
}

// Kamerlijst herbouwen: alle kamernamen uit kolom C opnieuw in de keuzelijst van C1.
function kamerlijstHerbouwen() {
  const sheet = getDataSheet_();
  const n = bouwKamerlijst_(sheet);
  melding_("Kamerlijst herbouwd: " + n + " kamers.");
}

function bouwKamerlijst_(sheet) {
  const last = sheet.getLastRow();
  const set = {};
  if (last > HEADER_ROWS) {
    sheet.getRange(HEADER_ROWS + 1, ROOM_COL, last - HEADER_ROWS, 1).getValues().forEach(function (r) {
      const v = String(r[0] || "").trim();
      if (v && v !== "?") set[v] = true;
    });
  }
  const rooms = Object.keys(set).sort();
  PropertiesService.getDocumentProperties().setProperty("rooms", JSON.stringify(rooms));
  const cell = sheet.getRange(FILTER_CELL);
  const keuze = String(cell.getValue() || "ALL");
  if (keuze !== "ALL" && rooms.indexOf(keuze) === -1) {   // gekozen kamer bestaat niet meer
    cell.setDataValidation(null);
    cell.setValue("ALL");
    applyRoomFilter_(sheet, "ALL");
  }
  setRoomDropdown_(sheet, rooms);
  return rooms.length;
}


// ============================================================
// KOPPEN — via het menu (Installeren / herstellen)
// ============================================================
function setupHeaders_() {
  const ss    = SpreadsheetApp.getActiveSpreadsheet();
  const sheet = getDataSheet_();

  // genoeg kolommen?
  if (sheet.getMaxColumns() < NCOLS) {
    sheet.insertColumnsAfter(sheet.getMaxColumns(), NCOLS - sheet.getMaxColumns());
  }

  // rij 1 en 2 helemaal leegmaken (ook oude validatie en opmaak)
  const kop = sheet.getRange(1, 1, HEADER_ROWS, sheet.getMaxColumns());
  kop.clear();
  kop.clearDataValidations();

  // --- Rij 1: A1 "Kamer:", C1 keuzelijst, D1 titel + URL ---
  sheet.getRange(1, 1, 1, sheet.getMaxColumns())
    .setBackground("#222222").setFontColor("#cccccc").setFontSize(9).setVerticalAlignment("middle");
  sheet.getRange("A1").setValue("Kamerfilter →").setHorizontalAlignment("right").setFontStyle("italic");
  const keuze = sheet.getRange(FILTER_CELL);
  keuze.setBackground("#ffffff").setFontColor("#000000").setFontSize(10).setFontWeight("bold")
       .setHorizontalAlignment("center");
  setRoomDropdown_(sheet, JSON.parse(PropertiesService.getDocumentProperties().getProperty("rooms") || "[]"));
  keuze.setValue("ALL");
  sheet.getRange("D1").setValue("ROOM CONTROLLER DATA LOGGER v1.11  |  " + ss.getUrl())
       .setFontStyle("italic").setHorizontalAlignment("left");
  sheet.setRowHeight(1, 24);

  // --- Rij 2: kolomtitels ---
  const titels = COLUMNS.map(function (c) { return c[0]; });
  sheet.getRange(2, 1, 1, NCOLS).setValues([titels])
    .setFontSize(10).setFontWeight("normal").setFontStyle("normal")
    .setFontColor("#ffffff").setBackground("#000000")
    .setHorizontalAlignment("center").setVerticalAlignment("middle").setWrap(true);
  sheet.setRowHeight(2, 36);

  // --- Kolombreedtes ---
  for (let c = 1; c <= NCOLS; c++) sheet.setColumnWidth(c, 55);
  sheet.setColumnWidth(1, 135);   // Tijdstempel
  sheet.setColumnWidth(3, 90);    // Kamer (keuzelijst)
  sheet.setColumnWidth(COLUMNS.map(function (c) { return c[1]; }).indexOf("t") + 1, 85);   // Pixels aan

  sheet.setFrozenRows(HEADER_ROWS);
  sheet.setFrozenColumns(1);
}


// ============================================================
// WAARSCHUWINGSMAILS (v1.11) — per kamer (veld "room"), eigen toestand in de Script Properties
//  1) roomAlarm_(data) bij elke POST: te koud, te vochtig, CO2 te hoog (na ALARM_CO2_MIN minuten).
//  2) controleGeenGegevens() elke 10 min (trigger van Installeren): geen POST meer > NODATA_MIN minuten.
// Lege of 0-waarden geven geen alarm. Hoogstens 1 mail per ALARM_PAUSE_H uur per alarm; herstelmail bij herstel.
// ============================================================
const ALARM_MAIL    = "filip.delannoy@gmail.com";
const ALARM_PAUSE_H = 6;      // uren tussen twee mails voor hetzelfde alarm
const NODATA_MIN    = 30;     // minuten zonder POST voor "geen gegevens"
const ALARM_CO2_MIN = 30;     // minuten dat CO2 te hoog moet blijven
const ALARM_TZ      = "Europe/Brussels";
// dir "laag" = alarm onder limit, herstel vanaf limit + hyst; "hoog" = alarm boven limit, herstel onder limit - hyst
const ALARM_CHECKS = [
  { id: "koud", label: "Temperatuur", unit: "°C",  dir: "laag", limit: 10,   hyst: 1.5, val: function (d) { return roomTemp_(d); } },
  { id: "vocht", label: "Vocht",      unit: "%",   dir: "hoog", limit: 80,   hyst: 5,   val: function (d) { return alarmNum_(d.h); } },
  { id: "co2",  label: "CO2",         unit: "ppm", dir: "hoog", limit: 2000, hyst: 200, val: function (d) { return alarmNum_(d.k); }, minutes: ALARM_CO2_MIN }
];

function alarmNum_(v) {
  if (v === null || v === undefined || v === "") return null;
  const n = Number(String(v).replace(",", "."));
  return (isFinite(n) && n !== 0) ? n : null;   // 0 = geen betrouwbare meting
}
function roomTemp_(d) {   // zoals de RPi: DS18B20, anders DHT22, anders SCD41
  const ok = function (v) { v = alarmNum_(v); return (v !== null && v >= -10 && v <= 40) ? v : null; };
  const f = ok(d.f), e = ok(d.e), al = ok(d.al);
  return f !== null ? f : (e !== null ? e : al);
}
function alarmFmt_(v, unit) { return v === null ? "—" : (unit === "°C" ? v.toFixed(1).replace(".", ",") : Math.round(v)) + " " + unit; }
function alarmNow_() { return Utilities.formatDate(new Date(), ALARM_TZ, "yyyy-MM-dd HH:mm"); }
function alarmSend_(subject, body) { MailApp.sendEmail(ALARM_MAIL, subject, body); }
function roomKey_(room) { return String(room || "?").replace(/[^A-Za-z0-9_-]/g, "_") + "_"; }
function alarmValues_(d) {
  return ALARM_CHECKS.map(function (c) { return c.label + ": " + alarmFmt_(c.val(d), c.unit); }).join("\n");
}

function roomAlarm_(data) {
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(5000)) return;
  try {
    const props = PropertiesService.getScriptProperties();
    const now = Date.now();
    const room = String(data.room || "?");
    const rk = roomKey_(room);
    props.setProperty(rk + "lastPost", String(now));
    props.setProperty(rk + "name", room);
    if (props.getProperty(rk + "nodata_active") === "1") {
      props.deleteProperty(rk + "nodata_active");
      props.deleteProperty(rk + "nodata_last");
      alarmSend_("✅ " + room + " stuurt weer gegevens", "De kamer stuurt weer gegevens (" + alarmNow_() + ").");
    }
    ALARM_CHECKS.forEach(function (c) {
      const v = c.val(data);
      if (v === null) return;
      const bad = c.dir === "laag" ? v < c.limit : v > c.limit;
      const good = c.dir === "laag" ? v >= c.limit + c.hyst : v < c.limit - c.hyst;
      const active = props.getProperty(rk + "al_" + c.id) === "1";
      const last = Number(props.getProperty(rk + "last_" + c.id) || 0);
      if (bad) {
        if (c.minutes) {   // moet een tijd aanhouden
          let since = Number(props.getProperty(rk + "since_" + c.id) || 0);
          if (!since) { since = now; props.setProperty(rk + "since_" + c.id, String(now)); }
          if (now - since < c.minutes * 60000) return;
        }
        if (!active || (now - last) >= ALARM_PAUSE_H * 3600000) {
          const grens = (c.dir === "laag" ? "onder " : "boven ") + c.limit + " " + c.unit + (c.minutes ? " (al " + c.minutes + " min)" : "");
          alarmSend_("⚠️ " + room + ": " + c.label + " " + alarmFmt_(v, c.unit) + " (" + grens + ")",
            c.label + " is " + grens + ".\n\n" + alarmValues_(data) + "\n\nTijdstip: " + alarmNow_() +
            "\nVolgende mail voor dit alarm na " + ALARM_PAUSE_H + " uur.");
          props.setProperty(rk + "al_" + c.id, "1");
          props.setProperty(rk + "last_" + c.id, String(now));
        }
      } else {
        if (!bad) props.deleteProperty(rk + "since_" + c.id);
        if (active && good) {
          alarmSend_("✅ " + room + ": " + c.label + " weer " + alarmFmt_(v, c.unit),
            c.label + " is weer in orde.\n\n" + alarmValues_(data) + "\n\nTijdstip: " + alarmNow_());
          props.deleteProperty(rk + "al_" + c.id);
          props.deleteProperty(rk + "last_" + c.id);
        }
      }
    });
  } finally {
    lock.releaseLock();
  }
}

function controleGeenGegevens() {   // tijd-trigger (elke 10 min), gemaakt door Installeren
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(5000)) return;
  try {
    const props = PropertiesService.getScriptProperties();
    const all = props.getProperties();
    const now = Date.now();
    Object.keys(all).forEach(function (key) {
      if (!/_lastPost$/.test(key)) return;
      const rk = key.slice(0, -"lastPost".length);
      const room = all[rk + "name"] || rk.slice(0, -1);
      const lastPost = Number(all[key] || 0);
      if (!lastPost) return;
      const min = (now - lastPost) / 60000;
      if (min < NODATA_MIN) return;
      const active = all[rk + "nodata_active"] === "1";
      const last = Number(all[rk + "nodata_last"] || 0);
      if (!active || (now - last) >= ALARM_PAUSE_H * 3600000) {
        alarmSend_("⚠️ " + room + " stuurt geen gegevens meer",
          "Laatste gegevens: " + Utilities.formatDate(new Date(lastPost), ALARM_TZ, "yyyy-MM-dd HH:mm") +
          " (" + Math.floor(min) + " min geleden).\nMogelijke oorzaken: stroom, Wi-Fi, de controller of het Dashboard dat logt.\n\nTijdstip: " + alarmNow_());
        props.setProperty(rk + "nodata_active", "1");
        props.setProperty(rk + "nodata_last", String(now));
      }
    });
  } finally {
    lock.releaseLock();
  }
}

// Testmails sturen: 1 proefmail + 1 alarm (koud) voor kamer "TEST"; ruimt daarna op.
function testmailsSturen() {
  alarmSend_("Rooms: proefmail", "Proefmail van het alarmscript (" + alarmNow_() + ").\n\nGrenzen: geen gegevens > " + NODATA_MIN +
    " min, temperatuur < 10 °C, vocht > 80 %, CO2 > 2000 ppm gedurende " + ALARM_CO2_MIN + " min. Max. 1 mail per " + ALARM_PAUSE_H + " u per alarm.");
  roomAlarm_({ room: "TEST", f: 8.5, h: 50, k: 600 });
  const props = PropertiesService.getScriptProperties();
  Object.keys(props.getProperties()).forEach(function (k) { if (k.indexOf("TEST_") === 0) props.deleteProperty(k); });
  melding_("2 testmails verstuurd naar " + ALARM_MAIL + " (proef, te koud). Testtoestand gewist.");
}

// Alarmen wissen: alle alarmtoestand op nul (na een storing of tests).
function alarmenWissen() {
  PropertiesService.getScriptProperties().deleteAllProperties();
  melding_("Alle alarmtoestand gewist.");
}


// ============================================================
// KOLOMMEN HERSCHIKKEN (v1.8) — verplaatst bestaande kolommen met hun data naar de volgorde van COLUMNS
// ============================================================
// true als de koprij (rij 2) niet in de volgorde van COLUMNS staat
function needsReorder_(sheet) {
  if (sheet.getLastRow() < HEADER_ROWS || String(sheet.getRange(HEADER_ROWS, 1).getValue()) !== COLUMNS[0][0]) return false;
  const kop = sheet.getRange(HEADER_ROWS, 1, 1, Math.min(Math.max(sheet.getLastColumn(), 1), NCOLS)).getValues()[0];
  for (let i = 0; i < NCOLS; i++) if (String(kop[i] || "") !== COLUMNS[i][0]) return true;
  return false;
}

function herschikKolommen_(sheet) {
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(30000)) throw new Error("Blad bezet, probeer opnieuw");
  try {
    if (!needsReorder_(sheet)) return;   // intussen al gedaan (andere post)
    const filter = sheet.getFilter();
    if (filter) filter.remove();          // moveColumns kan niet met een actieve filter
    const titel = sheet.getRange("D1").getValue();   // rij 1: titel in D1 mag niet mee verschuiven
    sheet.getRange("D1").setValue("");
    if (sheet.getMaxColumns() < NCOLS) sheet.insertColumnsAfter(sheet.getMaxColumns(), NCOLS - sheet.getMaxColumns());
    const lastCol = Math.max(sheet.getLastColumn(), NCOLS);
    const kop = sheet.getRange(HEADER_ROWS, 1, 1, lastCol).getValues()[0].map(function (v) { return String(v || ""); });
    const nieuw = [];
    for (let i = 0; i < NCOLS; i++) {
      const naam = COLUMNS[i][0];
      const pos = kop.indexOf(naam);
      if (pos < 0) {                                   // kolom bestaat nog niet: lege kolom op zijn plaats
        sheet.insertColumnBefore(i + 1);
        sheet.getRange(HEADER_ROWS, i + 1).setValue(naam);
        kop.splice(i, 0, naam);
        nieuw.push(naam);
        continue;
      }
      if (pos !== i) {
        sheet.moveColumns(sheet.getRange(1, pos + 1, sheet.getMaxRows(), 1), i + 1);
        const v = kop.splice(pos, 1)[0];
        kop.splice(i, 0, v);
      }
    }
    sheet.getRange(1, 4, 1, NCOLS - 3).setValue("");   // rij 1 vanaf D leeg, titel terug in D1
    sheet.getRange("D1").setValue(titel);
    const keuze = String(sheet.getRange(FILTER_CELL).getValue() || "ALL");
    applyRoomFilter_(sheet, keuze);       // filter terug zoals hij was
    Logger.log("Kolommen herschikt" + (nieuw.length ? " (nieuw: " + nieuw.join(", ") + ")" : ""));
  } finally {
    lock.releaseLock();
  }
}


// ============================================================
// HULPFUNCTIES
// ============================================================
function getDataSheet_() {
  const ss = SpreadsheetApp.getActiveSpreadsheet();
  return ss.getSheetByName(SHEET_NAME) || ss.insertSheet(SHEET_NAME, 0);
}
