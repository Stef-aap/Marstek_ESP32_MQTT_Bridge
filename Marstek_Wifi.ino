/*
 
 * Benodigde libraries:

Commando's:
- bool Marstek_ES_GetStatus         ()
- bool Marstek_Check_ZelfConsumptie ()
- bool Marstek_Set_ZelfConsumptie   ()
- bool Marstek_Set_Load             ( int powerWatt, int duurSeconden )

ToDo:
  - MQTT load commando uitbreiden met JSON Power en Duur


Versie 0.4 30-11-2026
  - 6 programma regels toegeveoegd

Using library WiFi at version 3.3.12 in folder: /home/stef/.arduino15/packages/esp32/hardware/esp32/3.3.12/libraries/WiFi 
Using library Networking at version 3.3.12 in folder: /home/stef/.arduino15/packages/esp32/hardware/esp32/3.3.12/libraries/Network 
Using library _Prive in folder: /home/stef/NC_Data/Data/Data_Python_25/ESP8266/scripts_C/Arduino/libraries/_Prive (legacy)
Using library ArduinoJson at version 7.4.3 in folder: /home/stef/NC_Data/Data/Data_Python_25/ESP8266/scripts_C/Arduino/libraries/ArduinoJson 
Using library PubSubClient at version 2.8 in folder: /home/stef/NC_Data/Data/Data_Python_25/ESP8266/scripts_C/Arduino/libraries/PubSubClient 
Using library WebServer at version 3.3.12 in folder: /home/stef/.arduino15/packages/esp32/hardware/esp32/3.3.12/libraries/WebServer 
Using library FS at version 3.3.12 in folder: /home/stef/.arduino15/packages/esp32/hardware/esp32/3.3.12/libraries/FS 
Using library ESPmDNS at version 3.3.12 in folder: /home/stef/.arduino15/packages/esp32/hardware/esp32/3.3.12/libraries/ESPmDNS 
Using library Preferences at version 3.3.12 in folder: /home/stef/.arduino15/packages/esp32/hardware/esp32/3.3.12/libraries/Preferences 
Using library Hash at version 3.3.12 in folder: /home/stef/.arduino15/packages/esp32/hardware/esp32/3.3.12/libraries/Hash 
/home/stef/.arduino15/packages/esp32/tools/esp-rv32/2601/bin/riscv32-esp-elf-size -A /home/stef/.var/app/cc.arduino.IDE2/cache/arduino/sketches/20BB509753A8E3296575E149B3645F76/Marstek_Wifi.ino.elf
Sketch uses 1094983 bytes (83%) of program storage space. Maximum is 1310720 bytes.
Global variables use 40252 bytes (12%) of dynamic memory, 
leaving 287428 bytes for local variables. Maximum is 327680 bytes.



//Versie 0.3 30-11-2026
  - Source gesplitst
    - CPU_load.h
    - Watchdog.h
    - Marstek.h
    - Marstek_MQTT.h
  - Commando Load voorzien van parameters Marstek/Load/  { "Power":-300, "Duration":60 }


//Versie 0.2 29-11-2026
  - sommige commando's doen het beter dan andere, 
  - nu één structuur gemaakt
  - Het schijnt dat De Marstek niet op alle vragen even snel antwoord
    - BELANGRIJK: misschien is dit alleen waar als je het niet goed doet !!!
    - Nu zie ik dat probleem helemaal niet meer
  - CPU load toegevoegd
  - tested on ESP32 en ESP32-C3

//Versie 0.1, 28-11-2026
  - original release
*/
#define Title_Version "Marstek Controller with ESP32,  v.03"
//#define CPU_load


#ifdef CPU_load
  #include <CPU_load.h>
#endif 

#include <Watchdog.h>

// **************************************************************
// WiFi instellingen
// **************************************************************
#include <WiFi.h>
#include <Wifi_Settings.h>
const char* ssid     = __SECRET_Wifi_Name ;
const char* password = __SECRET_Wifi_PWD  ;

// **************************************************************
// Marstek-gegevens
// **************************************************************
const char* Marstek_IP    = __SECRET_Marstek_IP   ;
const int   Marstek_Port  = __SECRET_Marstek_Port ;
#include <Marstek.h>

// **************************************************************
// MQTT instellingen
// **************************************************************
const char* mqtt_server           = __SECRET_Broker_IP   ;  
const int   mqtt_port             = __SECRET_Broker_Port ;
const char* mqtt_user             = ""                   ;  // Optioneel
const char* mqtt_password         = ""                   ;  // Optioneel

const char* mqtt_client_id        = "Marstek_Control";

// MQTT Publishing topics
const char* mqtt_topic_status     = "Marstek/status"     ;  // Publish: status updates

// MQTT Subscribing topics
const char* MQTT_Topic_Get_Status = "Marstek/Get_Status" ;  //  Get Battery Status
const char* MQTT_Topic_Get_Mode   = "Marstek/Get_Mode"   ;  //  Get Mode (test ZelfConsumptie)
const char* MQTT_Topic_Load       = "Marstek/Load"       ;  //  Geef Laad(-) / Ontlaad(+) commando {"Power":-300,"Duration":60}
const char* MQTT_Topic_Set_Auto   = "Marstek/Set_Auto"   ;  //  Zet zelfconsumptie mode
const char* MQTT_Topic_Test       = "Marstek/Test"       ;  //  Om diverse zaken te testen

#include <Marstek_MQTT.h>

// **************************************************************
// **************************************************************
#include <Marstek_Webserver.h>

// **************************************************************************
// Main SETUP
// **************************************************************************
void setup () {

  Serial.begin ( 115200 ) ;
  delay        ( 1000   ) ;

  // *****************************************************
  // CPU belasting meten per core
  // *****************************************************
  #ifdef CPU_load
    CPU_load_setup () ;
  #endif
  Watchdog_setup ( 10 ) ; //Setup Watchdog timer op 10 seconden

  // *****************************************************
  // just print some info
  // *****************************************************
  Serial.println ( "\n===========================================" ) ;
  Serial.println ( Title_Version ) ;
  #if CONFIG_IDF_TARGET_ESP32C3
    Serial.println ( "Board: ESP32-C3" ) ;
  #elif CONFIG_IDF_TARGET_ESP32S2
    Serial.println ( "Board: ESP32-S2" ) ;
  #elif CONFIG_IDF_TARGET_ESP32S3
    Serial.println ( "Board: ESP32-S3" ) ;
  #else
    Serial.println ( "Board: ESP32 (classic)" ) ;
  #endif
  Serial.println ( "===========================================" ) ;

  // *****************************************************
  // Setup WiFi
  // *****************************************************
  WiFi.mode  ( WIFI_STA ) ;
  WiFi.begin ( ssid, password ) ;
  Serial.print ( "Verbinden met WiFi" ) ;
  while ( WiFi.status() != WL_CONNECTED ) {
    delay ( 500 ) ;
    Serial.print ( "." ) ;
  }
  Serial.println ( "\nWiFi verbonden!" ) ;
  Serial.print   ( "IP adres: " ) ;
  Serial.println ( WiFi.localIP() ) ;
  Serial.print   ( "MAC adres: " ) ;
  Serial.println ( WiFi.macAddress() ) ;

  // *****************************************************
  // Setup MQTT
  // *****************************************************
  mqtt.setServer     ( mqtt_server, mqtt_port ) ;
  mqtt.setCallback   ( mqttCallback ) ;
  mqtt.setBufferSize ( 512 ) ;
  Serial.println ( "===========================================" ) ;
  Serial.println ( "MQTT Topics:" ) ;
  Serial.println ( "  Publish:   " + String(mqtt_topic_status) + " (status updates)" ) ;
  Serial.println ( "===========================================" ) ;

  // *****************************************************
  // *****************************************************
  Marstek_setup () ;

  Marstek_Webserver_setup () ;
}

// **************************************************************************
// Main LOOP
// **************************************************************************
void loop() {

  // *******************************************
  // reset watchdogtimer
  // *******************************************
  Watchdog_loop () ;
  
  // *******************************************
  // handle MQTT, Publiceer status elke 30 seconden
  // *******************************************
  // MQTT verbinding onderhouden
  if ( ! mqtt.connected() ) { reconnectMQTT(); }
  mqtt.loop () ;


  // ONDERSTAANDE LOOPS SAMENVOEGEN ????

  // *******************************************
  // handle Marstek communication
  // *******************************************
  Marstek_loop () ;
  if (millis() - laatstePoll >= pollInterval || laatstePoll == 0) {
    laatstePoll = millis();
    Marstek_ES_GetStatus () ;
  }

  // *******************************************
  // *******************************************
  static unsigned long lastPublish = millis() ;
  if ( millis() - lastPublish > 30000 ) {
    MQTT_Publish_Status () ;
    lastPublish = millis () ;
  }




  // *******************************************
  // *******************************************
  Marstek_Webserver_loop () ;

  // *******************************************
  // Meet en display de load van de CPU(s)
  // *******************************************
  #ifdef CPU_load
    CPU_load_loop  ( 2 ) ;  // default iedere 2 seconden
    CPU_load_loop2 ( 5 ) ;  // default iedere 5 seconden
  #endif
}


