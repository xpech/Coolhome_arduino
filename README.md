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
- **Serveur web embarqué** (port 80) : pages statiques servies depuis LittleFS
  + API JSON (`/json`, `/api/config`, `/api/program`, `/api/scan`)
- **mDNS** : accès via `coolhome_<chipid>.local`
- **NTP** : synchronisation de l'heure (fuseau `Europe/Paris`) via `ezTime`
- **Historique** : anneau circulaire de 128 mesures (~1,7 jour à 3 mesures/h)
- **Programmation horaire** : 10 créneaux (heure / minute / consigne)
- **Modes de fonctionnement** : `AUTO` (automatique), `PILOT` (fil pilote) et
  `WATERING` (arrosage — mis de côté dans un premier temps)
- **Cloud** : envoi périodique des données vers `coolhome.ovh/api` (HTTPS)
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

# Construire puis flasher le filesystem LittleFS (pages web)
pio run -t buildfs
pio run -t uploadfs

# Surveiller la sortie série (9600 bauds)
pio device monitor
```

> ⚠️ **Important** : le firmware **et** le filesystem (`uploadfs`) doivent être
> flashés au moins une fois, sinon le serveur web n'a aucune page à servir.

### Dépendances (`platformio.ini`)

| Bibliothèque            | Usage                          |
|-------------------------|--------------------------------|
| `ArduinoJson` (v6)      | Sérialisation JSON (web + cloud) |
| `DHT sensor library`    | Capteur DHT11                  |
| `DallasTemperature`     | Sonde Dallas DS18B20           |
| `ezTime`                | NTP / fuseau horaire           |
| `Adafruit Unified Sensor` | Dépendance de la lib DHT     |

L'interface web embarque également **Chart.js** en local (`data/chart.js`), sans
dépendance CDN.

---

## Configuration

La configuration est stockée en **EEPROM** (structure `Config`) et modifiable
via la page `/setup` (ou l'API `POST /api/config`) :

- SSID / mot de passe WiFi
- Identifiant CoolHome (`cloudlogin`, email du compte)
- Activation des capteurs (DHT11, Dallas)
- Activation des modes (`AUTO`, `PILOT`, `WATERING`)

Au premier démarrage (ou après un reset), l'appareil démarre en **mode point
d'accès** (`coolhome_<chipid>`) avec un **captive portal** : connectez-vous au
réseau WiFi émis, puis ouvrez n'importe quelle page pour accéder à la
configuration.

---

## Endpoints HTTP

| Route          | Méthode    | Description                                        |
|----------------|------------|----------------------------------------------------|
| `/`            | GET        | Page d'accueil (état + commandes radiateur)        |
| `/setup`       | GET        | Page de configuration                              |
| `/program`     | GET        | Page de programmation horaire                      |
| `/historique`  | GET        | Page historique (graphe Chart.js)                  |
| `/json`        | GET        | État courant + historique (JSON)                   |
| `/api/config`  | GET / POST | Lecture / écriture de la configuration (JSON)      |
| `/api/program` | GET / POST | Lecture / écriture de la programmation (JSON)      |
| `/api/scan`    | GET        | Scan WiFi à la demande (liste des SSID)            |
| `/on`          | GET        | Allume le chauffage                                |
| `/off`         | GET        | Éteint le chauffage                                |
| `/sync`        | GET        | Synchronisation manuelle avec le serveur           |
| `/update`      | GET / POST | Mise à jour OTA (httpUpdater)                      |

Les fichiers statiques (`index.html`, `setup.html`, `program.html`,
`historique.html`, `style.css`, `common.js`, `chart.js`) sont servis depuis
LittleFS.

---

## Communication avec le serveur

Le satellite envoie périodiquement (toutes les 5 minutes, `HttpUpdatePeriod`)
un `POST` JSON en **HTTPS** vers `https://coolhome.ovh/api` avec :

- la version du firmware et la plateforme
- l'identifiant du capteur (`ESP.getChipId()`)
- l'état du chauffage
- les mesures des capteurs actifs

Le client TLS n'embarque pas de CA ni de fingerprint (`setInsecure()`) : le
tunnel est chiffré mais tout certificat est accepté. Deux en-têtes identifient
l'appareil : `CoolHomeDeviceId` (chip id) et `CoolHomeAccount` (`cloudlogin`).

En retour, le serveur renvoie un JSON pouvant contenir :

- `connected` / `date_time` : statut et heure serveur
- `heater` : consigne de chauffage (0/1)
- `duration` : durée d'arrosage (en mode `WATERING`)
- `version` / `firmware_url` : déclenchement d'une mise à jour OTA

---

## Structure du code

```
Coolhome/
├── platformio.ini        # Configuration PlatformIO (env d1_mini)
├── src/
│   ├── main.cpp          # setup() + loop() (câblage des modules)
│   ├── config.h/.cpp     # struct Config, EEPROM, helpers mode/capteur
│   ├── sensors.h/.cpp    # DHT + Dallas, updateDatas(), historique
│   ├── heater.h/.cpp     # radiateur (direct/fil pilote), programmation, arrosage
│   ├── wifi_manager.h/.cpp # connexion WiFi, AP + DNS, reset
│   ├── web_server.h/.cpp   # routes HTTP + API JSON
│   ├── cloud.h/.cpp      # envoi serveur (HTTPS) + OTA
│   ├── state.h           # état partagé (timezone, strdebug)
│   └── version.h         # SW_VERSION, plateforme, date de build
├── data/                 # UI statique (HTML/CSS/JS) pour LittleFS
├── lib/                  # Bibliothèques privées (vide)
├── include/              # (non utilisé)
└── test/                 # Tests unitaires (vide)
```

> Historique du refactoring : voir [`docs/PLAN_REFACTORING.md`](docs/PLAN_REFACTORING.md).
