# 🏗️ STRUCTURE HIÉRARCHIQUE COMPLÈTE - Razor M5 EA

## 📊 Diagram: Arborescence Include Hierarchy

```
┌────────────────────────────────────────────────────────────────┐
│  BB_ADX_expert.mqh (Point d'entrée)                            │
│  - Inputs configuration (7 groupes pour backtesting)           │
│  - OnInit() / OnTick() / OnDeinit()                            │
└─────────────────────┬──────────────────────────────────────────┘
                      │
        ┌─────────────┼─────────────┬─────────────┐
        │             │             │             │
        ▼             ▼             ▼             ▼
    ┌────────┐  ┌──────────┐  ┌─────────────┐  ┌──────────┐
    │ Type.mqh       │ Tools.mqh    │ Log.mqh     │ Alert.mqh │
    ├────────────────┤ [Utilities]  │ [CLog]      │ [CAlert] │
    │ Enums:         │             │             │          │
    │ - ENUM_TREND   │ Formating   │ 5 levels:   │ Types:   │
    │ - ENUM_TREND   │ - Strings   │ - aucun     │ - Text   │
    │ - ENUM_LOG_LVL │ - Numbers   │ - error     │ - Sound  │
    │ - ENUM_ENTRY   │ - Errors    │ - warning   │ - Notif  │
    │ - ENUM_SL_MODE │            │ - info      │          │
    │                │            │ - debug     │          │
    │ Structs:       │            │            │          │
    │ - STRUCT_NEWS  │            │            │          │
    │ - STRUCT_STR.. │            │            │          │
    └────────────────┘ └──────────┘ └─────────────┘ └──────────┘
          ▲
          │
          └─ Inclus par tous les autres fichiers
              (Types globaux partagés)

                      │
        ┌─────────────┼─────────────┬──────────────┐
        │             │             │              │
        ▼             ▼             ▼              ▼
  ┌────────────┐ ┌──────────────┐ ┌────────────┐ ┌──────────────┐
  │Parameters │ │ Context.mqh  │ │ Money.mqh  │ │ Monitoring.mqh
  │   .mqh    │ │  [CContext]  │ │ [CMoney]   │ │ (Pre-flight)
  │[CParameters]                 │            │
  │           │ Market states: │ Lot calc:  │ Checks:
  │PARAM.dta  │ - open/close  │ - minLot   │ - News?
  │reader:    │ - broker OK   │ - maxLot   │ - Session?
  │ - NEWS    │ - terminal OK │ - RiskPct  │ - Ready?
  │ - RISK    │ - network OK  │ - DayLoss  │
  │ - MAXLOSS │ - newCandle() │ - WeekLoss │
  │ - OFF     │               │ - Trailing │
  │ - CUT     │               │            │
  │ - SIMU    │ Dependencies: │            │
  │ - LOG     │ - DST.mqh     │            │
  │ - ALERT   │   (config)    │            │
  │ - VISU    │               │            │
  │           │               │            │
  └────────────┘ └──────────────┘ └────────────┘ └──────────────┘
       ▲              ▲                              ▲
       │              │                              │
       └──────┬───────┴──────────────────┬───────────┘
              │                         │
              ▼                         ▼
         ┌────────────┐          ┌──────────────┐
         │  DST.mqh   │          │  Visu.mqh    │
         │ (Config)   │          │ (Display)    │
         │            │          │              │
         │ - Market   │          │ - Chart      │
         │   settings │          │   objects    │
         │ - Sessions │          │ - Info panel │
         │ - Horaires │          │ - Prices     │
         │ - Filters  │          │ - Entry/SL   │
         │   exclude  │          │              │
         │            │          │              │
         └────────────┘ └──────────────┘
              ▲              ▲
              │              │
              └──────┬───────┘
                     │
         ┌───────────┼───────────┐
         │           │           │
         ▼           ▼           ▼
   ┌──────────┐ ┌────────────┐ ┌─────────────┐
   │Datas.mqh │ │Strategy.mqh│ │ Broker.mqh  │
   │[CDatas]  │ │[CStrategy] │ │  [CBroker]  │
   │          │ │            │ │             │
   │Persist:  │ │Detection:  │ │Execution:   │
   │- PosFile │ │ - ATR Comp │ │ - BUY/SELL  │
   │- Detection│ │ - IBS Check │ - MARKET    │
   │- Tickets │ │            │ │ - STOP      │
   │          │ │Management: │ │ - LIMIT     │
   │Read/Write│ │ - Timeout  │ │ - Dynamic   │
   │  cycle   │ │   (15min)  │ │   slippage  │
   │          │ │ - EMA      │ │   basculing │
   │  Files:  │ │   Trailing │ │ - ClosePos  │
   │ OPR_M5   │ │ - 1pos/day │ │ - DeleteOrds│
   │  .txt    │ │ - NewCandle│ │             │
   │          │ │            │ │ Includes:   │
   │          │ │Handles:    │ │ - Strategy  │
   │          │ │ - ATR M5   │ │   struct    │
   │          │ │ - EMA Buy  │ │             │
   │          │ │ - EMA Sell │ │             │
   │          │ │ - EMA20    │ │             │
   │          │ │ - EMA50    │ │             │
   │          │ │ - SuperTr  │ │             │
   │          │ │   (V1/V2)  │ │             │
   │          │ │            │ │             │
   └──────────┘ └────────────┘ └─────────────┘
       ▲             ▲              ▲
       │             │              │
       └─────┬───────┴──────┬───────┘
             │              │
             ▼              ▼
      ┌─────────────────────────────────────┐
      │  MAIN LOOP (BB_ADX_expert.mqh)      │
      │                                     │
      │  OnTick() sequencing:               │
      │  1. CLog::Cyclic()                  │
      │  2. CParameters::Cyclic() ◄─ Reads  │
      │  3. CContext::Cyclic()              │   PARAM.dta
      │  4. CMoney::Cyclic()                │
      │  5. CStrategy::Cyclic() ◄─ Core     │
      │  6. CMonitoring::Cyclic()           │
      │  7. CVisu::Cyclic()                 │
      │                                     │
      └─────────────────────────────────────┘
```

---

## 🔌 DATA FLOW: Signal Détection → Exécution Ordre

```
┌──────────────────────────────────────────────────────────────┐
│                     OnTick() MAIN LOOP                       │
└──────────────────────────────────────────────────────────────┘
                            │
                            ▼
                ┌─────────────────────────┐
                │ CParameters::Cyclic()   │
                │ (PARAM.dta live reload) │
                └────────────┬────────────┘
                             │
                ┌────────────▼──────────────┐
                │  CContext::Cyclic()       │
                │  (Market states check)    │
                └────────────┬──────────────┘
                             │
                ┌────────────▼──────────────┐
                │  CMoney::Cyclic()         │
                │  (Daily/Weekly limits)    │
                └────────────┬──────────────┘
                             │
                ┌────────────▼─────────────────────────────────┐
                │  CStrategy::Cyclic()  (CORE)                │
                │                                             │
                │  1. NewCandle detected?                     │
                │     ├─ NO  → return (wait next bar)         │
                │     └─ YES ▼                                │
                │                                             │
                │  2. Robot running?                          │
                │     ├─ STOP signal from PARAM.dta           │
                │     └─ NO  → freeze (close if needed)       │
                │                                             │
                │  3. Session valid?                          │
                │     ├─ DAY_START passed?                    │
                │     ├─ DAY_END reached?                     │
                │     └─ OFF day?                             │
                │                                             │
                │  4. Detection logic:                        │
                │     ├─ if (Signal == BUY):                  │
                │     │    └─ CheckATRCompression()           │
                │     │        └─ ATR_M5[16:30-16:45]?        │
                │     │                                       │
                │     └─ if (Signal == SELL):                 │
                │          └─ CheckIBS()                      │
                │              └─ IBS_previous > 0.8?         │
                │                                             │
                │  5. Already opened today?                   │
                │     ├─ YES (m_LockedDay set) → NO entry     │
                │     └─ NO  → PROCEED                        │
                │                                             │
                │  6. Position management:                    │
                │     ├─ ApplyTimeoutClose()                  │
                │     │   └─ if (time > 15 min && RR < min)   │
                │     │       └─ EXIT ✅                      │
                │     │                                       │
                │     └─ ApplyEMATrailingClose()              │
                │         └─ if (price < EMA_trailing)        │
                │             └─ EXIT ✅                      │
                │                                             │
                │  7. New entry detected:                     │
                │     ├─ FindStopRazor() → calc SL            │
                │     ├─ CDatas.SetData() → persist struct    │
                │     └─ SendOrder flag = TRUE                │
                │                                             │
                └────────┬───────────────────────────────────┘
                         │
                ┌────────▼─────────────────────┐
                │  CBroker::SendOrder()        │
                │  if (SendOrder == TRUE)      │
                │                              │
                │  Dispatch sur Entry Mode:    │
                │  ├─ MARKET → immediate exe   │
                │  ├─ STOP   → at breakout     │
                │  └─ LIMIT  → at price        │
                │                              │
                │  Includes slippage check:    │
                │  ├─ if slip > max           │
                │  └─ Bascule STOP → MARKET    │
                │                              │
                │  Result:                     │
                │  └─ Ticket = order #         │
                │                              │
                └────────┬────────────────────┘
                         │
                ┌────────▼────────────────────┐
                │ CDatas.SetTicket()          │
                │ (Persist ticket number)     │
                │ WriteFile()                 │
                │ OPR_M5.txt updated          │
                │                             │
                └────────┬────────────────────┘
                         │
                ┌────────▼────────────────────┐
                │ CMonitoring::Cyclic()       │
                │ Final status checks         │
                │                             │
                └────────┬────────────────────┘
                         │
                ┌────────▼────────────────────┐
                │ CVisu::Cyclic()             │
                │ Update chart display        │
                │ Show entry/SL/TP/state     │
                │                             │
                └────────┬────────────────────┘
                         │
                         ▼
                   ┌──────────────┐
                   │ END OnTick() │
                   │  (wait next) │
                   └──────────────┘
```

---

## 📁 Fichiers Persistance & Configuration

```
┌─────────────────────────────────────────────────────────────┐
│ FICHIER CONFIGURATION : PARAM.dta                          │
├─────────────────────────────────────────────────────────────┤
│ Format: Plain text (UTF-8)                                 │
│ Location: MetaTrader terminal root or config folder        │
│ Access: READ-ONLY par EA (live tuning)                     │
│ Refresh: Détecté via timestamp (automatic reload)          │
│                                                             │
│ Contenu:                                                    │
│  NEWS;date;heure;impact;buffer                             │
│  DAY_START;heure                                           │
│  DAY_END;heure                                             │
│  RISK;valeur                                               │
│  DAY_MAXLOSS;valeur                                        │
│  WEEK_MAXLOSS;valeur                                       │
│  TRAILING;pts                                              │
│  STOP / GO                                                 │
│  SIMU;0/1                                                  │
│  LOG;niveau                                                │
│  ALERT;texte;son;notif                                     │
│  VISU;taille                                               │
│  OFF;date                                                  │
│  DAY_CUT;heure                                             │
│  ALL_CUT;date;heure                                        │
└─────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────┐
│ FICHIER PERSISTANCE : OPR_M5.txt (CDatas)                  │
├─────────────────────────────────────────────────────────────┤
│ Format: Structured data (semicolon-delimited)              │
│ Location: ~/.mt5/.../MQL5/Files/                           │
│ Access: READ-WRITE par EA (state persistence)              │
│ Scope: One file per <strategy_name>_<timeframe>            │
│                                                             │
│ Purpose:                                                    │
│  - Persist open detections/positions                       │
│  - Recover after EA restart/crash                          │
│  - Track ticket numbers and entry prices                   │
│                                                             │
│ Content per line:                                          │
│  <DetectionID>;<Ticket>;<Trend>;<EntryPrice>;<SL>;<TP>...  │
│                                                             │
│ Lifecycle:                                                  │
│  - OnInit()    : ReadFile() (load previous state)           │
│  - OnTick()    : WriteFile() (persist changes)              │
│  - OnDeinit()  : WriteFile() (flush final)                  │
└─────────────────────────────────────────────────────────────┘
```

---

## 🎛️ Inputs de Backtesting (BB_ADX_expert.mqh)

```
┌─ Group [--- STRATEGIE: VERSION ---]
│  └─ InpStrategyVersion (enum: V1/V2/Razor) ◄─ ACTIVE = Razor
│
├─ Group [--- GESTION DU RISQUE ---]
│  ├─ InpRiskPercent = 1.0 (% du capital)
│  └─ InpMinRR = 0.5 (RR minimum avant timeout)
│
├─ Group [--- CONFIGURATION DES FILTRES ---]
│  ├─ InpAtrPeriod = 14 (période ATR M5, filtre BUY)
│  └─ InpIbsThreshold = 0.8 (IBS previous, filtre SELL)
│
├─ Group [--- MODES EXECUTION ---]
│  ├─ InpEntryMode (enum: MARKET/STOP/LIMIT)
│  ├─ InpSLMode (enum: Breakout candle)
│  ├─ InpBreakoutOffset = 1.0 (points)
│  ├─ InpMaxSlippagePts = 5.0 (slippage tolerance)
│  └─ InpLimitExpiryMin = 10 (LIMIT order expiry)
│
├─ Group [--- LOGIQUE DE SORTIE ---]
│  ├─ InpTimeoutMin = 15 (Kill Switch timer)
│  ├─ InpEmaBuyPeriod = 20 (EMA M5 BUY trailing)
│  └─ InpEmaSellPeriod = 9 (EMA M5 SELL trailing)
│
├─ Group [--- OPENING RANGE BREAKOUT ---]
│  ├─ InpORB_Start = "16:30" (ORB window start)
│  ├─ InpORB_Session = "16:45" (Session trading start)
│  ├─ InpORB_End = "18:30" (Session trading end)
│  └─ InpORB_Close = "22:00" (Forced position close)
│
└─ Legacy (V1/V2 only, ignored in Razor):
   ├─ K_TP_Override, K_BE_Override, K_SL_Type
   ├─ K_CStrat_EMA_TF, K_CStrat_ST_TF
   └─ (etc...)
```

---

## 🔗 Relation: Inputs ↔ PARAM.dta ↔ Runtime

```
┌──────────────────────────────────────┐
│ INPUTS (Backtesting & Strategy)      │
│ (Définis dans BB_ADX_expert.mqh)     │
├──────────────────────────────────────┤
│ InpRiskPercent = 1.0 (défaut)        │
│ InpTimeoutMin = 15                   │
│ InpEmaBuyPeriod = 20                 │
│ (etc...)                              │
└────────────┬─────────────────────────┘
             │
             ├─ BACKTEST MODE
             │  └─ Inputs lus une seule fois
             │     └─ Stratégie utilise ces valeurs
             │
             └─ LIVE MODE
                └─ OnTick():
                   ├─ Lire PARAM.dta
                   └─ Override inputs si key présente
                      └─ Example:
                         ├─ Input: InpRiskPercent = 1.0
                         ├─ PARAM.dta: RISK;1.5
                         └─ Runtime: Utiliser 1.5
                            (peut être changé sans recompil)

┌──────────────────────────────────────┐
│ PARAM.DTA (Configuration Live)        │
├──────────────────────────────────────┤
│ RISK;1.5 ◄─ Override InpRiskPercent  │
│ DAY_MAXLOSS;2.0                      │
│ TRAILING;20                          │
│ GO / STOP ◄─ Robot ON/OFF            │
│ (etc...)                              │
└────────────┬─────────────────────────┘
             │
             └─ LIVE TRADING
                └─ CParameters::Cyclic()
                   └─ FileModificationTime changed?
                      └─ Relire & appliquer
                         └─ Next OnTick() utilise values
```

---

## 📊 Class Dependencies Graph

```
         ┌──────────────────────────┐
         │   GLOBAL INSTANCES       │
         │ (dans BB_ADX_expert.mqh) │
         └──────────────────────────┘
                 │
    ┌────────────┼────────────┬──────────────┐
    │            │            │              │
    ▼            ▼            ▼              ▼
┌────────┐ ┌────────┐ ┌────────┐ ┌──────────────┐
│ CLog   │ │ CAlert │ │CContext│ │ CMonitoring  │
│ m_Log  │ │m_Alert │ │m_Ctxt  │ │   m_Monitor  │
└────────┘ └────────┘ └────────┘ └──────────────┘
    ▲            ▲            ▲              ▲
    │            │            │              │
    └────────────┴────────────┴──────────────┘
                 │
         ┌───────┼───────┐
         │       │       │
         ▼       ▼       ▼
    ┌─────────────────────────────┐
    │  CParameters m_Parameters   │
    │  (Lecture PARAM.dta)        │
    └─────────────────────────────┘
         │
         ▼
    ┌─────────────────────────────┐
    │  CMoney m_Money             │
    │  (Lot, maxloss)             │
    └─────────────────────────────┘
         │
         ├────────────────────────────┬────────────────────┐
         │                            │                    │
         ▼                            ▼                    ▼
    ┌──────────┐              ┌────────────┐        ┌─────────────┐
    │ CStrategy│◄─────────────│ CBroker    │◄───────│ CVisu       │
    │ m_Strat  │ Use          │ m_Broker   │ Info   │ m_Visu      │
    │          │ (trade data) │            │        │             │
    │   ▼      │              │   ▼        │        │   ▼         │
    │ CDatas   │              │ Sends      │        │ Displays    │
    │ m_Datas  │              │ Orders     │        │ on Chart    │
    └──────────┘              └────────────┘        └─────────────┘
         │
         └─ Persist
            OPR_M5.txt
```

---

## 🎯 Event Lifecycle: Complet

```
STARTUP:
├─ EA loaded into MetaTrader
├─ OnInit()
│  ├─ CLog.Config()
│  ├─ CParameters.ParametersRead() ◄─ Reads PARAM.dta FIRST TIME
│  ├─ CContext.Config()
│  ├─ CMoney.Config()
│  ├─ CStrategy.Config()
│  │   └─ CDatas.Config() ◄─ Reads OPR_M5.txt (prev state)
│  ├─ CBroker initialized
│  └─ CVisu.Config()
│
RUNNING (Every tick):
├─ OnTick()
│  ├─ CLog.Cyclic()
│  ├─ CParameters.Cyclic() ◄─ Check PARAM.dta for changes
│  ├─ CContext.Cyclic()
│  ├─ CMoney.Cyclic()
│  ├─ CStrategy.Cyclic() (Main logic)
│  │  ├─ CheckATRCompression() / CheckIBS()
│  │  ├─ ApplyTimeoutClose() / ApplyEMATrailingClose()
│  │  ├─ CDatas.SetData() ◄─ Persist if new detection
│  │  └─ CBroker.SendOrder() ◄─ Execute if ready
│  │      └─ CDatas.SetTicket() ◄─ Update ticket
│  │
│  ├─ CMonitoring.Cyclic()
│  └─ CVisu.Cyclic()
│
SHUTDOWN:
└─ OnDeinit()
   ├─ CDatas.End() ◄─ Final flush to OPR_M5.txt
   ├─ CStrategy.End()
   └─ (Log "EA stopped")
```

---

## 🔐 Summary: Files & Access Patterns

| File | Type | Access | Frequency | Owner |
|------|------|--------|-----------|-------|
| **PARAM.dta** | Config | READ-ONLY | Cyclic (on change) | User edited |
| **OPR_M5.txt** | State | READ-WRITE | OnTick + OnDeinit | CDatas class |
| **Inputs** | Config | READ | OnInit | Backtester UI |
| **Logs** | Output | WRITE | Cyclic | CLog class |
| **Alerts** | Output | WRITE | OnEvent | CAlert class |

---

## 📝 Notes

- **Razor M5** = Version 3 ACTIVE, avec Trailing EMA + Kill Switch
- **avant_razor** = Archive (V1/V2 code)
- **Parameters.mqh** = Bridge entre inputs/PARAM.dta/runtime
- **CDatas** = Persistance clé pour crash-recovery
- **Live tuning** = Modification PARAM.dta sans recompil ✅
