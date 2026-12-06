

#include <WebServer.h>
#include <ESPmDNS.h>

WebServer server(80); // Start webserver op poort 80


#include <time.h>
#include <Preferences.h>

Preferences prefs;

// De mogelijke acties in het schema
enum SchemaActie {
  ACTIE_NIETS = 0,
  ACTIE_LADEN = 1,
  ACTIE_ONTLADEN = 2,
  ACTIE_AUTO = 3
};

struct SchemaRegel {
  int uur;        // 0 - 23
  int minuut;     // 0 - 59
  int actie;      // 0=Niets, 1=Laden, 2=Ontladen, 3=Zelfconsumptie
  int vermogen;   // Watt (altijd positief invullen, de code maakt er - of + van)
};

SchemaRegel schema [6] ; // 6 regels
int laatstUitgevoerdeMinuut = -1; // Voorkomt dat een regel 60x in dezelfde minuut start


// **************************************************************************
// Comment in html:    <!--   this text is commented    -->
// **************************************************************************



// De hoofdpagina (HTML + kleine JavaScript voor live status en knoppen)
/*
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Marstek Control</title>
  <style>
    body { font-family: Arial, sans-serif; max-width: 420px; margin: 20px auto; padding: 10px; background: #1e1e1e; color: #eee; }
    .card { background: #2d2d2d; padding: 15px; border-radius: 8px; margin-bottom: 15px; }
    h2 { margin-top: 0; font-size: 1.2em; color: #4caf50; }
    .row { display: flex; justify-content: space-between; margin: 8px 0; font-size: 1.1em; }
    button { background: #4caf50; color: white; border: none; padding: 10px 14px; border-radius: 5px; cursor: pointer; font-size: 1em; margin: 4px 2px; }
    button:hover { background: #45a049; }
    input { width: 80px; padding: 8px; border-radius: 4px; border: 1px solid #555; background: #1e1e1e; color: #fff; font-size: 1em; }
    #msg { color: #ffeb3b; margin-top: 10px; min-height: 20px; font-size: 0.95em; }
  </style>
</head>
<body>
  <div class="card">
    <h2>Marstek Status</h2>
    <div class="row"><span>Batterij (SOC):</span><strong id="soc">-- %</strong></div>
    <div class="row"><span>Ongrid Power:</span><strong id="ongrid">-- W</strong></div>
    <div class="row"><span>Offgrid Power:</span><strong id="offgrid">-- W</strong></div>
    <div class="row"><span>ESP Uptime:</span><strong id="uptime">-- s</strong></div>
  </div>

  <div class="card">
    <h2>Commando's</h2>
    <button onclick="stuurCmd('/cmd?actie=status')">Get Status</button>
    <button onclick="stuurCmd('/cmd?actie=mode')">Get Mode</button>
    <button onclick="stuurCmd('/cmd?actie=auto')">Set Auto</button>
  </div>

  <div class="card">
    <h2>Passive Load</h2>
    Power (W): <input type="number" id="pwr" value="-300"> 
    Duur (s): <input type="number" id="dur" value="60">
    <button onclick="stuurLoad()">Start Load</button>
  </div>

  <div id="msg"></div>

<script>
function updateStatus() {
  fetch('/status').then(r => r.json()).then(d => {
    document.getElementById('soc').innerText = d.SOC + ' %';
    document.getElementById('ongrid').innerText = d.Ongrid_Power + ' W';
    document.getElementById('offgrid').innerText = d.Offgrid_Power + ' W';
    document.getElementById('uptime').innerText = d.Uptime + ' s';
  }).catch(() => {});
}

function stuurCmd(url) {
  document.getElementById('msg').innerText = 'Bezig...';
  fetch(url).then(r => r.text()).then(t => {
    document.getElementById('msg').innerText = t;
    updateStatus();
  });
}

function stuurLoad() {
  let p = document.getElementById('pwr').value;
  let d = document.getElementById('dur').value;
  stuurCmd('/cmd?actie=load&power=' + p + '&duration=' + d);
}

Versie 0.3 30-11-2026

setInterval(updateStatus, 3000); // Ververs elke 3 seconden automatisch
updateStatus();
</script>
</body>
</html>
)rawliteral";
*/



const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Marstek Control</title>
  <style>
    * { box-sizing: border-box; }
    body { font-family: Arial, sans-serif; max-width: 480px; margin: 10px auto; padding: 8px; background: #1e1e1e; color: #eee; }
    .card { background: #2d2d2d; padding: 12px; border-radius: 8px; margin-bottom: 12px; }
    h2 { margin-top: 0; font-size: 1.15em; color: #4caf50; display: flex; justify-content: space-between; }
    .row { display: flex; justify-content: space-between; margin: 6px 0; font-size: 1em; }
    table { width: 100%; border-collapse: collapse; margin-top: 8px; table-layout: fixed; }
    th, td { padding: 5px 2px; text-align: left; border-bottom: 1px solid #444; font-size: 0.9em; }
    th:nth-child(1), td:nth-child(1) { width: 22px; }
    th:nth-child(2), td:nth-child(2) { width: 88px; }
    th:nth-child(4), td:nth-child(4) { width: 88px; text-align: left; }
    button { background: #4caf50; color: white; border: none; padding: 9px 12px; border-radius: 5px; cursor: pointer; font-size: 0.95em; margin-top: 8px; }
    button:hover { background: #45a049; }
    input, select { padding: 5px 4px; border-radius: 4px; border: 1px solid #555; background: #1e1e1e; color: #fff; font-size: 0.9em; width: 100%; }
<!--    input[type="number"] { text-align: right; } -->
    #msg { color: #ffeb3b; margin-top: 10px; min-height: 20px; font-weight: bold; font-size: 0.9em; }
  </style>
</head>
<body>
  <div class="card">
    <h2><span>Marstek Status (v0.4)</span><span id="klok" style="color:#aaa;font-size:0.85em;">--:--:--</span></h2>
    <div class="row"><span>Huidige Modus:</span><strong id="mode" style="color:#81c784;">--</strong></div>
    <div class="row"><span>Batterij (SOC):</span><strong id="soc">-- %</strong></div>
    <div class="row"><span>Ongrid Power:</span><strong id="ongrid">-- W</strong></div>
    <div class="row"><span>Offgrid Power:</span><strong id="offgrid">-- W</strong></div>
  </div>

  <div class="card">
    <h2>Dagschema (6 regels)</h2>
    <table>
      <tr><th>#</th><th>Start</th><th>Actie</th><th>Watt</th></tr>
      <tbody id="tabelBody"></tbody>
    </table>
    <button onclick="bewaarSchema()">Schema Opslaan</button>
    <div id="msg"></div>
  </div>

  <div class="card">
    <h2>Handmatige Commando's</h2>
    <button onclick="stuurCmd('/cmd?actie=status')">Get Status</button>
    <button onclick="stuurCmd('/cmd?actie=mode')">Get Mode</button>
    <button onclick="stuurCmd('/cmd?actie=auto')">Set Auto</button>
    <button onclick="stuurCmd('/cmd?actie=niets')">Set Niets</button>
  </div>

<script>
// Centrale functie voor gele terugmelding mét tijdstempel
function toonBericht(tekst) {
  let nu = new Date();
  let tijd = nu.toTimeString().split(' ')[0]; // Geeft HH:MM:SS
  document.getElementById('msg').innerText = `[${tijd}] ${tekst}`;
}

let tbody = document.getElementById('tabelBody');
for (let i = 0; i < 6; i++) {
  tbody.innerHTML += `<tr>
    <td>${i+1}</td>
    <td><input type="time" id="t${i}" value="00:00"></td>
    <td>
      <select id="a${i}">
        <option value="0">Niets doen</option>
        <option value="1">Laden</option>
        <option value="2">Ontladen</option>
        <option value="3">Zelfconsumptie</option>
      </select>
    </td>
    <td><input type="number" id="p${i}" value="0" min="0" max="2500"></td>
  </tr>`;
}

function updateStatus() {
  fetch('/status').then(r => r.json()).then(d => {
    document.getElementById('mode').innerText = d.Mode || '--';
    document.getElementById('soc').innerText = d.SOC + ' %';
    document.getElementById('ongrid').innerText = d.Ongrid_Power + ' W';
    document.getElementById('offgrid').innerText = d.Offgrid_Power + ' W';
    if (d.Time) document.getElementById('klok').innerText = d.Time;
  }).catch(() => {});
}

function laadSchema() {
  fetch('/get_schema').then(r => r.json()).then(lijst => {
    lijst.forEach((r, i) => {
      let hh = String(r.u).padStart(2, '0');
      let mm = String(r.m).padStart(2, '0');
      document.getElementById('t' + i).value = `${hh}:${mm}`;
      document.getElementById('a' + i).value = r.a;
      document.getElementById('p' + i).value = r.p;
    });
  });
}

function bewaarSchema() {
  let data = [];
  for (let i = 0; i < 6; i++) {
    let tijd = document.getElementById('t' + i).value.split(':');
    data.push({
      u: parseInt(tijd[0] || 0),
      m: parseInt(tijd[1] || 0),
      a: parseInt(document.getElementById('a' + i).value),
      p: parseInt(document.getElementById('p' + i).value || 0)
    });
  }
  toonBericht('Schema opslaan...');
  fetch('/save_schema', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(data)
  }).then(r => r.text()).then(t => {
    toonBericht(t);
  });
}

function stuurCmd(url) {
  toonBericht('Commando uitvoeren...');
  fetch(url).then(r => r.text()).then(t => {
    toonBericht(t);
    updateStatus();
  });
}

setInterval(updateStatus, 3000);
updateStatus();
laadSchema();
</script>
</body>
</html>
)rawliteral";


// **************************************************************************
// Route 1: Stuur de webpagina naar de browser (opgeslagen in Flash/PROGMEM, kost 0 RAM!)
// **************************************************************************
void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}


// **************************************************************************
// Vervang je oude handleStatus() zodat hij ook de kloktijd meestuurt
// **************************************************************************
void handleStatus() {
// **************************************************************************
  char tijdStr [16] = "--:--:--" ;
  struct tm timeinfo;
  if ( getLocalTime ( &timeinfo, 5 ) ) {
    //Serial.println ( "New Time" ) ;
    strftime ( tijdStr, sizeof ( tijdStr ), "%H:%M:%S", &timeinfo ) ;
    //Serial.println ( tijdStr ) ;
  }

  //char json[128];
  //snprintf ( json, sizeof ( json ) ,
  //         "{\"SOC\":%d,\"Ongrid_Power\":%d,\"Offgrid_Power\":%d,\"Uptime\":%lu,\"Time\":\"%s\"}",
  //         currentData.SOC, currentData.Ongrid_Power, currentData.Offgrid_Power, millis() / 1000, tijdStr ) ;
  //server.send ( 200, "application/json", json ) ;

  char json[256 + 0];
  snprintf(json, sizeof(json),
           "{\"Mode\":\"%s\",\"SOC\":%d,\"Ongrid_Power\":%d,\"Offgrid_Power\":%d,\"Uptime\":%lu,\"Time\":\"%s\"}",
           currentData.Mode, currentData.SOC, currentData.Ongrid_Power, currentData.Offgrid_Power, millis() / 1000, tijdStr);
  server.send(200, "application/json", json);
}



// **************************************************************************
// Route 3: Verwerk de knoppen en het Load-formulier
// **************************************************************************
void handleCmd() {
  if (!server.hasArg("actie")) {
    server.send(400, "text/plain", "Geen actie opgegeven");
    return;
  }

  String actie = server.arg("actie");

  if (actie == "status") {
    Marstek_ES_GetStatus();
    server.send(200, "text/plain", "Status opgevraagd bij Marstek");
  } 
  else if (actie == "mode") {
    bool isAuto = Marstek_Check_ZelfConsumptie();
    server.send(200, "text/plain", isAuto ? "Huidige modus: Auto (Zelfconsumptie)" : "Huidige modus: Niet-Auto / Passive");
  } 
  else if (actie == "niets") {
    bool ok = Marstek_Set_NietsDoen ( 3600 ) ;
    server.send(200, "text/plain", ok ? "Succes: Marstek op Niets doen (0 W)" : "Fout bij instellen Niets doen");
  }

  else if (actie == "auto") {
    bool ok = Marstek_Set_ZelfConsumptie();
    server.send(200, "text/plain", ok ? "Succes: Modus op Auto gezet" : "Fout bij instellen Auto");
  } 
  else if (actie == "load") {
    int power = server.arg("power").toInt();
    int duration = server.arg("duration").toInt();
    if (duration <= 0) duration = 60; // Veilige fallback

    bool ok = Marstek_Set_Load(power, duration);
    char antwoord[96];
    snprintf(antwoord, sizeof(antwoord), ok ? "Load gestart: %d W voor %d sec" : "Fout bij starten Load", power, duration);
    server.send(200, "text/plain", antwoord);
  } 
  else {
    server.send(400, "text/plain", "Onbekende actie");
  }
}


// **************************************************************************
// Stuurt het opgeslagen schema naar de webpagina
// **************************************************************************
void handleGetSchema() {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (int i = 0; i < 6; i++) {
    JsonObject obj = arr.add<JsonObject>();
    obj["u"] = schema[i].uur;
    obj["m"] = schema[i].minuut;
    obj["a"] = schema[i].actie;
    obj["p"] = schema[i].vermogen;
  }
  char out [512];  
  serializeJson(doc, out, sizeof(out));
  server.send(200, "application/json", out);
}


// **************************************************************************
// **************************************************************************
void laadSchema() {
  prefs.begin("marstek_sched", true); // Alleen-lezen
  for (int i = 0; i < 6; i++) {
    char key[8];
    snprintf(key, sizeof(key), "r%d", i);
    // Lees de hele struct in één keer uit Flash (of zet standaardwaardes als hij nog leeg is)
    if (prefs.getBytesLength(key) == sizeof(SchemaRegel)) {
      prefs.getBytes(key, &schema[i], sizeof(SchemaRegel));
    } else {
      schema[i] = {0, 0, ACTIE_NIETS, 0};
    }
  }
  prefs.end();
}


// **************************************************************************
// **************************************************************************
void bewaarSchema() {
  prefs.begin("marstek_sched", false); // Schrijven
  for (int i = 0; i < 6; i++) {
    char key[8];
    snprintf(key, sizeof(key), "r%d", i);
    prefs.putBytes(key, &schema[i], sizeof(SchemaRegel));
  }
  prefs.end();
}


// **************************************************************************
// Ontvangt het ingevulde schema van de webpagina en slaat het op in Flash
// **************************************************************************
void handleSaveSchema() {
  if (!server.hasArg("plain")) {
    server.send(400, "text/plain", "Geen data ontvangen");
    return;
  }
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, server.arg("plain"));
  if (err) {
    server.send(400, "text/plain", "JSON fout");
    return;
  }

  for (int i = 0; i < 6; i++) {
    schema[i].uur      = doc[i]["u"] | 0;
    schema[i].minuut   = doc[i]["m"] | 0;
    schema[i].actie    = doc[i]["a"] | 0;
    schema[i].vermogen = doc[i]["p"] | 0;
  }
  bewaarSchema();
  server.send(200, "text/plain", "Schema opgeslagen in ESP32!");
}


// **************************************************************************
// **************************************************************************
int berekenDuurTotVolgendeRegel(int huidigeIndex, int huidigUur, int huidigeMinuut) {
  int nuInMinuten = huidigUur * 60 + huidigeMinuut;
  int kleinsteVerschil = 24 * 60; // Standaard maximaal 24 uur (1440 min)

  for (int i = 0; i < 6; i++) {
    if (i == huidigeIndex) continue;
    // Sla regels over die op 'Niets doen' (0) staan, tenzij alle regels op 0 staan
    if (schema[i].actie == ACTIE_NIETS) continue;

    int regelInMinuten = schema[i].uur * 60 + schema[i].minuut;
    int verschil = regelInMinuten - nuInMinuten;
    
    // Als de volgende regel morgen is (bijv. van 22:00 naar 02:00), tel er 24 uur bij op
    if (verschil <= 0) {
      verschil += 24 * 60;
    }
    if (verschil < kleinsteVerschil) {
      kleinsteVerschil = verschil;
    }
  }
  return kleinsteVerschil * 60; // Zet minuten om naar seconden
}


// **************************************************************************
// **************************************************************************
void controleerSchema() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 10)) return;

  if (timeinfo.tm_min == laatstUitgevoerdeMinuut) return;
  laatstUitgevoerdeMinuut = timeinfo.tm_min;

  for (int i = 0; i < 6; i++) {
    if (schema[i].uur == timeinfo.tm_hour && schema[i].minuut == timeinfo.tm_min) {
      
      // Bereken exact de seconden tot de volgende actieve regel in het schema
      int duurSec = berekenDuurTotVolgendeRegel(i, timeinfo.tm_hour, timeinfo.tm_min);
      Serial.printf("[Schema] Regel %d actief (%02d:%02d) voor %d sec\n", i + 1, schema[i].uur, schema[i].minuut, duurSec);

      if (schema[i].actie == ACTIE_NIETS) {
        Marstek_Set_NietsDoen(duurSec);
      }
      else if (schema[i].actie == ACTIE_AUTO) {
        Marstek_Set_ZelfConsumptie();
      } 
      else if (schema[i].actie == ACTIE_LADEN) {
        Marstek_Set_Load(-abs(schema[i].vermogen), duurSec);
      } 
      else if (schema[i].actie == ACTIE_ONTLADEN) {
        Marstek_Set_Load(abs(schema[i].vermogen), duurSec);
      }
    }
  }
}


// **************************************************************************
// Webserver + DNS ==> Marstek.local
// **************************************************************************
void Marstek_Webserver_setup () {

  // ************************************************
  // ************************************************
  if (MDNS.begin("marstek")) { // Hiermee wordt het adres: http://marstek.local
    MDNS.addService("http", "tcp", 80);
    Serial.println("mDNS gestart: http://marstek.local");
  } else {
    Serial.println("Fout bij starten mDNS");
  }

  // ************************************************
  // ************************************************
  server.on("/", handleRoot);
  server.on("/status", handleStatus);
  server.on("/cmd", handleCmd);
  server.begin();
  Serial.print("Webinterface gestart op: http://");
  Serial.println(WiFi.localIP());


  // ************************************************
  // ************************************************
  server.on("/get_schema", HTTP_GET, handleGetSchema);
  server.on("/save_schema", HTTP_POST, handleSaveSchema);

  // Nederlandse tijdzone (CET/CEST met automatische zomer- en wintertijd)
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "nl.pool.ntp.org");
  laadSchema();

}


// **************************************************************************
// **************************************************************************
void Marstek_Webserver_loop () {
  server.handleClient(); // Verwerk web-requests (kost vrijwel 0 CPU-tijd als er niemand kijkt)

  controleerSchema () ;
}

