# 📋 QUICK REFERENCE - Fichiers Principaux & Rôles

## 🗂️ Structure complète du répertoire principal

```
/home/david/.mt5/drive_c/Program Files/MetaTrader 5/MQL5/Include/BB_ADX_EXPERT/
│
├─ 📄 FICHIERS DE DOCUMENTATION (Créés pour clarification)
│  ├─ README.md                      [Prologue stratégie + architecture]
│  ├─ ANALYSE_STRUCTURE.md           [Vue d'ensemble complète]
│  ├─ GUIDE_PARAM_DTA.md             [Système config live tuning]
│  ├─ ARCHITECTURE_COMPLETE.md       [Diagrammes flowcharts]
│  └─ CAS_USAGE_PRATIQUES.md         [11 cas d'usage concrets]
│
├─ 🔧 FICHIERS CORE (Production)
│  │
│  ├─ Type.mqh                       [Enums, structures partagées]
│  │   └─ Définit: ENUM_TREND, ENUM_LOG_LEVEL, STRUCT_STRATEGY, etc.
│  │
│  ├─ Tools.mqh                      [Utilitaires génériques]
│  │   └─ Functions: Conversion strings, formatting, error handling
│  │
│  ├─ Log.mqh (class CLog)           [Gestion logs multi-niveaux]
│  │   └─ 5 levels: none/error/warning/info/debug
│  │
│  ├─ Alert.mqh (class CAlert)       [Alertes texte/son/notif]
│  │   └─ Notifications utilisateur
│  │
│  ├─ Parameters.mqh (class CParameters) ⭐ CLEF
│  │   └─ Lecteur PARAM.dta (configuration live)
│  │   └─ Détecte changements (timestamp checking)
│  │   └─ Structures: m_News[], m_Risk, m_MaxDayLoss, etc.
│  │
│  ├─ Context.mqh (class CContext)   [États du système]
│  │   └─ Marché ouvert? Broker OK? Terminal OK? Nouvelle bougie?
│  │
│  ├─ Money.mqh (class CMoney)       [Risk management]
│  │   └─ Calcul lot size, vérification daily/weekly max loss
│  │
│  ├─ DST.mqh                        [Configuration NASDAQ]
│  │   └─ Sessions, horaires, filtres (market-specific)
│  │
│  ├─ Visu.mqh                       [Affichage graphique]
│  │   └─ Display prix, SL, TP, état du robot
│  │
│  ├─ Monitoring.mqh                 [Surveillance pré-strategy]
│  │   └─ Vérifications finales avant d'exécuter stratégie
│  │
│  ├─ Datas.mqh (class CDatas)       [Persistance état]
│  │   └─ Lit/écrit OPR_M5.txt (recovery après crash)
│  │
│  ├─ Strategy.mqh (class CStrategy) ⭐ CLEF
│  │   └─ Détection ORB (ATR compression BUY / IBS SELL)
│  │   └─ Gestion positions (Timeout 15min, EMA Trailing)
│  │   └─ Verrouillage 1 position/jour
│  │
│  ├─ Broker.mqh (class CBroker)     ⭐ CLEF
│  │   └─ Envoi ordres (BUY/SELL MARKET/STOP/LIMIT)
│  │   └─ Dynamique slippage checking (bascule STOP→MARKET)
│  │
│  ├─ BB_ADX_expert.mqh              ⭐ POINT D'ENTRÉE
│  │   └─ Inputs configuration (7 groupes pour backtesting)
│  │   └─ OnInit() / OnTick() / OnDeinit() orchestration
│  │   └─ Instances globales: CLog, CAlert, CParameters, etc.
│  │
│  └─ BB_ADX_expert.mq5              [Fichier compilable]
│      └─ À compiler dans MetaEditor (fichier_expert/)
│
├─ 📁 SOUS-DOSSIERS
│  ├─ avant_razor/                   [Archive V1/V2]
│  │   └─ Copie complète code avant Razor M5 (NE PAS UTILISER)
│  │
│  ├─ before/                        [Archive historique]
│  │   └─ Version antérieure (avant .hpp files)
│  │
│  ├─ sba/                           [Prototype SBA]
│  │   └─ Versioning alternatif (R&D, pas production)
│  │
│  ├─ IA/                            [Prototypes C++]
│  │   ├─ Prototype.hpp              [Tests algo]
│  │   ├─ OPR_hpp/                   [Versioning C++]
│  │   ├─ OPR_mqh/                   [Conversion MQL5]
│  │   └─ Originel/                  [Version initiale]
│  │
│  ├─ razor-m5-v3-files/             [Razor M5 V3]
│  │   └─ Fichiers core actuels
│  │
│  ├─ test_optimisation_python/      [Python backtest]
│  │   └─ Outils de backtesting externes
│  │
│  └─ z/                             [Dump temporaire]
│      └─ Fichiers en transit
│
└─ 📁 FICHIERS EXTERNES (gérés par MT5)
   ├─ ~/.mt5/.../MQL5/Files/
   │  └─ OPR_M5.txt                  [État positions - CDatas]
   │
   └─ ~/.mt5/.../config/ (ou racine terminal)
      └─ PARAM.dta                   [Configuration live]
```

---

## 🎯 Les 5 Fichiers CRITIQUES

### 1️⃣ **BB_ADX_expert.mqh** (Point d'entrée)
```
Rôle         : Orchestration principale
Responsables : OnInit(), OnTick(), OnDeinit()
Contient     : 7 groupes d'inputs (backtesting)
Instances    : Crée toutes classes globales

Flux:
  OnInit() → Config all classes
  OnTick() → Call Cyclic() pour chaque classe en séquence
  OnDeinit() → Cleanup
```

### 2️⃣ **Parameters.mqh** (Système config live)
```
Classe       : CParameters
Rôle         : Lecteur PARAM.dta
Refresh      : OnTick() détecte timestamp change
Structures   : m_News[], m_Risk, m_MaxDayLoss, m_TradingStartDay, etc.

Import:
  Fichier texte PARAM.dta
  (définit: NEWS, RISK, DAY_MAXLOSS, OFF, DAY_START, etc.)

Export:
  Getter methods pour accéder valeurs live
  GetRisk(), GetMaxDayLoss(), IsNewsActive(), etc.
```

### 3️⃣ **Strategy.mqh** (Cœur détection)
```
Classe       : CStrategy
Rôle         : Détection ORB + gestion positions
Méthodes     : 
  - CheckATRCompression()     [Filtre BUY]
  - CheckIBS()                [Filtre SELL]
  - ApplyTimeoutClose()       [Kill Switch 15 min]
  - ApplyEMATrailingClose()   [Trailing EMA]
  - IsPositionOpenedToday()   [Lock 1pos/jour]

Dépendances  : Datas.mqh (persistance)
```

### 4️⃣ **Broker.mqh** (Exécution ordres)
```
Classe       : CBroker
Rôle         : Envoi ordres BUY/SELL
Modes        : MARKET, STOP, LIMIT
Smarts       : Détecte slippage > max → bascule STOP→MARKET

Méthodes:
  - SendOrder()              [Main dispatch]
  - OrderBUYMARKET()         [Achat immédiat]
  - OrderSELLMARKET()        [Vente immédiate]
  - OrderBUYSTOP()           [Achat au breakout]
  - OrderSELLSTOP()          [Vente au breakdown]
  - ClosePosition()          [Fermeture]
```

### 5️⃣ **Datas.mqh** (Persistance état)
```
Classe       : CDatas
Rôle         : Sauvegarde positions/détections
Fichier      : OPR_M5.txt (MQL5/Files/)

Cycle:
  OnInit()    → ReadFile() [Recover crashed state]
  OnTick()    → WriteFile() [Persist changes]
  OnDeinit()  → WriteFile() [Final flush]

Utilité:
  ✓ Crash recovery
  ✓ Multi-symbol support (1 file par symbole)
  ✓ Audit trail
```

---

## 📊 Dépendances Include (Ordre chargement)

```
1. Type.mqh                          [BASE - Used by all]
2. Tools.mqh, Log.mqh, Alert.mqh    [UTILITIES]
3. Parameters.mqh, Context.mqh      [CONFIG & MONITORING]
4. Money.mqh, Visu.mqh              [CALCS & DISPLAY]
5. Datas.mqh, DST.mqh               [PERSISTENCE & MARKET CONFIG]
6. Strategy.mqh, Broker.mqh         [CORE LOGIC]
7. Monitoring.mqh                   [FINAL CHECKS]
```

**Hierarquie d'exécution OnTick()**:
```
OnTick()
├─ Log.Cyclic()
├─ Parameters.Cyclic()    ◄─ LIVE TUNING (PARAM.dta)
├─ Context.Cyclic()
├─ Money.Cyclic()
├─ Strategy.Cyclic()      ◄─ MAIN LOGIC
│  ├─ Datas.SetData()
│  └─ Broker.SendOrder()
├─ Monitoring.Cyclic()
└─ Visu.Cyclic()
```

---

## 🔌 Intégrations Externes

### Fichier: PARAM.dta
```
Format      : Plain text (UTF-8)
Location    : Terminal MT5 root / config folder
Access      : READ-ONLY par EA (user edits)
Refresh     : Auto (timestamp change detection)

Contenu :
  NEWS;date;heure;impact;buffer
  DAY_START;heure
  DAY_END;heure
  RISK;valeur
  DAY_MAXLOSS;valeur
  WEEK_MAXLOSS;valeur
  TRAILING;pts
  OFF;date
  DAY_CUT;heure
  GO / STOP
  SIMU;0/1
  LOG;niveau
  ALERT;txt;son;notif
  VISU;size

Usage:
  └─ CParameters::ParametersRead() → Parse
     └─ CParameters::Cyclic() → Reload on change
```

### Fichier: OPR_M5.txt
```
Format      : Structured (semicolon-delimited)
Location    : ~/MQL5/Files/
Access      : READ-WRITE par CDatas
Ownership   : One file per <strategy>_<timeframe>

Contenu :
  Detection;Ticket;Trend;EntryPrice;SL;TP;Time;Timeout;Risk;RR;Mode;SLMode;Offset;Slippage

Usage:
  └─ CDatas::ReadFile()  [OnInit - recovery]
  └─ CDatas::WriteFile() [OnTick + OnDeinit - persist]
```

---

## 📈 Flux Complet: De la Détection à l'Exécution

```
CParameters::Cyclic()
  └─ PARAM.dta reloaded (if changed)
     └─ RISK, DAY_MAXLOSS, etc updated

CStrategy::Cyclic()
  ├─ NewCandle detected?
  ├─ CheckATRCompression() / CheckIBS()
  │   └─ Signal detected?
  │       └─ m_BuyReady / m_SellReady = true
  │
  ├─ IsPositionOpenedToday()?
  │   └─ NO → Proceed
  │   └─ YES → Skip
  │
  ├─ FindStopRazor() → SL price
  ├─ CDatas.SetData(struct) → Persist
  └─ SendOrder = true

CBroker::SendOrder()
  ├─ Dispatch sur InpEntryMode
  │   ├─ MARKET → Exécution immédiate
  │   ├─ STOP → Au breakout
  │   └─ LIMIT → Au prix cible
  │
  ├─ Check slippage
  │   └─ if > max → Bascule STOP→MARKET
  │
  └─ Ticket #12345 retourné

CDatas.SetTicket()
  └─ OPR_M5.txt updated
     └─ Ticket persisté

Position ouverte ✅
```

---

## 🚨 Erreurs Courantes & Diagnostics

| Symptôme | Cause | Fix |
|----------|-------|-----|
| EA freeze | PARAM.dta "STOP" | Ajouter "GO" |
| Pas de trade | ATR pas assez bas (BUY) | Vérifier ATR_M5 historique |
| Trades perdent | Kill Switch pas actif | Vérifier InpTimeoutMin = 15 |
| Max loss pas respecté | CMoney::Cyclic() pas appelé | Check OnTick() order |
| PARAM.dta ignoré | Fichier pas trouvé | Check location & rights |
| Param change lent | Timestamp pas détecté | Restart EA |

---

## 📚 Fichiers Documention Détaillée

Pour approfondissements:

| Document | Contenu |
|----------|---------|
| [ANALYSE_STRUCTURE.md](ANALYSE_STRUCTURE.md) | Architecture complète + flux |
| [GUIDE_PARAM_DTA.md](GUIDE_PARAM_DTA.md) | Système config détaillé + parsing |
| [ARCHITECTURE_COMPLETE.md](ARCHITECTURE_COMPLETE.md) | Diagrammes flowcharts + UML |
| [CAS_USAGE_PRATIQUES.md](CAS_USAGE_PRATIQUES.md) | 11 scénarios réels + solutions |
| [README.md](README.md) | Prologue stratégie historique |

---

## ✅ Checklist Compréhension Complète

- [ ] Lis README.md (contexte historique)
- [ ] Lis ANALYSE_STRUCTURE.md (architecture)
- [ ] Lis GUIDE_PARAM_DTA.md (config system)
- [ ] Lis ARCHITECTURE_COMPLETE.md (diagrammes)
- [ ] Explore CAS_USAGE_PRATIQUES.md (concret)
- [ ] Lis BB_ADX_expert.mqh (point d'entrée)
- [ ] Lis Parameters.mqh (config live)
- [ ] Lis Strategy.mqh (détection core)
- [ ] Lis Broker.mqh (exécution)
- [ ] Lis Datas.mqh (persistance)
- [ ] Trace un OnTick() complet sur papier
- [ ] Crée un PARAM.dta de test

**Niveau maître**: Pouvoir expliquer chaque classe + son OnTick() sequencing

---

**Dernière update**: 2026-07-06  
**Version EA**: Razor M5 (V3) ✅  
**État**: Production ready
