# 📊 ANALYSE COMPLÈTE : Structure du Projet EA Razor M5

**Date** : 2026-07-06  
**EA Name** : BB_ADX_EXPERT (Razor M5 - Version 3)  
**Symbole** : NASDAQ (NAS100)  
**Stratégie** : Opening Range Breakout (ORB) avec Trailing EMA asymétrique

---

## 🎯 CONTEXTE STRATÉGIQUE

### Évolution des versions

```
V1 : TP 3.5R, SL Mid-Range, BE 2R
     → PROBLÈME : 30% winrate (SL trop serré vs volatilité Nasdaq)

V2 : TP 1R, SL Extreme, BE 0.25R  
     → PROBLÈME : Scratch trades infinis (BE libère à la moindre correction)

Razor M5 (VERSION 3 - ACTIVE) :
     → Pas de TP fixe (délégué au marché via Trailing EMA)
     → Kill Switch temporel 15 min (exit si pas d'impulsion)
     → Asymétrie d'achat vs vente (filtres distincts)
```

### Piliers de la stratégie Razor

1. **ACHAT (Compression d'énergie)** : ATR baisse → accumulation institutionnelle
2. **VENTE (Épuisement)** : IBS previous day > 0.8 → panique à l'ouverture
3. **GESTION (Dégradation temporelle)** : Kill Switch 15 min si pas d'extraction du bruit

---

## 📁 FICHIERS PRINCIPAUX (Répertoire actif)

### Architecture hiérarchique

```
BB_ADX_expert.mqh (Point d'entrée)
├── Dépendances niveau 1 (Base infrastructure)
│   ├── Type.mqh              [1] Types, enums, structures partagées
│   ├── Tools.mqh             [2] Fonctions utilitaires (erreurs, strings)
│   ├── Log.mqh               [3] Gestion des logs avec niveaux
│   └── Alert.mqh             [4] Alertes (texte, son, notifications)
├── Dépendances niveau 2 (Configuration & données)
│   ├── Parameters.mqh        [5] Lecture PARAM.dta (live tuning)
│   ├── Context.mqh           [6] États du marché & détection nouvelle bougie
│   └── Money.mqh             [7] Calculs money management (lot, max loss)
├── Dépendances niveau 3 (Monitoring & visualisation)
│   ├── Visu.mqh              [8] Affichage sur graphique
│   ├── Monitoring.mqh        [9] Surveillance global (prêt pour strategy?)
│   └── DST.mqh               [10] Configuration symbole (sessions, horaires)
├── Dépendances niveau 4 (Cœur logique)
│   ├── Datas.mqh             [11] Stockage détections/positions (fichier .dta)
│   ├── Strategy.mqh          [12] Classe CStrategy (détection & gestion pos)
│   ├── Broker.mqh            [13] Envoi ordres (BUY/SELL MARKET/STOP/LIMIT)
└── Inputs (Backtesting)
    └── [Groupe "STRATEGIE: VERSION" ... "OPENING RANGE BREAKOUT"]
```

---

## 📋 FICHIERS PRINCIPAUX : RÔLES DÉTAILLÉS

| Fichier | Classe | Rôle principal | Champ d'action |
|---------|--------|-----------------|-----------------|
| **Type.mqh** | - | Conteneur enums/structures | `ENUM_TREND`, `ENUM_LOG_LEVEL`, `ENUM_IMPACT_LEVEL` |
| **Tools.mqh** | - | Utilitaires (format strings, gestion erreurs) | Conversion types, parsing |
| **Log.mqh** | CLog | Gestion logs multi-niveaux (aucun/erreur/warning/info/debug) | Trace exécution |
| **Alert.mqh** | CAlert | Alertes audio + texte écran + notifications push | Signalisation événements |
| **Parameters.mqh** | CParameters | **LECTURE PARAM.dta** | NEWS, DAY_START, DAY_END, RISK, MAX_LOSS, etc. |
| **Context.mqh** | CContext | Surveillance états (marché ouvert, broker OK, terminal OK) | Détection nouvelle bougie |
| **Money.mqh** | CMoney | Calcul lot, daily/weekly max loss | Gestion risque position |
| **Visu.mqh** | - | Affichage graphique (prix, SL, TP, état) | UI du robot |
| **Monitoring.mqh** | - | Vérifications pré-stratégie (réseau, news, session) | Gate avant entry |
| **DST.mqh** | - | **Configuration symbole NASDAQ** | Heures ORB, sessions, filtres |
| **Datas.mqh** | CDatas | Persistance détections/positions (fichier datas) | Sauvegarde state |
| **Strategy.mqh** | CStrategy | **Détection ORB + Gestion positions** | Logique core (v1/v2/Razor) |
| **Broker.mqh** | CBroker | **Envoi ordres** (MARKET/STOP/LIMIT, BUY/SELL) | Exécution trades |

---

## 🔧 PARAMETERS.mqh : SYSTÈME DES PARAM.DTA

### Format du fichier PARAM.dta

Fichier texte stocké dans le dossier MetaTrader (location dépendante du broker).  
**Format** : Lignes text structurées (`KEY;value1;value2;...`)

#### Catégories de paramètres

```
1. INFORMATIONS ÉCONOMIQUES
   NEWS;<date>;<heure>;<impact>;<security_buffer>
   Exemple : NEWS;15/07/2026;14:30;3;120
   Impact: 0=aucun, 1=mineur, 2=moyen, 3=majeur, 4=critique
   Security: secondes autour de la news (paire pas tradée si < security)

2. HORAIRES DE TRADING
   DAY_START;<heure>         Ex: DAY_START;16:45
   DAY_END;<heure>           Ex: DAY_END;22:00
   Heures au format hh:mm (serveur MetaTrader)

3. COUPURES (Forcer close positions)
   DAY_CUT;<heure>           Ex: DAY_CUT;17:30   (clôture jour même)
   ALL_CUT;<date>;<heure>    Ex: ALL_CUT;15/07/2026;17:30 (clôture forcée)
   OFF;<date>                Ex: OFF;15/07/2026   (jour complet off)

4. MONEY MANAGEMENT (Live tuning)
   RISK;<valeur>             Ex: RISK;1.5        (% du capital)
   DAY_MAXLOSS;<valeur>      Ex: DAY_MAXLOSS;2.0 (% du capital/jour)
   WEEK_MAXLOSS;<valeur>     Ex: WEEK_MAXLOSS;5.0 (% du capital/semaine)
   TRAILING;<pts>            Ex: TRAILING;15    (points de trailing stop)

5. ÉTAT DU ROBOT
   STOP                      Robot gelé, aucun trade
   GO                        Robot actif
   SIMU;<0|1>                Mode simulation on/off

6. CONFIGURATION AFFICHAGE
   LOG;<niveau>              Niveau de log (0-4)
   ALERT;<0|1>;<0|1>;<0|1>   [texte, son, notif]
   VISU;<1|2|3>              Taille de visualisation
```

### Flux de lecture du PARAM.dta

```
CParameters::Config()
  └─ OnInit() : ParametersRead()
       ├─ Lecture fichier PARAM.dta (location: broker specifique)
       ├─ Parse lignes et extraction données
       ├─ Validation formats
       └─ Stockage structures internes
              ├─ m_News[]
              ├─ m_OffDay[]
              ├─ m_PositionClosure[]
              ├─ m_Risk (STRUCT_DOUBLE_VAL)
              ├─ m_MaxDayLoss, m_MaxWeekLoss
              ├─ m_RobotRunning, m_Simulation
              └─ etc.

During OnTick() : CParameters::Cyclic()
  └─ Vérification modification fichier (timestamp)
       └─ Si changé → relecture automatique (live tuning ✅)
```

---

## 📊 STRUCTURE "avant_razor" vs RÉPERTOIRE PRINCIPAL

### Fichiers identiques (structure commune)

```
Fichiers NO-CHANGE :
  ├─ Alert.mqh, Broker.mqh, Context.mqh
  ├─ Datas.mqh, DST.mqh, Log.mqh, Money.mqh
  ├─ Parameters_private.mqh, Parameters_public.mqh
  ├─ Strategy_cloture_fonctionnel.mqh
  ├─ Tools.mqh, Type.mqh, Visu.mqh
  └─ Monitoring.mqh
```

### DIFFÉRENCES CLÉS (avant_razor → Razor M5)

#### 1️⃣ **Inputs d'exécution**
```diff
avant_razor/BB_ADX_expert.mqh :
  - K_SecondChance_Enable = false
  - K_SecondChance_Ratio = 0.003
  - ENUM_SECURE_MODE {MODE_BE, MODE_RATIO}
  - K_SecureMode, K_SecureRatio

Razor/BB_ADX_expert.mqh :
  ✅ SUPPRIMÉ (logique BE réintroduite = BAD)
  ✅ REMPLACÉ par groupes input struturés :
     - [STRATEGIE: VERSION]
     - [GESTION DU RISQUE]
     - [CONFIGURATION DES FILTRES]
     - [MODES EXECUTION]
     - [LOGIQUE DE SORTIE]
```

#### 2️⃣ **Stratégie Core**
```diff
avant_razor :
  InpStrategyVersion ∈ {V1, V2}  
  + SuperTrend (V1/V2)
  + EMA 20/50 trend filter
  + Break-Even classique

Razor M5 (v3) :
  InpStrategyVersion = eSV_Razor (EXCLUSIF)
  ✅ FILTRE ACHAT: ATR compression (M5)
  ✅ FILTRE VENTE: IBS previous day
  ✅ GESTION: Trailing EMA (asymétrique) + Kill Switch 15 min
  ✅ PAS de Break-Even fixe
```

#### 3️⃣ **Nouveaux inputs (RAZOR)**

```mql
input group "--- STRATEGIE : VERSION ---"
  InpStrategyVersion = eSV_Razor;

input group "--- GESTION DU RISQUE ---"
  InpRiskPercent = 1.0;           // % du capital
  InpMinRR = 0.5;                  // RR minimum avant Kill Switch

input group "--- CONFIGURATION DES FILTRES ---"
  InpAtrPeriod = 14;              // Période ATR M5 (filtre compression BUY)
  InpIbsThreshold = 0.8;          // IBS previous day (filtre SELL)

input group "--- MODES EXECUTION ---"
  InpEntryMode = eEM_Market;      // STOP / MARKET / LIMIT
  InpSLMode = eSLM_BreakoutCandle;
  InpBreakoutOffset = 1.0;        // Points anti-fausse cassure
  InpMaxSlippagePts = 5.0;        // Slippage max pour bascule market
  InpLimitExpiryMin = 10;         // Expiration ordres LIMIT

input group "--- LOGIQUE DE SORTIE ---"
  InpTimeoutMin = 15;             // Kill Switch 15 min
  InpEmaBuyPeriod = 20;           // Trailing EMA achat
  InpEmaSellPeriod = 9;           // Trailing EMA vente

input group "--- OPENING RANGE BREAKOUT ---"
  InpORB_Start = "16:30";         // Début ORB
  InpORB_Session = "16:45";       // Début session trading
  InpORB_End = "18:30";           // Fin session
  InpORB_Close = "22:00";         // Close forcée
```

#### 4️⃣ **Classe CStrategy : Nouvelles méthodes**

```diff
avant_razor :
  - FindStop()
  - CheckSuperTrend()
  - CheckEMA()
  - ApplyBreakEven()

Razor :
  ✅ FindStopRazor()               // Calcul SL nouveau style
  ✅ CheckATRCompression()         // Filtre BUY (ATR baisse)
  ✅ CheckIBS()                    // Filtre SELL (IBS previous)
  ✅ ApplyTimeoutClose()           // Kill Switch 15 min
  ✅ ApplyEMATrailingClose()       // Trailing stop EMA
  ✅ IsPositionOpenedToday()       // Verrouillage 1 position/jour
```

#### 5️⃣ **Horaires ORB (fixés NASDAQ)**

```mql
// Dans DST.mqh + Razor inputs

ORB Window : 16:30-16:45 (heures MT5 = heure serveur)
Session    : 16:45-18:30 (US market open impact)
Close      : 22:00 (fin forcée des positions)
```

---

## 🔄 HIÉRARCHIE DES INCLUDES (Diagram)

```
BB_ADX_expert.mqh (MAIN - Point d'entrée)
│
├─1. Base types & utilities
│   ├─> Type.mqh       (ENUM_TREND, ENUM_LOG_LEVEL, STRUCT_STRATEGY)
│   ├─> Tools.mqh      (parsing, format utilities)
│   ├─> Log.mqh        (CLog: trace exécution)
│   └─> Alert.mqh      (CAlert: notifications)
│
├─2. Configuration & marché
│   ├─> Parameters.mqh (CParameters: ⭐ PARAM.dta reader)
│   │   └─ Parameters_private.mqh (config privée)
│   │   └─ Parameters_public.mqh  (config publique)
│   ├─> Context.mqh    (CContext: market states)
│   └─> DST.mqh        (NASDAQ config: sessions, horaires)
│
├─3. Gestion financière
│   └─> Money.mqh      (CMoney: lot calculation, max loss)
│
├─4. Monitoring & UI
│   ├─> Visu.mqh       (display charts)
│   └─> Monitoring.mqh (CheckReadyForStrategy)
│
├─5. Data persistence
│   └─> Datas.mqh      (CDatas: position file storage)
│       └─ Utilise "datas_<strategy>.txt" (persistance état)
│
└─6. Core Strategy & Execution
    ├─> Strategy.mqh   (CStrategy: ⭐ ORB detection + position mgmt)
    │   └─ Inclut Datas.mqh
    │   └─ Inclut DST.mqh
    │
    └─> Broker.mqh     (CBroker: ⭐ Order execution MARKET/STOP/LIMIT)
        └─ Utilise STRUCT_STRATEGY (détection data)
```

---

## 📁 SOUS-DOSSIERS (Context)

### ✅ avant_razor/

**Rôle** : Sauvegarde version pré-Razor M5  
**Fichiers** : Copie complète du code avant refacto Razor  
**État** : Archive (PAS EN PRODUCTION)

### ✅ before/

**Rôle** : Version antérieure (sans .hpp files)  
**État** : Archive historique

### ✅ IA/

**Rôle** : Prototypes C++ exploratoires (`.hpp`)  
- `Prototype.hpp` : tests algos de détection
- `OPR_hpp/` : versioning C++
- `OPR_mqh/` : conversions vers MQL5
- `Originel/` : version initiale

**État** : R&D (PAS EN PRODUCTION)

### ✅ razor-m5-v3-files/

**Rôle** : Fichiers core Razor M5 V3  
- `BB_ADX_expert.mqh` : Version compilable actuelle
- `Strategy.mqh`, `Broker.mqh`, `Type.mqh` : Logique core

**État** : PRODUCTION ✅

---

## 🔐 SYSTÈME D'État PERSISTANT (Datas.mqh)

### Fichiers persistance

```
Format : <strategy_name>_<timeframe>.txt
Exemple : OPR_M5.txt

Localisation : Dossier MetaTrader terminal
  C:\Users\<user>\AppData\Roaming\MetaTrader 5\MQL5\Files\
  ou selon broker (MetaTrader propriétaire)

Contenu : Struct STRUCT_STRATEGY sérialisée
  ├─ Detection ID
  ├─ Ticket (order number)
  ├─ Entry price, Stop Loss, Take Profit
  ├─ Timestamp détection
  ├─ Signal type (BUY/SELL)
  └─ Ratio Risk/Reward
```

### Flux sauvegarde

```
OnTick() call Strategy.Cyclic()
  ├─ Si nouvelle détection
  │   └─ DATAS.SetData(detection_id, struct_strategy)
  │       └─ WriteFile()
  │
  ├─ Si ordre exécuté
  │   └─ DATAS.SetTicket(detection_id, ticket_number)
  │       └─ WriteFile()
  │
  └─ OnDeinit()
      └─ DATAS.End()
          └─ WriteFile() (flush final)
```

---

## 🎛️ SYSTEM ARCHITECTURE (Component Flow)

```
┌─────────────────────────────────────────────────────┐
│                 OnInit()                             │
│  ├─ CLog.Config()                                    │
│  ├─ CParameters.Config() → Lit PARAM.dta ✅          │
│  ├─ CContext.Config()                               │
│  ├─ CMoney.Config()                                 │
│  ├─ CStrategy.Config()                              │
│  └─ CBroker initialized                             │
└────────┬──────────────────────────────────────────┘
         │
         ▼
┌─────────────────────────────────────────────────────┐
│              OnTick() — LOOP PRINCIPAL               │
│                                                      │
│  1. CLog.Cyclic()         (check log level changes) │
│  2. CParameters.Cyclic()  (live tune PARAM.dta) ✅  │
│  3. CContext.Cyclic()     (market open? broker ok?) │
│  4. CMoney.Cyclic()       (day/week loss check)     │
│  5. CStrategy.Cyclic()    (détection ORB)          │
│     ├─ CheckATRCompression()  [BUY filter]         │
│     ├─ CheckIBS()              [SELL filter]        │
│     ├─ ApplyEMATrailingClose() [exit Razor]        │
│     ├─ ApplyTimeoutClose()     [Kill Switch]       │
│     └─ CBroker.SendOrder()     [entry execution]   │
│  6. CMonitoring.Cyclic()       (final check)       │
│  7. CVisu.Cyclic()             (update display)    │
│                                                      │
└────────┬──────────────────────────────────────────┘
         │
         ▼
┌─────────────────────────────────────────────────────┐
│            OnDeinit() — Cleanup                      │
│  ├─ CDatas.End()       (flush positions file)       │
│  ├─ CStrategy.End()    (cleanup handles)            │
│  └─ CBroker cleanup                                 │
└─────────────────────────────────────────────────────┘
```

---

## 🔑 RÉSUMÉ : RÔLES CRITIQUES

### 1. PARAM.dta (⭐ Live Tuning)
- **Lecture** : `CParameters::ParametersRead()`
- **Update check** : `CParameters::Cyclic()` (timestamp comparaison)
- **Live params** : RISK, DAY_MAXLOSS, WEEK_MAXLOSS, NEWS, OFF days, etc.
- **Sans recompil** : Modification fichier texte → EA réagit au tick suivant

### 2. Strategy.mqh (⭐ Core Logic)
- **Détection** : Appelle `CheckATRCompression()`, `CheckIBS()` selon signal
- **Gestion** : `ApplyTimeoutClose()` (15 min kill switch), `ApplyEMATrailingClose()`
- **Verrouillage** : Une seule position par jour (`m_LockedDay`)
- **Persistance** : Sauvegarde détections dans fichier état

### 3. Broker.mqh (⭐ Order Execution)
- **Dispatch** : `SendOrder()` bascule MARKET/STOP/LIMIT
- **Entry modes** : MARKET (immédiat), STOP (au breakout), LIMIT (prix ciblé)
- **Slippage** : Bascule auto STOP→MARKET si slippage > InpMaxSlippagePts

### 4. Money.mqh (⭐ Risk Management)
- **Lot size** : Basé sur `InpRiskPercent` du capital
- **Daily/Weekly** : Vérifie max loss limites → bloque si dépassé
- **Fallback** : Si calcul échoue, utilise MinLot avec risque fallback

### 5. Context.mqh (⭐ Market Monitoring)
- **Market open** : Détecte fermeture marché
- **NewCandle** : Flag sur chaque nouvelle M5 bougie
- **Broker check** : Permissions auto-trading activées?
- **Network** : Connection au serveur broker

---

## 📈 EXEMPLE FLUX COMPLET (Trade BUY Razor)

```
Session 16:45 (MT5) - Nasdaq open

OnTick() @ 16:45
 ├─ CStrategy.Cyclic()
 │   ├─ CheckATRCompression()
 │   │   └─ ATR M5 (16:30-16:45) < ATR M5 (15:00-15:30)?
 │   │       └─ OUI → m_BuyReady = true ✅
 │   │
 │   └─ if (NewCandle && m_BuyReady && !IsPositionOpenedToday)
 │       └─ OneBUYDetected = true
 │
 ├─ if (OneBUYDetected)
 │   ├─ CMoney.CalculateLotSize(risk=1%) → lot = X
 │   ├─ FindStopRazor(i_trend=Bull) → SL = breakout_low - offset
 │   ├─ CDatas.SetData(detection_id, struct_strategy)
 │   │   └─ WriteFile() → persiste détection
 │   │
 │   └─ CBroker.SendOrder()
 │       ├─ if (InpEntryMode == eEM_Market)
 │       │   └─ OrderBUYMARKET() @ ask price
 │       ├─ if (InpEntryMode == eEM_Stop)
 │       │   └─ OrderBUYSTOP() @ breakout high + offset
 │       └─ if (success)
 │           └─ CDatas.SetTicket(detection_id, ticket) → persiste ticket
 │
 └─ POSITION OUVERTE ✅

OnTick() @ 16:47-17:02 (Position running)
 ├─ CStrategy.Cyclic()
 │   ├─ ApplyTimeoutClose()
 │   │   └─ if (time_since_entry > 15 min && RR < InpMinRR)
 │   │       └─ CBroker.ClosePosition() → EXIT!
 │   │
 │   └─ ApplyEMATrailingClose()
 │       └─ if (Price_M5 close < EMA20_BUY)
 │           └─ CBroker.ClosePosition() → EXIT!
 │
 └─ Position gérée par Trailing EMA ✅

OnTick() @ 22:00 (Close time)
 ├─ if (time_now >= "22:00")
 │   └─ ApplyForcedClose()
 │       └─ CBroker.ClosePosition() → FORCED EXIT ✅
 │
 └─ End of day
```

---

## 🎓 CONCLUSION

Le projet **Razor M5** est une architecture **multi-niveaux** avec:

✅ **Flexibilité** : Paramètres live-tuning via PARAM.dta  
✅ **Modularité** : Séparation clair (Strategy / Broker / Money / Context)  
✅ **Persistance** : État sauvegardé entre appels (fichiers .txt)  
✅ **Sécurité** : Money management strict (daily/weekly limits)  
✅ **Asymétrie** : Filtres BUY ≠ filtres SELL (edge statistique)  
✅ **Version control** : ante_razor archive pour rollback  

**Point clé** : L'EA est **production-ready** et la version Razor M5 (V3) est **ACTIVE** — avant_razor est une sauvegarde archivée.
