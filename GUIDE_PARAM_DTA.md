# 🔧 GUIDE TECHNIQUE : Fichiers PARAM.dta et Structures de Données

---

## 📌 FICHIERS PARAM.DTA : Localisation et Format

### Où sont stockés les fichiers PARAM.dta?

```
MetaTrader 5 (Windows)
  C:\Users\{username}\AppData\Roaming\MetaTrader 5\{BrokerName}\
  └─ PARAM.dta (recherché à la racine du terminal)

MetaTrader 5 (Linux/Wine — path du workspace)
  ~/.mt5/drive_c/Program Files/MetaTrader 5/MQL5/Include/BB_ADX_EXPERT/
  └─ PARAM.dta (peut aussi être cherché dans config folder)

Données persistance stratégie:
  ~/.mt5/drive_c/Program Files/MetaTrader 5/MQL5/Files/
  └─ OPR_M5.txt (ou <strategy_name>_<timeframe>.txt)
```

### Format brut du fichier (texte UTF-8)

**Exemple complet PARAM.dta** :

```
# Commentaires (optionnel)
NEWS;15/07/2026;14:30;3;120
NEWS;16/07/2026;16:00;2;90
DAY_START;16:45
DAY_END;22:00
OFF;17/07/2026
OFF;18/07/2026
DAY_CUT;20:30
RISK;1.5
DAY_MAXLOSS;2.0
WEEK_MAXLOSS;5.0
TRAILING;20
STOP
GO
SIMU;0
LOG;3
ALERT;1;1;1
VISU;2
```

---

## 📊 STRUCTURES DE DONNÉES (Type.mqh)

### 1. STRUCT_STRATEGY (Cœur du système)

```c
struct STRUCT_STRATEGY
{
    // Identification
    //----------------
    int         Detection;           // ID unique de la détection
    int         Ticket;              // Numéro d'ordre MT5
    
    // Signaux & prix
    //----------------
    ENUM_TREND  Trend;               // eBull ou eBear
    double      EntryPrice;          // Prix d'entrée effectif
    double      StopLoss;            // SL initial
    double      TakeProfit;          // TP (ou 0 si Razor)
    
    // Timing
    //-------
    datetime    DetectionTime;       // Quand détecté
    int         TimeoutMin;          // Minutes avant Kill Switch
    
    // Money management
    //------------------
    double      Risk;                // Risque en $
    double      RiskRatio;           // Ratio R/R
    double      MinRR;               // Minimum RR before timeout
    
    // Paramètres d'exécution
    //------------------------
    ENUM_ENTRY_MODE   EntryMode;     // MARKET / STOP / LIMIT
    ENUM_SL_MODE      SLMode;        // Placement du SL
    double      BreakoutOffset;      // Points anti-fausse cassure
    double      MaxSlippagePts;      // Slippage max toléré
};
```

### 2. STRUCT_NEWS

```c
struct STRUCT_NEWS
{
    datetime  Date;                  // Date du news
    uint      ImpactLevel;           // 0=none, 1=minor, 2=med, 3=major, 4=crit
    uint      SecurityBuffer;        // Secondes avant/après news
};
```

### 3. Structures pour Parameters.mqh

```c
struct STRUCT_DATETIME_VAL
{
    datetime  Value;                 // Valeur datetime
    bool      IsValid;               // Est-elle valide?
};

struct STRUCT_DOUBLE_VAL
{
    double    Value;                 // Valeur numérique
    bool      IsValid;               // Est-elle valide?
};

struct STRUCT_LOG_VAL
{
    ENUM_LOG_LEVEL LogLevel;         // Niveau (0-4)
    bool      IsValid;
};

struct STRUCT_ALERT_VAL
{
    bool      TextAlert;             // Alerte texte écran?
    bool      SoundAlert;            // Alerte sonore?
    bool      PushNotif;             // Notifications push?
};

struct STRUCT_VISU_VAL
{
    int       Size;                  // 1=petit, 2=moyen, 3=grand
    bool      IsValid;
};
```

---

## 🔍 PARSING DU PARAM.DTA (CParameters::ExtractData)

### Algorithme de lecture

```
1. Chercher fichier PARAM.dta
   └─ Si NOT found → Log warning, utiliser defaults

2. Pour chaque ligne du fichier:
   ├─ Si ligne vide ou commence par '#' → skip (commentaire)
   │
   ├─ Extraire KEY = StringGetChar avant premier ';'
   ├─ Splitter reste par ';' → array de values
   │
   └─ Dispatch sur KEY :
       ├─ "NEWS"           → ParseNews(values[])
       ├─ "DAY_START"      → m_TradingStartDay = ParseTime(values[0])
       ├─ "DAY_END"        → m_TradingEndDay = ParseTime(values[0])
       ├─ "DAY_CUT"        → m_EndPositionDay = ParseTime(values[0])
       ├─ "ALL_CUT"        → ADD to m_PositionClosure[]
       ├─ "OFF"            → ADD to m_OffDay[]
       ├─ "RISK"           → m_Risk.Value = StringToDouble(values[0])
       ├─ "DAY_MAXLOSS"    → m_MaxDayLoss.Value = StringToDouble(values[0])
       ├─ "WEEK_MAXLOSS"   → m_MaxWeekLoss.Value = StringToDouble(values[0])
       ├─ "TRAILING"       → m_TrailingStop.Value = StringToDouble(values[0])
       ├─ "SIMU"           → m_Simulation = (values[0]=="1")
       ├─ "GO"             → m_RobotRunning = true
       ├─ "STOP"           → m_RobotRunning = false
       ├─ "LOG"            → m_LogData.LogLevel = StringToInt(values[0])
       ├─ "ALERT"          → m_AlertData.TextAlert = ..., etc.
       └─ "VISU"           → m_VisuData.Size = StringToInt(values[0])

3. Validation
   └─ Tous les .IsValid flags sont-ils true?
       └─ Oui → Parse OK
       └─ Non → Log errors et utiliser defaults
```

### Erreurs de parsing courantes

```
❌ "NEWS;15-07-2026;14:30;3;120"   → Format date invalide (use jj/mm/aaaa)
❌ "DAY_START;16:45;extra"          → Trop de paramètres
❌ "RISK;1.5a"                      → Non-numérique
❌ "LOG;5"                          → Niveau inexistent (valid: 0-4)
❌ "ALERT;1;2"                      → Boolean invalide (use 0 ou 1)

✅ Tous les errors → WARNING log, utilise default value
```

---

## 🔄 FLUX COMPLET : Cycle de vie PARAM.DTA

### 1️⃣ ONIT - Initialisation

```c
bool CParameters::ParametersRead(void)
{
    // À appeler une fois dans OnInit() du robot
    
    // 1. Cherche PARAM.dta (location broker-spécifique)
    if (FileOpen(K_CParameters_FileName, FILE_READ | FILE_TXT) < 0)
    {
        Log(eL_Warning, "PARAM.dta not found, using defaults");
        RazParam();  // Init structures par défaut
        return true; // Pas critique
    }
    
    // 2. Lit lignes et charge structures
    while (!FileIsEnding())
    {
        string line = FileReadString();
        ParseLine(line);  // Dispatch sur clés
    }
    
    // 3. Valide et log
    ExtractData();       // Post-processing
    RobotAlive();        // Log état initial
    
    return true;
}
```

### 2️⃣ ONTICK - Live update

```c
void CParameters::Cyclic(void)
{
    // À appeler CHAQUE OnTick()
    
    // 1. Vérifier si fichier modifié (timestamp)
    uint current_time = GetFileModificationTime(K_CParameters_FileName);
    
    if (current_time != m_ModificationDate)
    {
        // 2. Fichier changé → relire
        ParametersRead();
        
        // 3. Log le changement
        Log(eL_Info, "PARAM.dta updated, new settings applied");
        m_LastCheck = TimeCurrent();
    }
    
    // 4. Vérifier évènements time-sensibles
    CheckNews(TimeCurrent());         // NEWS en cours?
    CheckOffDay(TimeCurrent());       // Jour OFF?
    CheckPositionClosure(TimeCurrent()); // CUT NOW?
}
```

### 3️⃣ ONDEINIT - Sauvegarde finale

```c
void CParameters::End(void)
{
    // À appeler dans OnDeinit()
    
    // Aucune sauvegarde — PARAM.dta est READ-ONLY
    // (Seule OUTPUT : logs de l'EA)
    
    Log(eL_Info, "EA stopped");
}
```

---

## 📋 INTEGRATION AVEC STRATEGY.MQH

### Comment Strategy.mqh utilise les paramètres live

```c
class CStrategy
{
    CParameters *m_Params;  // Pointeur vers instance globale
    
    void OnInit()
    {
        // ...
        m_InpRiskPercent = m_Params.GetRisk();      // Lit PARAM.dta live
        m_InpTimeoutMin = m_Params.GetTimeout();
        m_InpEmaBuyPeriod = m_Params.GetEmaBuyPeriod();
    }
    
    void OnTick()
    {
        // À chaque tick, re-vérifier les params
        
        // 1. RISK level peut avoir changé
        double current_risk = m_Params.GetRisk();
        if (current_risk != m_InpRiskPercent)
        {
            m_InpRiskPercent = current_risk;
            Log(eL_Info, "Risk updated to " + DoubleToString(current_risk));
        }
        
        // 2. Robot peut être gelé
        if (!m_Params.GetRobotRunning())
        {
            // STOP signal → freeze all new trades
            if (m_PositionOpened)
                ClosePosition();  // Close existing only
            return;  // Skip strategy
        }
        
        // 3. Mode simulation?
        if (m_Params.GetSimulation())
        {
            // SIMU mode → log only, no real orders
            LogTrade();
            return;
        }
        
        // 4. News event?
        if (m_Params.IsNewsActive())
        {
            // Danger → avoid trading
            return;
        }
        
        // 5. Off day?
        if (m_Params.IsOffDay())
        {
            return;  // Rest day
        }
        
        // 6. Proceed normally
        RunStrategy();
    }
};
```

---

## 💾 PERSISTANCE ÉTAT (CDatas.mqh)

### Fichier état : OPR_M5.txt

```
Location: ~/.mt5/drive_c/Program Files/MetaTrader 5/MQL5/Files/

Format :
Detection;Ticket;Trend;EntryPrice;SL;TP;DetectionTime;TimeoutMin;Risk;RR;EntryMode;SLMode;Offset;MaxSlippage
1;12345;1;15200.5;15185.2;15250.0;2026.07.06 16:45:30;15;0.5;1.25;1;1;1.0;5.0
2;0;0;0;0;0;0;0;0;0;0;0;0;0
...
```

### Opérations sur fichier état

```c
// Sauvegarde nouvelle détection
CDatas::SetData(int i_detection, STRUCT_STRATEGY &i_param)
{
    m_Detection[i_detection] = i_param;
    WriteFile();  // Flush à disque immédiat
}

// Mise à jour ticket (après exécution ordre)
CDatas::SetTicket(int i_detection, int i_ticket)
{
    m_Detection[i_detection].Ticket = i_ticket;
    WriteFile();  // Flush immédiat
}

// Clôture propre
CDatas::End()
{
    WriteFile();  // Flush final
}

// Redémarrage
CDatas::Config()
{
    ReadFile();  // Recharger état précédent
}
```

### Utilité de cet état persistant

```
✅ RESTART SAFE : Si EA crash et redémarre
   ├─ Retrouve détections déjà active
   ├─ Évite re-ouverture positions
   └─ Peut fermer proprement

✅ MULTI-SYMBOL : Plusieurs symboles sur même EA
   ├─ OPR_M5.txt (Nasdaq)
   ├─ SBA_H1.txt (autre symbole)
   └─ Chacun son state

✅ BACKTEST vs LIVE TUNING:
   ├─ Backtest lire inputs depuis UI
   ├─ Live trading lire depuis PARAM.dta
```

---

## 🎯 EXEMPLE COMPLET : Modification PARAM.dta Live

### Scénario : Augmenter RISK pendant trading

**Before** (PARAM.dta @ 14:00) :
```
RISK;1.0
DAY_MAXLOSS;2.0
```

**Modification** (14:15) :
```
RISK;1.5        ← CHANGÉ 1.0 → 1.5
DAY_MAXLOSS;2.0
```

**EA @ 14:16** (OnTick):
```
CParameters::Cyclic()
  ├─ FileModificationTime(PARAM.dta) = NOW
  ├─ m_ModificationDate = OLD (14:00)
  ├─ Détecte changement → ParametersRead()
  │   └─ ExtractData()
  │       └─ m_Risk.Value = 1.5 ✅
  │
  ├─ Log("PARAM.dta updated, Risk now 1.5%")
  │
  └─ CStrategy.OnTick()
      └─ m_InpRiskPercent = 1.5
          └─ Prochaines trades utiliseront 1.5%
```

**Impact immédiat** : Nouvelle trade ouverte après 14:16 utilise 1.5% ✅

---

## 🚨 ERREURS COURANTES & DEBUG

### Problem : EA ignore PARAM.dta changes

```
Cause 1: Fichier pas trouvé
  → Check location, log output

Cause 2: Format invalide (typo dans clé)
  → "RRISK" au lieu de "RISK"
  → Log warning "Unknown key: RRISK"

Cause 3: Fichier verrouillé par autre process
  → Windows: File in use
  → Try: Close other MT5 terminals

Solution:
  1. Check log output: "PARAM.dta updated" message?
  2. Verify file format: No typos, correct structure
  3. Restart EA if completely broken
```

### Problem : Old values persisted

```
Cause: ParametersRead() appelé une seule fois

Fix:
  → CParameters::Cyclic() MUST être appelé chaque OnTick()
  → Fichier modif timestamp sera détecté
  → Nouvelle valeur chargée automatique
```

### Problem : Trading gélé (STOP signal)

```
Check:
  1. PARAM.dta contient "STOP"?
  2. Log affiche "EA stopped"?
  
Solution:
  → Ajouter "GO" à PARAM.dta
  → Retirer "STOP"
  → Reload EA ou wait next OnTick()
```

---

## 📋 CHECKLIST : Configuration PARAM.dta Complète

```
[ ] Fichier créé: ~/.mt5/.../PARAM.dta
[ ] Format UTF-8 (NOT UTF-16)
[ ] Horaires définis:
    [ ] DAY_START = 16:45
    [ ] DAY_END = 22:00
    [ ] ORB times correct

[ ] Money management:
    [ ] RISK = 1.0-2.0 (%)
    [ ] DAY_MAXLOSS = 2.0-3.0 (%)
    [ ] WEEK_MAXLOSS = 5.0-7.0 (%)

[ ] Jours OFF définis:
    [ ] OFF;<dates fériées/news majeures>

[ ] News configurées (si applicable):
    [ ] NEWS;date;heure;impact;buffer

[ ] EA state:
    [ ] GO (active) ou STOP (frozen)?

[ ] Logs & alertes:
    [ ] LOG;3 (info level)
    [ ] ALERT;1;1;1 (texte + son + notif)

[ ] Test: Lancer EA et check logs
    [ ] "PARAM.dta loaded OK"?
```

---

## 📚 Fichiers Associés

- [ANALYSE_STRUCTURE.md](ANALYSE_STRUCTURE.md) - Vue d'ensemble architecture
- [Parameters.mqh](Parameters.mqh) - Code classe CParameters
- [Type.mqh](Type.mqh) - Structures et enums
- [Datas.mqh](Datas.mqh) - Persistance état positions
- [BB_ADX_expert.mqh](BB_ADX_expert.mqh) - Point d'entrée main
