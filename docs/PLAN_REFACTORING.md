# Plan de refactoring — CoolHome

> Statut : **validé** (à mettre à jour au fil de l'avancement)
> Date : 2026-11-25

## 1. Objectif

Découper `src/main.cpp` (~1360 lignes, tout-en-un) en modules cohérents, sans
changer le comportement dans un premier temps, afin d'obtenir une base saine
pour les évolutions futures (fiabilisation WiFi, mode autonome, pilotage
radiateur direct / fil pilote).

## 2. Principes directeurs

- **Découper d'abord, corriger ensuite** : la phase 1 est un découpage
  *mécanique* (aucun changement de comportement, bugs inclus). Les corrections
  sont traitées séparément en phase 2.
- **Chaque étape compile et reste flashable** : on ne casse jamais la chaîne
  de build.
- **Globals `extern`** : on conserve le style actuel (C, variables globales),
  chaque module possède ses globals et les expose via son header.
- **Garder le support ESP32** : les `#ifdef ESP32` sont conservés même si seul
  `d1_mini` est compilé aujourd'hui.

## 3. Décisions actées

| Sujet | Décision |
|---|---|
| État partagé | Globals `extern` par module + `state.h` central |
| Support ESP32 | Conservé |
| Bugs | Découpage d'abord (phase 1), corrections ensuite (phase 2) |
| HTML | Statique dans LittleFS + JS lisant `/json` (phase 3) |
| Plan | Sauvegardé dans ce fichier |

## 4. État des lieux (à traiter en phase 2)

Bugs et code mort relevés lors de la lecture. **Ne pas corriger en phase 1.**

| Problème | Localisation | Gravité |
|---|---|---|
| `while (hp <= sw_data_pos);` — point-virgule → boucle infinie | `handleJSON` (l.351) | 🔴 critique |
| `handleTest()` envoie en boucle infinie (`i < INT_MAX`) | l.834 | 🔴 critique |
| `store` jamais mis à `true` → historique jamais enregistré | `updateDatas` (l.861) | 🟠 bug |
| `connectWifi()` boucle `while` sans timeout → fige le firmware | l.976 | 🟠 bug |
| `resetWifi()` fait du lourd (Serial, EEPROM, WiFi) dans une ISR | l.270 | 🟠 risqué |
| `if (t < 0.0 && t > 50.0)` → devrait être `\|\|` | `handleProgram` (l.736) | 🟡 |
| `activelog = "";` (string → bool) | `stopLogging` (l.1360) | 🟡 |
| `wifimanager()` vide, `htmllog()`/`stopLogging()` inutilisés, `dht_hums[]` inutilisé | — | ⚪ mort |
| `htmlCheck` déclaré 2× dans `main.h` | `include/main.h` | ⚪ |

## 5. Découpage cible

```
src/
├── main.cpp            # setup() + loop() uniquement (câblage)
├── config.h/.cpp       # struct Config, EEPROM, helpers mode/capteur
├── sensors.h/.cpp      # DHT + Dallas, updateDatas(), historique
├── heater.h/.cpp       # setToaster (direct/fil pilote), getTarget(), watering()
├── wifi_manager.h/.cpp # connexion, AP + DNS, reset
├── web_server.h/.cpp   # handlers HTTP + helpers HTML
└── cloud.h/.cpp        # connectService(), http_update()
```

### 5.1 `config`
- `struct Config`, `struct program`, `struct SatPort`
- `conf_load()`, `conf_save()`
- Helpers bits : `bittest()`, `set_mode()`, `is_mode()`, `is_sensor()`, `set_sensor()`
- Constantes : `MODE_AUTO`, `MODE_PILOT`, `MODE_WATERING`, `SID_DHT`, `SID_DALLAS`
- Global : `myconf`

### 5.2 `sensors`
- Init + lecture DHT et Dallas
- `updateDatas()`
- Historique : `addhistory()`, `sw_history[]`, `temperatures[]`, `humidities[]`
- Globals : `temperature`, `humidity`, `dht_temp`, `dht_hum`, `dht_ok`,
  `dallas_temp`, `dallas_ok`, `sw_data_pos`, `sw_data_pos_full`, `currenthour`

### 5.3 `heater`
- `setToaster()`, `startToaster()`, `stopToaster()`
- Logique direct / fil pilote
- `getTarget()`, programmation horaire
- `watering()`
- Globals : `toaster`, `watering_duration`, `start_watering_at`, `on_watering`,
  `httpConsigne`

### 5.4 `wifi_manager`
- `connectWifi()`, `wifisatus()`
- Mode AP + DNS captive portal
- `resetWifi()` (ISR)
- Globals : `hostname`, `dnsServer`

### 5.5 `web_server`
- `server`, `httpUpdater`
- Handlers : `handleJSON`, `handleHome`, `handleSetup`, `handleProgram`,
  `handleOn`, `handleOff`, `handleSync`, `handleTest`
- Helpers HTML : `htmlHead`, `htmlFoot`, `htmlNav`, `cardBegin`, `htmlCheck`
- Globals : `lastHttpResponse`, `lastHttpRequest`, `httpSecure`, `strdebug`

### 5.6 `cloud`
- `connectService()`, `http_update()`
- Globals : `host`, `updatehost`, `lastHttpUpdate`

### 5.7 `main.cpp`
- `setup()`, `loop()`
- Câblage des modules (init, callbacks serveur, boucle)

## 6. Stratégie d'état partagé

- Chaque module déclare ses globals dans son `.h` en `extern`.
- Un `state.h` centralise l'état réellement partagé entre plusieurs modules
  (`myconf`, `toaster`, `temperature`, `humidity`, `timezone`).
- Les objets globaux (`server`, `httpUpdater`, `dnsServer`) restent dans leur
  module propriétaire et sont exposés en `extern` si nécessaire.

## 7. Étapes incrémentales

### Phase 1 — Découpage (aucun changement de comportement) ✅ **terminée**

| Étape | Contenu | Validation |
|---|---|---|
| 0 | Baseline : commit de l'état actuel, vérif `pio run` | ✅ build OK |
| 1 | Extraire `config` | ✅ build OK |
| 2 | Extraire `sensors` | ✅ build OK |
| 3 | Extraire `heater` | ✅ build OK |
| 4 | Extraire `wifi_manager` | ✅ build OK |
| 5 | Extraire `web_server` | ✅ build OK |
| 6 | Extraire `cloud` | ✅ build OK |
| 7 | Nettoyer `main.cpp` (setup/loop) | ✅ build OK |

> `main.cpp` : 1361 → 179 lignes. Code mort supprimé au passage
> (`htmllog`/`stopLogging`, `limited_*`, `auto_timer*`).

### Phase 2 — Corrections (après validation de la phase 1) ✅ **terminée**

1. ✅ Corriger les boucles infinies (`handleJSON`, `handleTest` supprimé).
2. ✅ Corriger le bug `store` de l'historique.
3. ✅ Fiabiliser la reconnexion WiFi (`connectWifi()` non bloquante + auto-reconnect).
4. ✅ Repenser `resetWifi()` (ISR → drapeau, travail lourd dans `loop()`).
5. ✅ Corriger les bugs mineurs (`&&` → `||`, `is_sensor(DHT11)` → `is_sensor(SID_DHT)`).
6. ✅ Supprimer le code mort (`main.h`, `dht_hums`, `updatehost`, `wifimanager`, `htmllog`/`stopLogging`, `limited_*`, `auto_timer*`).

### Phase 3 — UI statique (HTML + JS dans LittleFS) ✅ **terminée**

Objectif : remplacer la génération HTML par `String` par des pages statiques
servies depuis LittleFS, alimentées en JS via une API JSON.

**Choix d'architecture (validés le 2026-12-01) :**
- **CSS maison minimal** (pas de Bootstrap/jQuery → UI légère, sans dépendance).
- **Chart.js en local** pour le graphe d'historique.
- **API JSON dédiée** : `GET/POST /api/config` et `GET/POST /api/program`,
  plus `GET /json` (état courant + historique) enrichi.
- **4 pages** : `index.html` (état + radiateur), `setup.html`, `program.html`,
  `historique.html` (graphe des datas).

1. ✅ Activer LittleFS (`board_build.filesystem = littlefs`) et créer `data/`.
2. ✅ Créer le CSS maison + les pages statiques + le JS d'appel API.
3. ✅ Embarquer Chart.js en local (`data/chart.js`, ~200 Ko).
4. ✅ Ajouter `/api/config` et `/api/program` (GET/POST JSON).
5. ✅ `web_server` = `serveStatic()` + endpoints JSON (helpers HTML supprimés).
6. ✅ Build du filesystem : `pio run -t buildfs` OK.

> Le module `web_server` sert désormais les fichiers statiques + les endpoints
> JSON, et toute l'UI vit dans `data/`. Les handlers HTML générés en `String`
> ont été supprimés.

**Flash (important) : il faut flasher le firmware ET le filesystem.**
```bash
pio run -t upload      # firmware
pio run -t uploadfs    # pages (à faire au moins une fois)
```

## 8. Critères de validation

- `pio run` passe à chaque étape.
- Flash + test manuel sur le matériel à chaque fin de phase (ou étape clé).
- Phase 1 : comportement strictement identique à la baseline.

## 9. Risques

- **Dépendances croisées** entre modules via les globals : atténué par `state.h`
  et des interfaces minimales.
- **Régression silencieuse** : atténuée par le découpage mécanique (phase 1)
  et un test de flash après chaque étape.
- **ISR `resetWifi`** : à ne pas déplacer à la légère en phase 1 (comportement
  identique), traité en phase 2.
