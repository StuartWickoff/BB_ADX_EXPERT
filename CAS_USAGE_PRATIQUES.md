# 🚀 CAS D'USAGE PRATIQUES - Razor M5 EA

---

## 📌 Cas 1: Configuration PARAM.dta Standard (Jeudi Normal)

**Scenario**: Configuration basique pour un jeudi de trading normal (US market OK, pas de news majeure)

**Fichier `PARAM.dta`**:
```
# Configuration Standard - Jeudi normal
# Dernière update: 2026-07-06

# Horaires de session
DAY_START;16:45
DAY_END;22:00

# Money management
RISK;1.0
DAY_MAXLOSS;2.0
WEEK_MAXLOSS;5.0
TRAILING;20

# État robot
GO

# Simulation mode OFF
SIMU;0

# Logs level
LOG;3

# Alertes
ALERT;1;1;1

# Visualisation
VISU;2
```

**Comportement EA**:
```
OnTick() @ 16:45
├─ CParameters::Cyclic() → Lit PARAM.dta
├─ CStrategy::Cyclic() → Attend ATR compression (BUY)
├─ if (ATR_M5 down) → Détection achat
│   └─ CDatas.SetData() + CBroker.SendOrder()
│
└─ Position gérée par EMA Trailing jusqu'à 22:00
   (ou Kill Switch 15 min si pas d'extraction)
```

---

## 📌 Cas 2: Trading avec News Majeure (FOMC)

**Scenario**: Vendredi 13h30 UTC = FOMC (Federal Open Market Committee) - Impact CRITIQUE

**Fichier `PARAM.dta`**:
```
# Configuration avec NEWS majeure
# FOMC Vendredi 13:30 UTC

# Horaires de session
DAY_START;16:45
DAY_END;22:00

# NEWS majeure : buffer 2h avant/après
NEWS;07/07/2026;13:30;4;7200

# Money management : réduit autour de news
RISK;0.5

# L'EA cessera de trader de 11:30 à 15:30 UTC (autour FOMC)
DAY_MAXLOSS;1.0
WEEK_MAXLOSS;3.0

GO
SIMU;0
LOG;3
ALERT;1;1;1
VISU;2
```

**Comportement EA**:
```
OnTick() @ 11:00 UTC
├─ CParameters::Cyclic()
├─ CMonitoring::Cyclic()
│   └─ IsNewsActive(11:00 UTC)?
│       └─ YES (buffer 2h = 11:30-15:30)
│           └─ FREEZE strategy (aucune nouvelle détection)
│
└─ if (position ouverte avant news)
   └─ Fermer à 11:25 (avant impaction)

OnTick() @ 15:35 UTC (Après FOMC)
├─ Buffer expiré → reautorisé
└─ Peut relancer détections
```

**Impact**:
- ✅ Aucune nouvelle position pendant buffer 2h
- ✅ Positions existantes fermées avant news
- ✅ Risk réduit (0.5% au lieu de 1.0%)
- ✅ Réseau stable maintenu

---

## 📌 Cas 3: Modification Risque LIVE (Augmentation)

**Scenario**: Jeudi 14:30, premier trade gagnant → Augmenter le risque

**Avant (14:30)**:
```
RISK;1.0
```

**Modification (14:31)**:
```
RISK;1.5          ← Risque augmenté
```

**Flux EA**:
```
OnTick() @ 14:32
├─ CParameters::Cyclic()
│   ├─ FileModificationTime(PARAM.dta) changed?
│   │   └─ YES (timestamp @ 14:31)
│   │       └─ ParametersRead() → Relire fichier
│   │
│   └─ m_Risk.Value = 1.5 ✅
│       └─ Log("PARAM.dta updated, Risk now 1.5%")
│
├─ CStrategy::Cyclic()
│   └─ Prochaine détection utilisera 1.5%
│
└─ TRADE SUIVANT: Lot calculé avec 1.5% risque
   (Impact immédiat, sans recompilation)
```

**Impact**:
- ✅ Premier trade = 1.0% risk
- ✅ Trade suivant = 1.5% risk
- ✅ Aucune interruption, pas de redémarrage EA
- ✅ Changement appliqué au tick suivant

---

## 📌 Cas 4: Urgent! Geler Tous les Trades

**Scenario**: Problème marché détecté → STOP immédiat

**Modification `PARAM.dta`**:
```
STOP
```

**Flux EA** (presque immédiat):
```
OnTick() @ current
├─ CParameters::Cyclic()
│   └─ "STOP" détecté
│       └─ m_RobotRunning = false
│
├─ CStrategy::Cyclic()
│   └─ if (!m_RobotRunning)
│       └─ Skip strategy (aucune nouvelle détection)
│
├─ if (position ouverte)
│   └─ ApplyTimeoutClose() ou ApplyEMATrailingClose()
│       └─ Fermer position proprement
│
└─ Log("EA stopped")
```

**Comportement**:
- ✅ Aucune nouvelle position
- ✅ Positions existantes fermées selon règles (timeout/EMA)
- ✅ Status "STOPPED" dans logs
- ✅ Répondre avec "GO" pour relancer

---

## 📌 Cas 5: Jour OFF (Vendredi 14h fermeture marché)

**Scenario**: Fermeture anticipée vendredi veille congé

**Fichier `PARAM.dta`**:
```
# Journée OFF
OFF;07/07/2026

# Ou coupure forcée à 14h
DAY_CUT;14:00
```

**Comportement**:
```
Si OFF;07/07/2026:
  └─ OnTick() @ n'importe quelle heure le 07/07
     ├─ CParameters::IsOffDay() = true
     └─ CStrategy retourne (aucune trade)

Si DAY_CUT;14:00:
  └─ OnTick() @ 14:00 ou après
     ├─ Time >= 14:00?
     └─ CBroker.ClosePosition() → FORCE CLOSE
```

---

## 📌 Cas 6: Perte Journalière Atteinte

**Scenario**: Lundi : Account = $10,000, après 2 trades losing = -$200

**Configuration PARAM.dta**:
```
RISK;1.0
DAY_MAXLOSS;2.0          ← $200 (2% de $10,000)
WEEK_MAXLOSS;5.0         ← $500 (5% de $10,000)
```

**Flux EA**:
```
OnTick() @ après 2 losing trades
├─ CMoney::Cyclic()
│   ├─ CalculateDayResult()
│   │   └─ Result = -$200
│   │
│   └─ if (Result < -DAY_MAXLOSS)
│       └─ m_DayResultOk = false
│
├─ CStrategy::Cyclic()
│   └─ if (!Money.GetStateDayResult())
│       └─ Skip strategy (pas nouvelle détection)
│
└─ Log("Daily max loss reached, trading frozen until next day")
```

**Impact**:
- ✅ Premier trade: Win +$150 (OK)
- ✅ Second trade: Loss -$200 (OK, total = -$50)
- ✅ Troisième trade: Loss -$200 (BLOCKED! total serait -$250 > limit)
- ✅ Attendre minuit → Reset daily PnL

---

## 📌 Cas 7: Mode SIMULATION (Backtest / Paper Trading)

**Scenario**: Vérifier logique sans risque réel

**Fichier `PARAM.dta`**:
```
SIMU;1           ← Mode simulation ON
```

**Comportement**:
```
OnTick() @ chaque ticke
├─ CParameters::Cyclic()
│   └─ m_Simulation = true
│
├─ CStrategy::Cyclic() → Détection en mode SIMU
│   ├─ CheckATRCompression() / CheckIBS() → OK
│   ├─ CDatas.SetData() → Persist (simulation)
│   └─ Log trade virtuellement
│
├─ CBroker.SendOrder()
│   └─ LOG ONLY (aucun ordre réel)
│       ├─ "SIMU: Would buy 1.2 lot @ 15200.5"
│       ├─ "SIMU: SL = 15185.2"
│       └─ "SIMU: TP = 15250.0"
│
└─ Account balance NOT CHANGED (paper only)
```

**Impact**:
- ✅ Tous les logs et alertes actifs
- ✅ Aucun ordre réel envoyé au broker
- ✅ Parfait pour valider stratégie
- ✅ Changer SIMU;0 pour passer LIVE

---

## 📌 Cas 8: Jours OFF Multiples + Horaires Restreints

**Scenario**: Semaine avec jours fériés + horaires réduits

**Fichier `PARAM.dta`**:
```
# Jours fériés
OFF;04/07/2026    # Independence Day (USA)
OFF;05/07/2026    # Samedi (market fermé anyway)

# Horaires restreints (moins de volatilité)
DAY_START;17:00   # 1h plus tard (17:00 au lieu 16:45)
DAY_END;21:00     # 1h plus tôt (21:00 au lieu 22:00)

# Limite risque (jours moins stables)
RISK;0.75
DAY_MAXLOSS;1.5

GO
LOG;3
```

**Résultat**:
```
Lundi 04/07:
  └─ OFF day → aucune trade

Mardi 05/07:
  └─ OFF day → aucune trade

Mercredi 06/07:
  ├─ 16:45-17:00 → IGNORE (avant DAY_START)
  └─ 17:00-21:00 → TRADING ACTIVE
      ├─ Risk = 0.75%
      ├─ Max daily loss = $75 (si account $10k)
      └─ Position fermée après 21:00

Jeudi 07/07:
  ├─ 17:00-21:00 → TRADING ACTIVE
  └─ (Même config)
```

---

## 📌 Cas 9: Revert PARAM.dta en cas de Problème

**Scenario**: Configuration mauvaise détectée, revenir à l'ancienne version

**Historique versions**:
```
PARAM.dta.backup_20260706_1400  ← Version OK (14:00)
PARAM.dta                        ← Version cassée (14:30)
```

**Recovery**:
```
1. Renommer PARAM.dta → PARAM.dta.broken
2. Renommer PARAM.dta.backup_20260706_1400 → PARAM.dta
3. OnTick() suivant:
   ├─ CParameters::Cyclic()
   │   └─ FileModificationTime changed
   │       └─ ParametersRead() → Chargement ancienne config
   │
   └─ EA redémarre avec config OK
```

**Impact**:
- ✅ Aucun arrêt EA, configuration restaurée
- ✅ Logs montreront "PARAM.dta updated"
- ✅ Positions existantes continuent normalement

---

## 📌 Cas 10: Transition Hebdomadaire (Dimanche → Lundi)

**Scenario**: Samedi 22:00 → Dimanche 00:00 → Lundi 16:30

**Timeline**:

```
Samedi 22:00 (fin session USA)
├─ OnTick() @ 22:00
│   └─ ApplyForcedClose() → Fermer ALL positions
│
└─ Positions = 0

Dimanche 00:00 - 16:30 (Market fermé)
├─ OnTick() → Market checks
│   └─ CContext::CheckMarketOpen() = FALSE
│       └─ Skip strategy

Lundi 16:30 (Ouverture)
├─ OnTick() @ 16:30
│   ├─ CContext::CheckMarketOpen() = TRUE
│   ├─ CParameters::Cyclic()
│   │   └─ DAY_START;16:45 → Wait 15 min
│   │
│   ├─ CStrategy::Cyclic() @ 16:45
│   │   ├─ m_LockedDay = NEW (lundi) → RESET
│   │   │   (Peut ouvrir 1 position nouvelle)
│   │   │
│   │   └─ CheckATRCompression() / CheckIBS()
│   │       └─ IF signal → Détection 1ère position lundi
│   │
│   └─ Position ouverte lundi
│       ├─ ApplyTimeoutClose() (15 min)
│       └─ ApplyEMATrailingClose() (EMA M5)
```

**Notes importantes**:
- ✅ `m_LockedDay` reset lundi = 1 seule position/jour
- ✅ `m_DayResult` reset lundi = nouvelle limite daily loss
- ✅ Positions samedi forcément fermées avant market close

---

## 📌 Cas 11: DEBUG - Augmenter Log Level

**Scenario**: Troubleshooting : stratégie ne détecte pas BUY signal

**Modification `PARAM.dta`**:
```
LOG;4        # Avant: 3 (info), Now: 4 (debug)
```

**Output logs**:
```
16:45:00 [DEBUG] CContext: Market open = true
16:45:00 [DEBUG] CParameters: PARAM.dta loaded OK
16:45:00 [DEBUG] CMoney: Day result = $0, DayMaxLoss = $200
16:45:00 [DEBUG] CStrategy: NewCandle detected M5
16:45:00 [DEBUG] CStrategy: CheckATRCompression()
16:45:00 [DEBUG]   - ATR_M5[16:30-16:45] = 15.5 points
16:45:00 [DEBUG]   - ATR_M5[15:00-15:30] = 18.2 points
16:45:00 [DEBUG]   - Compression? 15.5 < 18.2 ? YES ✓
16:45:00 [DEBUG] CStrategy: BUY signal detected!
16:45:00 [DEBUG] CStrategy: IsPositionOpenedToday? NO
16:45:00 [DEBUG] CStrategy: FindStopRazor() → SL = 15185.2
16:45:00 [DEBUG] CBroker: SendOrder(BUY, MARKET)
16:45:00 [INFO]  ✓ BUY MARKET executed, Ticket #12345
```

**Result**: Tous les steps sont loggés → Easy debug

---

## 📋 CHECKLIST : Mise en Place PARAM.dta

```
AVANT DE PASSER LIVE:

Configuration technique:
[ ] Créer PARAM.dta dans le dossier Terminal MT5
[ ] Vérifier encoding = UTF-8
[ ] Tester lecture: Log affiche "PARAM.dta loaded OK"
[ ] Vérifier permissions de lecture/écriture

Paramètres Money Management:
[ ] RISK = 1.0-2.0% (selon agressivité)
[ ] DAY_MAXLOSS = 2-3% du capital
[ ] WEEK_MAXLOSS = 5-7% du capital
[ ] TRAILING = 15-20 points (selon volatilité)

Horaires:
[ ] DAY_START = 16:45 (MT5 = ouverture New York)
[ ] DAY_END = 22:00 (MT5 = after market)
[ ] ORB_Close = 22:00 (force close positions)

État:
[ ] GO (actif) ou STOP (initial)?
[ ] SIMU;0 (live mode) ou SIMU;1 (paper)?

News/OFF days:
[ ] Jours fériés/OFF marqués
[ ] NEWS majeures configurées (buffer 1-2h)

Monitoring:
[ ] LOG;3 (info) ou LOG;4 (debug)?
[ ] ALERT;1;1;1 (texte/son/notif)?
[ ] VISU;2 (display taille)?

Test:
[ ] Modification PARAM.dta → EA recharge?
[ ] Logs affichent "PARAM.dta updated"?
[ ] Parameters appliqués au OnTick suivant?
```

---

## 🎓 Conclusion

Chaque cas d'usage démontre la **flexibilité** du système PARAM.dta:
- ✅ **Live tuning** : Modifier sans recompiler
- ✅ **Emergency STOP** : Freezer immédiatement
- ✅ **Risk management** : Adapter limites dynamiquement
- ✅ **News handling** : Éviter impactions macro
- ✅ **Simulation mode** : Test avant live
- ✅ **Recovery** : Rollback ancienne config si problème

La vraie force du Razor M5 est cette **architecture modulaire** combinée avec le **live parameter system** 🚀
