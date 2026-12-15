# CAN Smart Cooling 4.0 — Dual Node

Projet ENSAM Casablanca | Bus de Terrain et RSF | 2026–2027

Deux firmwares Arduino Uno distincts : TX (acquisition BMP180 par I²C, codage de la charge utile CAN) et RX (décodage, commande, diagnostic). Le transport automatique prévu est UART 9600 via SoftwareSerial, **pas** le bus CAN physique. Pour le site Wokwi, chaque carte s'exécute dans un projet séparé et la transmission entre les onglets est manuelle. Wokwi web ne fait tourner que le premier MCU d'un circuit : https://docs.wokwi.com/faq#how-do-i-use-multiple-microcontrollers-in-a-single-project

## Démarrage dans Wokwi (aucune installation)

1. Ouvrir https://wokwi.com/projects/new/arduino-uno dans deux onglets.
2. Onglet TX : remplacer le contenu de sketch.ino et diagram.json par les fichiers dans `TX_Wokwi/`. Dans Library Manager ajouter **Adafruit BMP085 Library** (ou copier libraries.txt si disponible). Enregistrer sous `CAN Smart Cooling – TX` et lancer.
3. Onglet RX : remplacer sketch.ino et diagram.json par les fichiers dans `RX_Wokwi/`. SoftwareSerial est incluse dans le cœur Arduino AVR. Enregistrer sous `CAN Smart Cooling – RX` et lancer.
4. Dans TX, cliquer sur le BMP180 pour modifier la température. Copier uniquement le texte à partir de HOLD (ex. `HOLD 100 3 FA 00 01`) et le coller dans le champ d'entrée du moniteur série de RX. Valider avec Entrée. RX rejoue cette trame chaque seconde jusqu'à une autre commande ou STOP. Le journal identifie explicitement MANUAL-HOLD et REPLAY.
5. `FRAME 100 3 FA 00 01` injecte une seule trame, sans répétition. `STOP` arrête le rejeu : attendre plus de 3 secondes de simulation pour CAN_TIMEOUT. Une trame invalide réémise produit SENSOR_FAULT, pas une perte de trames. Le bouton de perte dans TX suspend l'émission mais ne coupe pas automatiquement le rejeu sur RX : envoyer STOP sur RX.

## Scénarios (commandes dans RX)

| Commande | Température | Résultat attendu |
|---|---:|---|
| HOLD 100 3 FA 00 01 | 25,0 | NORMAL / OFF |
| HOLD 100 3 4A 01 01 | 33,0 | COOLING / ON |
| HOLD 100 3 27 01 01 | 29,5 | COOLING / ON (après 33 °C) |
| HOLD 100 3 18 01 01 | 28,0 | NORMAL / OFF |
| HOLD 100 3 C4 01 01 | 45,2 | OVERHEAT / ON |
| HOLD 100 3 00 00 00 | invalide | SENSOR_FAULT / ON |
| STOP | — | CAN_TIMEOUT / ON après >3 s |
| HOLD 100 3 FA 00 01 | 25,0 | NORMAL / OFF (rétablissement) |

ID standard 0x100 (hex), DLC 3 (décimal), octets hexadécimaux : température signée int16 ×10, little-endian ; troisième octet = validité 0/1. Fréquence 1 Hz. Vert = NORMAL, jaune = COOLING, rouge = alarme/défaut/attente, bleu = commande ventilateur (pas une mesure de vitesse). Au démarrage, mode de secours ON jusqu'à réception valide. Les seuils sont 28/30/40 °C. La simulation ne constitue pas une validation de sécurité industrielle.

## Deux cartes physiques ou simulateur multi-Arduino compatible

Les programmes disposent également d'une interface UART logicielle. Relier D11 (TX) de l'Uno émetteur à D10 (RX) de l'Uno récepteur et GND à GND. Conserver l'USB série pour la supervision. La liaison série transporte automatiquement les messages FRAME. Ne pas activer HOLD dans ce mode. Cette liaison UART transporte un modèle de trame CAN, sans arbitrage CAN, ACK, contrôle d'erreurs ni couche électrique différentielle. Pour la vraie architecture CAN, remplacer ce transport par MCP2515 + transceivers et terminaisons ; voir le dossier Proteus distinct.

## Vérifications effectuées

`g++ -std=c++11 -Wall -Wextra -pedantic tests/test.cpp -o tests/test && ./tests/test`

16/16 assertions réussies sur le cœur C++ du RX (même source incluse dans le sketch). Les diagrammes JSON ont été vérifiés syntaxiquement. Les firmwares n'ont pas été compilés par Arduino CLI ni exécutés sous Wokwi dans cet environnement. Les états présentés ci-dessus sont attendus, pas des captures d'essais Wokwi.

Projet initial : https://wokwi.com/projects/483497251390523393
Logiciel Enterprise : https://krhazoua.github.io/CAN-Smart-Cooling-Enterprise/
Dépôt Enterprise : https://github.com/krhazoua/CAN-Smart-Cooling-Enterprise
