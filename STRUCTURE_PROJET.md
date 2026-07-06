# 📊 Structure Refactorisée - Razor M5 EA v3

## 🎯 Objectif
Clarifier la structure du projet et nettoyer le code pour une maintenance optimale.

---

## 📁 Dossiers ACTIFS (Production)

### Root `/` - **PRODUCTION**
Contient la version **Razor M5 V3** complètement fonctionnelle.

**Fichiers critiques :**
- `BB_ADX_expert.mqh` - Point d'entrée (inputs, OnInit, OnTick, OnDeinit)
- `Strategy.mqh` - Détection ORB + gestion positions
- `Parameters.mqh` - Lecteur PARAM.dta (config live tuning)
- `Broker.mqh` - Exécution ordres
- `Money.mqh` - Lot size + money management
- `Type.mqh` - Enums + structures
- `Context.mqh` - États marché
- `Monitoring.mqh` - Surveillance
- `Datas.mqh` - Persistance état
- `DST.mqh` - Config symbole
- `Tools.mqh`, `Log.mqh`, `Alert.mqh`, `Visu.mqh` - Support

### `/razor-m5-v3-files/` - **BACKUP**
Copie de sécurité des fichiers core principaux (identique au root).
**À conserver pour backup**, mais synchroniser régulièrement.

---

## 📁 Dossiers ARCHIVE (À Ignorer)

Les dossiers suivants ne sont PAS utilisés et peuvent être supprimés ou archivés :

| Dossier | Raison | Action |
|---------|--------|--------|
| `/avant_razor/` | V1/V2 ancienne | ❌ Archiver ou supprimer |
| `/before/` | Très ancienne version | ❌ Archiver ou supprimer |
| `/IA/` | Prototypes C++ exploratoires | ❌ Archiver ou supprimer |
| `/opr_complet_originel/` | Archive | ❌ Supprimer |
| `/opr_nasdaq_be0.25_r1/` | Archive | ❌ Supprimer |
| `/sba/` | Variante désuète | ❌ Supprimer |
| `/test_optimisation_python/` | Tests Python old | ❌ Supprimer |
| `/z/` | Divers archive | ❌ Supprimer |
| `/Nouveau fichier vide` | Fichier vide | ❌ Supprimer |

**Commande de nettoyage :**
```bash
cd /home/david/.mt5/drive_c/Program\ Files/MetaTrader\ 5/MQL5/Include/BB_ADX_EXPERT/
rm -rf avant_razor before IA opr_* sba test_optimisation_python z "Nouveau fichier vide"
```

---

## 🔧 Versions de Stratégie

### **Razor M5 V3** (ACTIF - `InpStrategyVersion = eSV_Razor`)
- **Kill Switch** : 15 min de timeout sans progression
- **Exit** : Trailing EMA asymétrique (20 BUY / 9 SELL)
- **Entrée** : ATR compression (Buy) + IBS épuisement (Sell)
- **Indicateurs utilisés** :
  - ATR M5 (filtre compression)
  - EMA Trailing M5 (sortie)

### **V1** (OBSOLÈTE - `InpStrategyVersion = eSV_V1`)
- TP 3.5R, SL mid-range, BE 2R
- **Indicateurs** : EMA20/50 (M5) + SuperTrend (H1)
- ⚠️ Ne pas utiliser en production

### **V2** (OBSOLÈTE - `InpStrategyVersion = eSV_V2`)
- TP 1R, SL extreme, BE 0.25R
- **Problème** : scratch trades infinis
- ⚠️ Ne pas utiliser en production

---

## 📋 Inputs Refactorisés

Les inputs ont été **réorganisés en 8 groupes clairs** dans `BB_ADX_expert.mqh` :

### Groupe 1-2 : Système & Logs
- `I_TAILLE_DU_COMPTE`, `K_BalanceMode`, `I_Robot_ID`
- `I_Symbol_Name`, `I_Symbol_Key`
- `I_Log_Level`, `I_Visu_Height`, Alertes

### Groupe 3-8 : Razor M5
- **Stratégie** : `InpStrategyVersion` (Razor)
- **Risque** : `InpRiskPercent`, `InpMinRR`
- **Filtres** : `InpAtrPeriod`, `InpIbsThreshold`
- **Entrée** : `InpEntryMode`, `InpSLMode`, slippage
- **Sortie** : `InpTimeoutMin`, EMA periods
- **Horaires** : ORB start/session/end/close

### ⚠️ Groupe 9 : Obsolètes (V1/V2)
- `K_CStrat_EMA_Short`, `K_CStrat_EMA_Long`
- `K_CStrat_ST_Period`, `K_CStrat_ST_Multiplier`
- `K_TP_Override`, `K_BE_Override`, `K_SL_Type`
- **ℹ️ Ignorés en mode Razor**

---

## 🔄 Hiérarchie Include (6 niveaux)

```
Niveau 1 (Base):
  ├─ Type.mqh (Enums, structures)

Niveau 2 (Utilities):
  ├─ Tools.mqh, Log.mqh, Alert.mqh

Niveau 3 (Config):
  ├─ Parameters.mqh (PARAM.dta)
  ├─ Context.mqh
  ├─ Money.mqh
  └─ DST.mqh

Niveau 4 (Core Logic):
  ├─ Datas.mqh
  ├─ Strategy.mqh
  └─ Broker.mqh

Niveau 5 (Orchestration):
  └─ BB_ADX_expert.mqh

Niveau 6 (Lifecycle):
  └─ OnInit() → OnTick() → OnDeinit()
```

---

## 💾 Configuration Live (PARAM.dta)

**Priorité** : Les valeurs du fichier `PARAM.dta` **surpassent** les inputs MetaTrader.

```ini
# Exemple PARAM.dta
RISK;1.0              # Risque par trade (%)
DAY_MAXLOSS;2.0       # Perte max journalière
WEEK_MAXLOSS;5.0      # Perte max hebdomadaire
TRAILING;20           # Trailing stop (points)
DAY_START;16:45
DAY_END;22:00
GO                    # Robot actif
```

**Appliqué au** : OnTick() suivant (pas de recompilation).

---

## 🧹 Stratégies d'Indicateurs par Version

### **Mode RAZOR** (Recommend pour Production)
```cpp
// Initialisation SEULEMENT :
m_HandleATR_M5 = iATR(Symbol(), PERIOD_M5, InpAtrPeriod);
m_HandleEMA_Trail_Buy = iMA(Symbol(), PERIOD_M5, InpEmaBuyPeriod, ...);
m_HandleEMA_Trail_Sell = iMA(Symbol(), PERIOD_M5, InpEmaSellPeriod, ...);

// IGNORENT (pas créés) :
// - EMA20, EMA50 → Pas utilisés
// - SuperTrend → Pas utilisé
// - K_ORB_TF ATR → Pas utilisé
```

### **Mode V1/V2** (Legacy - Backup)
```cpp
// Initialisation SEULEMENT :
m_HandleEMA20 = iMA(..., K_CStrat_EMA_Short, ...);
m_HandleEMA50 = iMA(..., K_CStrat_EMA_Long, ...);
m_HandleST = iCustom(..., "supertrend", ...);
m_HandleATR = iATR(Symbol(), K_ORB_TF, 14);

// PAS créés (optimisation) :
// - ATR M5 (Razor) → Pas utilisé
// - EMA Trailing → Pas utilisés
```

---

## 🚀 Points Clés du Refactoring

✅ **Inputs organisés en 8 groupes clairs** avec documentation
✅ **Indicateurs conditionnés par version** (pas de waste)
✅ **PARAM.dta a priorité sur les inputs** (documentation)
✅ **Code séparé V1/V2 vs Razor** (maintenabilité)
✅ **Dossiers archives identifiés** (nettoyage futur)

---

## 📌 Checklist Maintenance

- [ ] Supprimer `/avant_razor`, `/before`, `/IA`, etc.
- [ ] Garder `/razor-m5-v3-files/` synchronisé
- [ ] Mettre à jour PARAM.dta pour production
- [ ] Vérifier `InpStrategyVersion = eSV_Razor`
- [ ] Compiler et backtester

---

## 📝 Notes

- **Razor M5** est la version active et recommandée pour production.
- V1/V2 conservés pour tests comparatifs ou rollback d'urgence.
- PARAM.dta est modifiable **sans recompilation** (live tuning).
- Les anciens inputs V1/V2 sont ignorés en mode Razor ⚠️.
