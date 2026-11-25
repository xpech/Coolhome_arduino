# CoolHome — Firmware satellite

Firmware embarqué pour les **satellites** du projet CoolHome : un module ESP8266
(Wemos D1 mini) qui combine un **capteur** (température / humidité) et un
**actionneur** (chauffage / « toaster »), et qui communique avec le serveur
central [coolhome.ovh](https://coolhome.ovh).

> Auteurs : Pierre Le Noan, Xavier Pechoultres

---

## Fonctionnalités

- **Capteurs**
  - DHT11 : température + humidité (broche `D2`)
  - Dallas DS18B20 (one-wire) : température de précision (broche `D4`)
- **Actionneur** : pilotage d'un **radiateur** (chauffage) sur la broche `D1`,
  avec deux modes de pilotage **exclusifs** :
  - **Direct** : on coupe / remet le courant (relais)
  - **Indirect** : envoi d'un signal via le **fil pilote**
- **Serveur web embarqué** (port 80) : page d'accueil, configuration, programmation, JSON
- **mDNS** : accès via `coolhome_<chipid>.local`
- **NTP** : synchronisation de l'heure (fuseau `Europe/Paris`) via `ezTime`
- **Historique** : 48 h de mesures conservées en mémoire
- **Programmation horaire** : 10 créneaux (heure / minute / consigne)
- **Modes de fonctionnement** : `AUTO` (automatique), `PILOT` (fil pilote) et
  `WATERING` (arrosage — mis de côté dans un premier temps)
- **Cloud** : envoi périodique des données vers `coolhome.ovh/api`
- **Mise à jour OTA** (over-the-air)
- **Captive portal** : en mode setup, un serveur DNS redirige vers la page de configuration
- **Reset WiFi** : appui long (2 s) sur la broche `D8`

---

## Matériel & brochage

| Rôle            | Broche | Constante        |
|-----------------|--------|------------------|
| LED d'activité  | `D7`   | `led` (13)       |
| Radiateur       | `D1`   | `TOASTER_PIN`    |
| Bouton reset    | `D8`   | `RESET_PIN`      |
| DHT11           | `D2`   | `DHTPIN`         |
| Dallas one-wire | `D4`   | `ONE_WIRE_BUS`   |
| Potentiomètre*  | `D3`   | `POTAR_PIN`      |

\* optionnel, activé via `#define POTAR_TEMP`.

---

## Compilation & flash

Le projet utilise [PlatformIO](https://platformio.org/).

```bash
# Compiler
pio run

# Flasher sur le port série
pio run -t upload

# Surveiller la sortie série (9600 bauds)
pio device monitor
```

### Dépendances (`platformio.ini`)

| Bibliothèque            | Usage                          |
|-------------------------|--------------------------------|
| `ArduinoJson` (v6)      | Sérialisation JSON (web + cloud) |
| `DHT sensor library`    | Capteur DHT11                  |
| `DallasTemperature`     | Sonde Dallas DS18B20           |
| `ezTime`                | NTP / fuseau horaire           |
| `Adafruit Unified Sensor` | Dépendance de la lib DHT     |

---

## Configuration

La configuration est stockée en **EEPROM** (structure `Config`) et modifiable
via la page `/setup` :

- SSID / mot de passe WiFi
- Identifiant CoolHome (email du compte)
- Activation des capteurs (DHT11, Dallas)
- Activation des modes (pilot, watering)

Au premier démarrage (ou après un reset), l'appareil démarre en **mode point
d'accès** (`coolhome_<chipid>`) avec un **captive portal** : connectez-vous au
réseau WiFi émis, puis ouvrez n'importe quelle page pour accéder à la
configuration.

---

## Endpoints HTTP

| Route      | Description                                   |
|------------|-----------------------------------------------|
| `/`        | Page d'accueil (état, températures, commandes) |
| `/json`    | Données au format JSON (capteurs + historique) |
| `/on`      | Allume le chauffage                           |
| `/off`     | Éteint le chauffage                           |
| `/setup`   | Page de configuration                          |
| `/program` | Programmation horaire                          |
| `/sync`    | Synchronisation manuelle avec le serveur       |
| `/update`  | Mise à jour OTA                               |
| `/test`    | Page de test (debug)                          |

---

## Communication avec le serveur

Le satellite envoie périodiquement (toutes les 5 minutes) un POST JSON vers
`http://coolhome.ovh/api` avec :

- la version du firmware et la plateforme
- l'identifiant du capteur (`ESP.getChipId()`)
- l'état du chauffage
- les mesures des capteurs actifs

En retour, le serveur peut renvoyer une consigne de chauffage, une durée
d'arrosage, ou une URL de firmware pour une mise à jour OTA.

---

## Structure du code

```
Coolhome/
├── platformio.ini        # Configuration PlatformIO (env d1_mini)
├── include/
│   └── main.h            # Déclarations partagées
├── src/
│   └── main.cpp          # Code principal (firmware complet)
├── lib/                  # Bibliothèques privées (vide)
└── test/                 # Tests unitaires (vide)
```

> **Note** : l'essentiel de la logique est actuellement concentré dans
> `src/main.cpp` (~1360 lignes). Un refactoring est prévu pour découper ce
> fichier en modules (WiFi, capteurs, serveur web, cloud, config…).
