/*
Zet een expliciete watchdog timer met een gedefinieerde tijd

Gebruik:

#include <CPU_load.h>

void setup (
  Watchdog_setup () ;      // default 10 seconden
//      of
  Watchdog_setup ( 20 ) ;  // als je een andere tijd wilt dan 10 seconden

//overal waar mogelijk lange loops zijn, (die bewust zijn aangebracht, zoals main loop)
void loop (
  Watchdog_loop () ;

Versie 0.1,  29-11-2026
  - original relase
*/


#include <esp_task_wdt.h>


// **************************************************************************
// gebruik millis() ipv delay()
// gebruik geen String maar char array's
// in while lus altijd iets vertragen: yield() of evt delay(10)
// controleer de heap:   Serial.println ( ESP.getFreeHeap() ) ;.
// **************************************************************************
void Watchdog_setup ( int WDT_Timwout = 10  ) {
  int WDT_Timeout = 10 ;
  esp_task_wdt_config_t wdt_config = {
      .timeout_ms     = WDT_Timeout * 1000, // 10 seconden (nu in milliseconden!)
      .idle_core_mask = (1 << 0),           // Bewaak core 0 (of gebruik (1 << 0) | (1 << 1) voor beide cores)
      .trigger_panic  = true                // Reboot de ESP32 bij vastlopen
  };

  esp_task_wdt_deinit();           // Schakel eventuele standaard WDT eerst netjes uit
  esp_task_wdt_init(&wdt_config);  // Initialiseer met de nieuwe instellingen
  esp_task_wdt_add(NULL);          // Voeg de huidige loop-taak toe
  // esp_task_wdt_reset() ;  // in MAIN LOOP, reset watchdogtimer on a regular base
  Serial.printf ( "Watchdog Timer set at %d seconds\n", WDT_Timeout ) ;
  // *****************************************************
}

// **************************************************************************
// **************************************************************************
void Watchdog_loop () {
  esp_task_wdt_reset() ;
}
