/*  Berekent op een aantal manieren de belasting van de CPU(s)




 * Versie 0.1, 29-11-2026
 *
 *
*/



// **************************************************************************
// Voor het meten van de CPU belasting
// **************************************************************************
#ifndef CONFIG_IDF_TARGET_ESP32C3
#include <esp_freertos_hooks.h>

// Tellers voor de idle-tijd per core (volatile omdat ze vanuit systeemtaken worden aangepast)
volatile uint32_t idleCountCore0 = 0;
volatile uint32_t idleCountCore1 = 0;

// Kalibratiewaarde: aantal idle-loops per seconde bij 0% belasting (bij 240 MHz)
// Dit kun je eventueel bijstellen op basis van de ruwe output in de Serial Monitor
//const uint32_t MAX_IDLE_COUNTS_PER_SEC = 1850000;
const float MAX_IDLE_COUNTS_PER_SEC = 1000.0 ;

// Deze functies draaien alleen als de betreffende core niets te doen heeft
bool idleHookCore0 ( void ) {
  idleCountCore0++ ;
  return true ;
}

bool idleHookCore1 ( void ) {
  idleCountCore1++ ;
  return true ;
}
#endif


// **************************************************************************
// CPU belasting meten per core
// Koppel de idle-tellers aan Core 0 en Core 1
// **************************************************************************
void CPU_load_setup () {
  #ifndef CONFIG_IDF_TARGET_ESP32C3
    esp_register_freertos_idle_hook_for_cpu ( idleHookCore0, 0 ) ;
    esp_register_freertos_idle_hook_for_cpu ( idleHookCore1, 1 ) ;
  #endif
} 


// **************************************************************************
// Bereken en print elke Number_Of_Seconds de CPU-belasting
// **************************************************************************
void CPU_load_loop ( int Number_Of_Seconds = 2 ) {
  #ifndef CONFIG_IDF_TARGET_ESP32C3
    static unsigned long lastCpuCheck = 0 ;
    if ( millis() - lastCpuCheck >= ( 1000 * Number_Of_Seconds ) ) {    //2000 ) {
      // Haal de tellers op en zet ze direct weer op 0
      uint32_t c0 = idleCountCore0 ;
      uint32_t c1 = idleCountCore1 ;
      idleCountCore0 = 0 ;
      idleCountCore1 = 0 ;

      // Deel door Number_Of_Seconds
      float idlePerSec0 = c0 / Number_Of_Seconds ; //2.0 ;
      float idlePerSec1 = c1 / Number_Of_Seconds ; //2.0 ;

      // Bereken belasting in procenten (begrensd tussen 0% en 100%)
      float loadCore0 = 100.0 - ( ( idlePerSec0 / MAX_IDLE_COUNTS_PER_SEC ) * 100.0 ) ;
      float loadCore1 = 100.0 - ( ( idlePerSec1 / MAX_IDLE_COUNTS_PER_SEC ) * 100.0 ) ;
      
      loadCore0 = constrain ( loadCore0, 0.0, 100.0 ) ;
      loadCore1 = constrain ( loadCore1, 0.0, 100.0 ) ;

      Serial.printf ( "CPU Load -> Core 0 (WiFi): %.1f%% | Core 1 (Loop): %.1f%% | Vrij RAM: %u bytes\n", 
                    loadCore0, loadCore1, ESP.getFreeHeap() ) ;

      lastCpuCheck = millis() ;
    }
    #endif
} 


// *****************************
// Voor Loop belasting
// *****************************
unsigned long loopStart   = 0 ;
unsigned long maxLoopTime = 0 ;
unsigned long loopCount   = 0 ;
unsigned long lastReport  = 0 ;

// **************************************************************************
// Bereken en print elke Number_Of_Seconds loopcount en de maximale loopduur
// Gebruik: roep in de mainloop: CPU_load_loop2 
/*
ESP32

CPU Load -> Core 0 (WiFi): 0.0% | Core 1 (Loop): 0.3% | Vrij RAM: 213192 bytes
MQTT: {"SOC":14,"Ongrid_Power":530,"Offgrid_Power":0,"Uptime":183}
Loops/sec: 923 | Max loop tijd: 374 ms | Vrij RAM: 213192 bytes
CPU Load -> Core 0 (WiFi): 0.0% | Core 1 (Loop): 0.1% | Vrij RAM: 213192 bytes
CPU Load -> Core 0 (WiFi): 0.0% | Core 1 (Loop): 0.3% | Vrij RAM: 213192 bytes
CPU Load -> Core 0 (WiFi): 0.0% | Core 1 (Loop): 0.3% | Vrij RAM: 213188 bytes
Loops/sec: 997 | Max loop tijd: 6053 us | Vrij RAM: 213188 bytes
CPU Load -> Core 0 (WiFi): 0.0% | Core 1 (Loop): 0.0% | Vrij RAM: 213188 bytes
CPU Load -> Core 0 (WiFi): 0.0% | Core 1 (Loop): 0.3% | Vrij RAM: 213196 bytes


ESP32-C3
ZelfConsumptie
Loops/sec: 949 | Max loop tijd: 213 ms | Vrij RAM: 188924 bytes
Loops/sec: 994 | Max loop tijd: 10 ms | Vrij RAM: 188868 bytes
Loops/sec: 991 | Max loop tijd: 9139 us | Vrij RAM: 188920 bytes
*/
// **************************************************************************
void CPU_load_loop2 ( int Number_Of_Seconds = 5 ) {
  unsigned long loopDuration = micros() - loopStart ;
  if ( loopDuration > maxLoopTime ) {
    maxLoopTime = loopDuration ;
  }
  loopCount++ ;

  // Print elke Number_Of_Seconds een statusrapport
  if ( millis() - lastReport >= ( 1000 * Number_Of_Seconds ) ) {
    if ( maxLoopTime > 10000000 ) {
      Serial.printf ( "Loops/sec: %lu | Max loop tijd: %lu s | Vrij RAM: %u bytes\n", 
                      loopCount / Number_Of_Seconds, maxLoopTime / 1000000, ESP.getFreeHeap() ) ;

    } else if ( maxLoopTime > 10000 ) {
      Serial.printf ( "Loops/sec: %lu | Max loop tijd: %lu ms | Vrij RAM: %u bytes\n", 
                      loopCount / Number_Of_Seconds, maxLoopTime / 1000, ESP.getFreeHeap() ) ;

    } else {
      Serial.printf ( "Loops/sec: %lu | Max loop tijd: %lu us | Vrij RAM: %u bytes\n", 
                      loopCount / Number_Of_Seconds, maxLoopTime, ESP.getFreeHeap() ) ;
    }

    loopCount   = 0 ;
    maxLoopTime = 0 ;
    lastReport  = millis() ;
  }
  loopStart = micros () ;
} 

