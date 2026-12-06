

#include <ArduinoJson.h>
#include <PubSubClient.h>

// MQTT
WiFiClient espClient;
PubSubClient mqtt ( espClient ) ;


// **************************************************************************
// Publiceer status via MQTT
// **************************************************************************
void MQTT_Publish_Status () {
  if ( !mqtt.connected () ) return ;
  
  DynamicJsonDocument doc ( 512 ) ;

  doc [ "SOC"           ] = currentData.SOC ;
  doc [ "Ongrid_Power"  ] = currentData.Ongrid_Power  ;
  doc [ "Offgrid_Power" ] = currentData.Offgrid_Power ;
  doc [ "Uptime"        ] = millis() / 1000 ;
  
  String Output ;
  serializeJson  ( doc, Output ) ;
  mqtt.publish   ( mqtt_topic_status, Output.c_str() ) ;
  Serial.print   ( "MQTT: " ) ;
  Serial.println ( Output ) ;
}


// **************************************************************************
// Verbind met MQTT broker
// **************************************************************************
void reconnectMQTT() {
  static unsigned long lastAttempt = 0;
  
  // Probeer niet te vaak
  if (millis() - lastAttempt < 5000) {
    return;
  }
  lastAttempt = millis();
  
  Serial.print("[MQTT] Verbinden met broker...");
  
  if (mqtt.connect(mqtt_client_id, mqtt_user, mqtt_password)) {
    Serial.println(" verbonden!");
    
    // Subscribe op topics
    mqtt.subscribe ( MQTT_Topic_Get_Status ) ;
    mqtt.subscribe ( MQTT_Topic_Get_Mode   ) ;
    mqtt.subscribe ( MQTT_Topic_Load       ) ;
    mqtt.subscribe ( MQTT_Topic_Set_Auto   ) ;
    mqtt.subscribe ( MQTT_Topic_Test       ) ;

    // Publiceer status
    MQTT_Publish_Status () ;
  } else {
    Serial.printf(" mislukt, rc=%d\n", mqtt.state());
  }
}

// **************************************************************************
// MQTT callback
// **************************************************************************
bool Get_Status = true ;
void mqttCallback ( char* topic, byte* payload, unsigned int length ) {
  /*String message;
  for ( unsigned int i = 0; i < length; i++ ) {
    message += (char)payload[i] ;
  }
  
  Serial.printf ( "\n[MQTT] %s = %s\n", topic, message.c_str() ) ;
  */

  char msg[128];
  unsigned int len = (length < sizeof(msg) - 1) ? length : sizeof(msg) - 1;
  memcpy(msg, payload, len);
  msg[len] = '\0';

  Serial.printf ( "\n[MQTT] %s = %s\n", topic, msg ) ;




  if ( strcmp ( topic, MQTT_Topic_Get_Status ) == 0 ) {
    bool Result = Marstek_ES_GetStatus () ;
  }

  else if ( strcmp ( topic, MQTT_Topic_Get_Mode ) == 0 ) {
    bool Result = Marstek_Check_ZelfConsumptie () ;
    Serial.println ( Result ? "ZelfConsumptie" : "Standby" ) ;
  }

  //else if ( strcmp ( topic, MQTT_Topic_Load ) == 0 ) {
  //  bool Result = Marstek_Set_Load (  -300, 60 ) ;  // powerWatt ( negatief = laden ), duurSeconden
  //}


  else if ( strcmp ( topic, MQTT_Topic_Load ) == 0 ) {
    JsonDocument doc ;
    DeserializationError error = deserializeJson ( doc, payload, length ) ;

    if ( !error && doc["Power"].is<int>() && doc["Duration"].is<int>() ) {
      int PowerWatt    = doc [ "Power"    ] ;
      int DuurSeconden = doc [ "Duration" ] ;

      bool Result = Marstek_Set_Load ( PowerWatt, DuurSeconden );
    } else {
      Serial.println ( "[MQTT] Ongeldige JSON voor Load. Verwacht bijv: {\"Power\":-300,\"Duration\":60}" );
    }
  }




  else if ( strcmp ( topic, MQTT_Topic_Set_Auto ) == 0 ) {
    bool Result = Marstek_Set_ZelfConsumptie () ;
  }


  else if ( strcmp ( topic, MQTT_Topic_Test ) == 0 ) {
    Serial.println ( "=====  Test Marstek Communicatie  =====" ) ;  
    if ( Get_Status ) {
      Serial.println ( "EEEEEEEEEEEE" ) ;  
      Marstek_ES_GetStatus () ;
    }
    else {
      bool Result = Marstek_Check_ZelfConsumptie () ;
      Serial.println ( Result ? "ZelfConsumptie" : "Standby" ) ;
    } 
    //Get_Status = ! Get_Status ;
  }
}

