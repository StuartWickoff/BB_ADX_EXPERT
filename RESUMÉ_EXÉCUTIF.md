# 📌 RÉSUMÉ EXÉCUTIF (1-PAGE) - Razor M5 EA

## 🎯 La Stratégie en 30 Secondes

**Razor M5** = **Opening Range Breakout** (ORB) sur **NASDAQ** avec gestion asymétrique

```
┌─ BUY (Long):   ATR compression M5 (16:30-16:45)
├─ SELL (Short): IBS previous day > 0.8 (panique)
├─ GESTION:      Trailing EMA asymétrique (20 BUY / 9 SELL)
├─ TIMEOUT:      Kill Switch 15 min
└─ CLÔTURE:      22:00 forcé
```

**Historique pourquoi**:
- V1 (30% WR) : TP 3.5R, SL tight → Trop d'invalidations
- V2 (Scratch) : TP 1R, BE 0.25R → Trop de re-touches
- **Razor** : Pas TP, EMA trailing → Capture asymétrie ✅

---

## 🏗️ Architecture: 3 Couches

```
LAYER 1 (Config):    PARAM.dta → CParameters
                     (live tuning, pas recompile)

LAYER 2 (Logic):     CStrategy → Détection ORB
                     CBroker → Exécution ordres
                     CMoney → Risk management

LAYER 3 (Persistence): OPR_M5.txt → CDatas
                       (crash recovery)
```

---

## 📊 5 Fichiers Clés

| Fichier | Rôle | Impact |
|---------|------|--------|
| **Parameters.mqh** | Lit PARAM.dta (config live) | 🔴 CRITIQUE |
| **Strategy.mqh** | Détecte ORB + gère positions | 🔴 CRITIQUE |
| **Broker.mqh** | Exécute ordres (MARKET/STOP/LIMIT) | 🔴 CRITIQUE |
| **Datas.mqh** | Persiste état (recovery) | 🟡 Important |
| **Money.mqh** | Calcule lot + limites daily/weekly | 🟡 Important |

---

## 🔧 PARAM.dta: Format Live Tuning

**Fichier texte** modifiable **SANS recompiler**:

```
# Horaires
DAY_START;16:45
DAY_END;22:00

# Money
RISK;1.0
DAY_MAXLOSS;2.0
WEEK_MAXLOSS;5.0

# État
GO (ou STOP)

# News (optionnel)
NEWS;date;heure;impact;buffer
```

**Impact**: Changement appliqué au **OnTick suivant** ✅

---

## 🔄 OnTick() Sequencing (Ordre critique)

```
1. CParameters::Cyclic()    ← Reload PARAM.dta si change
2. CContext::Cyclic()       ← Market ouvert? Broker OK?
3. CMoney::Cyclic()         ← Daily/weekly limits check
4. CStrategy::Cyclic()      ← Détection + gestion pos
5. Monitoring + Visu
```

**Note**: Si #1 ou #3 skipped = bugs graves!

---

## 📁 Versions (Dossiers)

| Dossier | Status | Note |
|---------|--------|------|
| `/` (root) | ✅ PRODUCTION | Razor M5 V3 ACTIVE |
| `/avant_razor` | ⚠️ Archive | V1/V2 old code, ne pas utiliser |
| `/IA` | 📚 R&D | Prototypes C++, non-production |

---

## 🚀 Cas d'Usage Courants

### Scenario 1: Configuration standard
```
PARAM.dta:
  GO / RISK;1.0 / DAY_START;16:45
  → Normal trading
```

### Scenario 2: Arrêt d'urgence
```
PARAM.dta:
  STOP
  → Aucune trade, ferme positions
```

### Scenario 3: Augmenter risque live
```
Avant: RISK;1.0
Après: RISK;1.5
  → Next trade = 1.5% risk (appliqué next OnTick)
```

### Scenario 4: News event
```
NEWS;07/07/2026;13:30;4;7200
  → EA freeze trades ±2h autour news
```

---

## 📋 Hiérarchie Include (6 niveaux)

```
Type.mqh (base types)
  ↓
Tools + Log + Alert (utilities)
  ↓
Parameters + Context + Money (config)
  ↓
Datas + Strategy + Broker (core)
  ↓
BB_ADX_expert.mqh (main + orchestration)
```

**Chaque fichier = Une classe indépendante** (ex: CStrategy, CBroker, CMoney)

---

## 🔐 Persistence (Files)

### Input: PARAM.dta
- **Format**: Plain text (UTF-8)
- **Refresh**: Auto on change (timestamp detection)
- **Contenu**: NEWS, RISK, DAY_START, DAY_END, OFF, CUT, etc.

### Output: OPR_M5.txt
- **Format**: Structured (semicolon delimited)
- **Location**: ~/.mt5/MQL5/Files/
- **Purpose**: State persistence (crash recovery)

---

## ✅ Checklist Compréhension

```
Basique (15 min):
[ ] Lis README.md (historique stratégie)
[ ] Comprends 5 fichiers clés
[ ] Sais qu'il y a PARAM.dta (config live)

Intermédiaire (1h):
[ ] Lis ANALYSE_STRUCTURE.md (architecture)
[ ] Trace OnTick() sequencing
[ ] Comprends PARAM.dta format

Avancé (2-3h):
[ ] Lis tous les .md documents
[ ] Explore chaque .mqh file
[ ] Trace un trade complet (détection → exécution)
```

---

## 🎓 Réponses aux Questions Clés

**Q: Où est le fichier PARAM.dta?**  
R: Terminal MT5 root ou config folder (broker-spécifique)

**Q: Comment modifier PARAM.dta?**  
R: Éditeur texte (Notepad) → Save → EA recharge au OnTick suivant

**Q: Combien de positions simultanées?**  
R: 1 par jour max (verrouillage `m_LockedDay`)

**Q: Peut-on changer V1/V2/Razor?**  
R: Oui (input `InpStrategyVersion`), mais Razor est recommandé

**Q: Qu'arrive si EA crash?**  
R: OPR_M5.txt preserve state → RedStart EA = recovery OK

**Q: Comment ignorer certains jours?**  
R: `OFF;date` dans PARAM.dta

**Q: Quelle est la durée de vie max d'un trade?**  
R: 15 minutes (Kill Switch) → Exit si pas extraction de bruit

---

## 📈 Performance Théorique (Razor vs V1/V2)

```
V1:   30% WR, High Ratio, but Lost (SL invalidations)
V2:   50% WR, Low Ratio, but Lost (Scratch trades)
Razor: ~40% WR*, High Ratio*, Edge in asymmetry
       *Selon backtests, voir historical performance

Clé: Razor capture **asymétrie** (tendance up > down)
     via EMA trailing différenciée + filtre IBS SELL
```

---

## 🔗 Documentation Complète

5 fichiers .md créés dans le projet:

1. **ANALYSE_STRUCTURE.md** → Architecture + Hiérarchie
2. **GUIDE_PARAM_DTA.md** → Config système détaillé
3. **ARCHITECTURE_COMPLETE.md** → Flowcharts + Diagrammes
4. **CAS_USAGE_PRATIQUES.md** → 11 scénarios réels
5. **QUICK_REFERENCE.md** → Vue d'ensemble

**Lien**: Tous les fichiers dans `/` (répertoire principal)

---

## 🎯 Prochaines Étapes

1. **Compréhension**: Lis les 5 docs dans l'ordre suggéré
2. **Setup**: Crée un PARAM.dta de test
3. **Backtest**: Compile BB_ADX_expert.mq5 et backteste
4. **Validation**: Run simulation mode (SIMU;1)
5. **Go Live**: Passe à GO + SIMU;0

---

**Dernière update**: 2026-07-06  
**EA Version**: Razor M5 (V3) Production ✅  
**Status**: Prêt pour déploiement
