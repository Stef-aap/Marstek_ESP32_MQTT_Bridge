

#include <WiFiUdp.h>
#include <ArduinoJson.h>



WiFiUDP udp ;
unsigned long        laatstePoll = 0 ;
const unsigned long pollInterval = 60000 ; // Elke 60 seconden (niet te snel! MAG WEL !!)

// Globale teller voor unieke JSON-RPC ID's
uint32_t globalRequestId = 1;

// *****************************************
// globals om de Marstek correct te besturen
// *****************************************
bool passiveActief             = false ;
bool wachtOpAutoBevestiging    = false ;
unsigned long passiveEindTijd  = 0 ;
unsigned long laatsteCheckTijd = 0 ;
int autoPogingen               = 0 ;
// *****************************************




// Energie data structuur
struct EnergyData {
  int SOC           = 0 ;
  int Ongrid_Power  = 0 ;
  int Offgrid_Power = 0 ;
  char Mode [15]    = "Onbekend" ;
  unsigned long lastUpdate = 0;
};

EnergyData currentData;
char udpBuffer [ 2048 ] ;
String p1Buffer = "";
unsigned long lastP1Request = 0;
const unsigned long P1_REQUEST_INTERVAL = 10000;  // Elke 10 seconden P1 data opvragen




// **************************************************************************
// Centrale functie: stuurt een JSON-verzoek en vult 'doc' met het bijbehorende antwoord
// **************************************************************************
bool stuurMarstekCommando(const char* method, const char* paramsJson, JsonDocument& doc, int maxPogingen = 3, int timeoutMs = 1000) {
  // 1. Maak oude achtergebleven pakketjes leeg
  while (udp.parsePacket()) { udp.flush(); }

  // 2. Genereer een uniek ID voor dit specifieke verzoek
  uint32_t verwachteId = globalRequestId++;

  // 3. Bouw de volledige JSON-payload
  char payload [256] ;
  snprintf(payload, sizeof(payload),
           "{\"id\":%lu,\"method\":\"%s\",\"params\":%s}",
           verwachteId, method, paramsJson);

  // 4. Verstuur en wacht op het antwoord met het juiste ID
  for ( int poging = 1 ; poging <= maxPogingen ; poging++ ) {
    udp.beginPacket ( Marstek_IP, Marstek_Port ) ;
    udp.print ( payload ) ;
    udp.endPacket() ;

    Serial.print   ( "Verzonden: " ) ;
    Serial.println ( payload ) ;

    unsigned long startWacht = millis();
    while (millis() - startWacht < timeoutMs) {
      //esp_task_wdt_reset();
      // reset watchdogtimer
      Watchdog_loop () ;

      int packetSize = udp.parsePacket();
      if (packetSize) {
        //char response [512] ;
        char response [1024] ;
        int len = udp.read(response, sizeof(response) - 1);
        //if (len > 0) response[len] = 0;
        if (len > 0) response[len] = '\0' ;

      Serial.print   ( "Response : " ) ;
      Serial.println ( response ) ;

        doc.clear();
        DeserializationError error = deserializeJson(doc, response);

        // Controleer of het geldige JSON is EN of het ID overeenkomt!
        if (!error && doc["id"] == verwachteId) {
          return true; // Succes! 'doc' bevat nu het juiste antwoord
        }
      }
      delay(10);
    }
  }
  
  Serial.printf("[Marstek] Fout: Geen geldig antwoord op %s (ID %lu)\n", method, verwachteId);
  return false;
}


// **************************************************************************
// Stuurt het commando om terug te gaan naar zelfconsumptie
// **************************************************************************
bool Marstek_Set_ZelfConsumptie() {
  JsonDocument doc;
  const char* params = "{\"id\":0,\"config\":{\"mode\":\"Auto\",\"auto_cfg\":{\"enable\":1}}}";

  Serial.println("Commando verzenden: Zet modus op Auto...");

  // Stuur via centrale functie (3 pogingen, max 1500 ms wachttijd)
  if (stuurMarstekCommando("ES.SetMode", params, doc, 3, 1500)) {
    
    // Controleer of de Marstek bevestigt dat de instelling is gelukt
    bool gelukt = doc["result"]["set_result"] | false;
    
    if (gelukt) {
      Serial.println("Succes: Marstek staat nu op Auto (Zelfconsumptie).");
      return true;
    } else {
      Serial.println("Waarschuwing: Marstek weigerde het commando (set_result = false).");
      return false;
    }
  }
  Serial.println("Fout: Geen bevestiging ontvangen op Set_ZelfConsumptie.");
  return false;
}

// **************************************************************************
/* Hier zie je de herhaling na een fout
=====  Test Marstek Communicatie  =====
Verzonden: { "id":11, "method":"ES.GetMode", "params":{"id":0} }
Response : {
	"id":	11,
	"src":	"VNSE3-0-009b08a5e4e1",
	"result":	{
		"id":	0,
		"mode":	"Manual",
		"ongrid_power":	448,
		"offgrid_power":	0,
		"bat_soc":	39
	}
}*/
// Mode =  Manual / Auto / AI
// **************************************************************************
void Marstek_Get_Mode () {
  JsonDocument doc;
  if ( stuurMarstekCommando ( "ES.GetMode", "{\"id\":0}", doc )) {
    const char* ontvangenMode = doc[ "result" ] [ "mode" ] | currentData.Mode ;
    strlcpy ( currentData.Mode, ontvangenMode, sizeof ( currentData.Mode ) ) ;
  }
}


// **************************************************************************
// **************************************************************************
bool Marstek_Check_ZelfConsumptie () {
  Marstek_Get_Mode () ;
  return ( strcasecmp ( currentData.Mode, "auto" ) == 0 ) ;
}


// **************************************************************************
// **************************************************************************
bool Marstek_ES_GetStatus () {
  JsonDocument doc ;

  if ( stuurMarstekCommando ( "ES.GetStatus", "{\"id\":0}", doc ) ) {
    
    // Controleer of bat_soc aanwezig is en lees de waardes veilig uit
    if (                doc[ "result" ] [ "bat_soc" ].is<int> () ) {
      currentData.SOC = doc[ "result" ] [ "bat_soc" ] ;
      //Serial.printf ( "Huidige SoC: %d%%\n", currentData.SOC ) ;
    } else {
      //Serial.println("SoC-veld niet gevonden in antwoord.");
    }

    // Gebruik '| currentData.Ongrid_Power' als fallback zodat de oude waarde behouden blijft als het veld even mist
    currentData.Ongrid_Power  = doc[ "result" ] [ "ongrid_power"  ] | currentData.Ongrid_Power  ;
    currentData.Offgrid_Power = doc[ "result" ] [ "offgrid_power" ] | currentData.Offgrid_Power ;

    return true ; 

  } else {
    // Serial.println ( "Geen geldig antwoord (timeout) van Marstek op ES.GetStatus." ) ;
    return false ;
  }
}



// **************************************************************************
// powerWatt: negatief = laden (bijv. -1500), positief = ontladen (bijv. 800)
// duurSeconden: hoe lang deze actie moet duren (daarna automatisch terug naar Auto)
// Voorbeeld gebruik in je code:
// Marstek_Set_Load (-2500, 7200); // 2 uur laden op vol vermogen (2500W)
// Marstek_Set_Load (800, 1800);   // 30 min ontladen met 800W
/*
Commando verzenden: Passive (-300 W voor 60 sec)...
Verzonden: {"id":5,"method":"ES.SetMode","params":{"id":0,"config":{"mode":"Passive","passive_cfg":{"power":-300,"cd_time":60}}}}
Verzonden: {"id":5,"method":"ES.SetMode","params":{"id":0,"config":{"mode":"Passive","passive_cfg":{"power":-300,"cd_time":60}}}}
Response : {
	"id":	5,
	"src":	"VNSE3-0-009b08a5e4e1",
	"result":	{
		"id":	0,
		"set_result":	true
	}
}
Succes: Passive gestart (-300 W voor 60 sec)
*/
// **************************************************************************
bool Marstek_Set_Load ( int powerWatt, int duurSeconden ) {
  JsonDocument doc;
  
  // Bouw alleen het 'params'-gedeelte op
  char params[160];
  snprintf(params, sizeof(params),
           "{\"id\":0,\"config\":{\"mode\":\"Passive\",\"passive_cfg\":{\"power\":%d,\"cd_time\":%d}}}",
           powerWatt, duurSeconden);

  Serial.printf("Commando verzenden: Passive (%d W voor %d sec)...\n", powerWatt, duurSeconden);

  // Stuur via de centrale functie (3 pogingen, max 1500 ms wachttijd)
  if (stuurMarstekCommando("ES.SetMode", params, doc, 3, 1500)) {
    
    // Controleer of de Marstek bevestigt dat het instellen is gelukt
    bool gelukt = doc["result"]["set_result"] | false;

    if (gelukt) {
      // Start de afteltimer pas NU het commando zeker is aangekomen!
      passiveActief = true;
      wachtOpAutoBevestiging = false;
      autoPogingen = 0;
      passiveEindTijd = millis() + ((unsigned long)duurSeconden * 1000UL) + 2000UL;
      Serial.printf("Succes: Passive gestart (%d W voor %d sec)\n", powerWatt, duurSeconden);
      return true;
    } else {
      Serial.println("Waarschuwing: Marstek weigerde het Passive commando (set_result = false).");
      return false;
    }
  }

  Serial.println("Fout: Geen bevestiging ontvangen op Marstek_Set_Load.");
  return false;
}

// **************************************************************************
/*

1. Wat betekent "Niets doen" voor de Marstek?

In de Marstek Open API (ES.SetMode) is er geen aparte "Standby/Uit"-modus naast Auto, AI, Manual en Passive.
• Wanneer een Passive-periode afloopt (of als je een Passive commando met 0 Watt stuurt, of schakelt naar Manual zonder actief tijdslot), doet de batterij niets (0 W laden/ontladen).
• De meest directe manier om de batterij actief stil te zetten is Passive met 0 Watt sturen: Marstek_Set_Load(0, duurSeconden).
Hier is het Marstek_Set_NietsDoen(int duurSeconden) commando:
*/
// **************************************************************************
bool Marstek_Set_NietsDoen(int duurSeconden = 3600) {
  Serial.printf("Commando verzenden: Niets doen (0 W voor %d sec)...\n", duurSeconden);
  // 0 Watt in Passive mode zet de omvormer effectief in ruststand
  return Marstek_Set_Load(0, duurSeconden);
}




// **************************************************************************
// **************************************************************************
void Marstek_setup () {
  // Luister op poort Marstek_Port voor het antwoord van de Marstek
  udp.begin ( Marstek_Port ) ;
  Serial.printf ( "UDP started with Marstek on port %d\n", Marstek_Port ) ;
}

// **************************************************************************
// **************************************************************************
bool Do_Marstek_Once = false ;
void Marstek_loop () {
  // ***************************
  // Eenmalig de staus opvragen
  // ***************************
  if ( ! Do_Marstek_Once ) {
    Marstek_Get_Mode () ;
    Do_Marstek_Once = true ;
  }

  // STAP 1: Is de ingestelde Passive-tijd afgelopen?
  if (passiveActief && (long)(millis() - passiveEindTijd) >= 0) {
    passiveActief = false;
    wachtOpAutoBevestiging = true;
    autoPogingen = 0;
    laatsteCheckTijd = 0; // Zorgt dat hij direct uitvoert
  }

  // STAP 2: Zet op Auto en controleer elke 5 seconden of het gelukt is
  if (wachtOpAutoBevestiging && (millis() - laatsteCheckTijd >= 5000)) {
    laatsteCheckTijd = millis();
    autoPogingen++;

    //stuurAutoCommando();
    Marstek_Set_ZelfConsumptie () ;
    delay(400); // Geef de Marstek heel even tijd om te schakelen

    if ( Marstek_Check_ZelfConsumptie () ) {
      Serial.println("SUCCES: Marstek staat bevestigd weer in zelfconsumptie (Auto)!");
      wachtOpAutoBevestiging = false;
    } else {
      Serial.printf("Nog niet bevestigd (poging %d/10), probeer over 5 sec opnieuw...\n", autoPogingen);
      if (autoPogingen >= 10) {
        Serial.println("FOUT: Na 10 pogingen geen bevestiging van Auto-modus.");
        wachtOpAutoBevestiging = false;
      }
    }
  }
}