
Programma dat een brug vormt tussen een Marstek accu (Venus E0.3) en MQTT.
Het programma is gecshreven in Arduino-C en getest op een ESP32 en ESP32-C3.
Omdat ik gebruik maak van een eigen Home Automation systeem zijn de bestaande oplossingen die meestal via Home Assistant werken niet geschikt. Met deze interface kun je een Marstek accu eenvoudig met ieder EMS uitlezen en aansturen.

Het programma heeft de volgende functionaliteiten:
- Communiceert met de Marstek over wifi / udp
- Communiceert met de buitenwereld via MQTT
- Zend iedere 30 seconden de accu-status via MQTT
- Webinterface, waarin de status wordt getoond
- Dagprogramma kan In de webinterface worden opgegeven (gaat wat gemakkelijker dan in de Marstek app)

## Webinterface

![WebInterface](Pasted_image_20261130232812.png)




## MQTT Command's

Marstek/Get_Status
Marstek/Get_Mode
Marstek/Load
- { "Power":-300, "Duration":60 }       # negatef = ontladen
Marstek/Set_Auto

![MQTT Status](Pasted_image_20261129230728.png)


## Gebruik
Programma wordt gecompileerd in Arduino.
Het bestand Wifi_Settings.h bevat alle secrets, je kunt ze natuurlijk ook rechtstreeks in het hoofdprogramma invullen.

![Secrets](Pasted_image_20261206231413.png)

## Contact
Mocht je vragen en/of opmerkingen hebben, dan hoor ik dat graag
Stef.Mientki@gmail.com
![email](Pasted_image_20261206225628.png)

