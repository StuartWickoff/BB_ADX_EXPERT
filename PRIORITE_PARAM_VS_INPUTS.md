# ⚙️ Guide : Priorité PARAM.dta vs Inputs MetaTrader

## 🎯 Règle Simple

**Le fichier `PARAM.dta` SURCHARGE toujours les inputs MetaTrader** pour certains paramètres.

---

## 📊 Matrice de Priorité

| Paramètre | Input MT5 | PARAM.dta | Priorité | Notes |
|-----------|-----------|-----------|----------|-------|
| **Risque** | `InpRiskPercent` | `RISK` | PARAM.dta ⭐ | Live tuning |
| **Daily Max Loss** | (aucun) | `DAY_MAXLOSS` | PARAM.dta | Money management |
| **Weekly Max Loss** | (aucun) | `WEEK_MAXLOSS` | PARAM.dta | Money management |
| **Trailing Stop** | (aucun) | `TRAILING` | PARAM.dta | Optionnel |
| **Start Session** | `InpORB_Session` | `DAY_START` | PARAM.dta | Horaire |
| **End Session** | `InpORB_End` | `DAY_END` | PARAM.dta | Horaire |
| **Robot ON/OFF** | (aucun) | `GO` / `STOP` | PARAM.dta | Contrôle |
| **Version Stratégie** | `InpStrategyVersion` | ❌ Aucun | Input MT5 | Fixe |
| **Filtre ATR Period** | `InpAtrPeriod` | ❌ Aucun | Input MT5 | Razor setting |
| **EMA Buy Period** | `InpEmaBuyPeriod` | ❌ Aucun | Input MT5 | Razor setting |
| **EMA Sell Period** | `InpEmaSellPeriod` | ❌ Aucun | Input MT5 | Razor setting |

---

## 💡 Exemple Concret

### Scénario 1 : Ajuster le risque SANS recompiler

**MetaTrader Input :** `InpRiskPercent = 1.0%`

**PARAM.dta :**
```ini
RISK;2.5
```

**Résultat :** Le robot utilise **2.5%** de risque (PARAM.dta prime).

**Application :** Modification appliquée au prochain `OnTick()` ✅

### Scénario 2 : Changer d'horaires

**MetaTrader Inputs :**
```
InpORB_Start = "16:30"
InpORB_Session = "16:45"
InpORB_End = "18:30"
```

**PARAM.dta :**
```ini
DAY_START;17:00
DAY_END;22:00
```

**Résultat :** Session trading entre **17:00** et **22:00** (PARAM.dta prime).

### Scénario 3 : Geler le robot pour une nouvelle

**MetaTrader :** Rien à faire (pas d'input pour ça)

**PARAM.dta :**
```ini
OFF;07/07/2026
```

**Résultat :** Aucun trade le 7 juillet (robot gelé ce jour-là).

---

## 🔄 Flux d'Exécution

```
OnInit()
├─ Charge les inputs MetaTrader (BB_ADX_expert.mqh)
└─ Initialise PARAM.Config()

OnTick()
├─ PARAM.Cyclic()  ← Recharge PARAM.dta si modifié
│  └─ Extract data (ex: m_Risk, m_MaxDayLoss, etc.)
│  └─ PARAM.GetRisk() retourne valeur du fichier
│
├─ MONEY.Cyclic()
│  └─ Utilise MONEY.GetRisk() ← Récupère du fichier ⭐
│
├─ STRATEGY.Cyclic()
│  └─ Détection, gestion positions
│
└─ Fin du OnTick()

Exemple : Changement PARAM.dta
─────────────────────────────
T0 : PARAM.dta contient "RISK;1.0"
T1 : Utilisateur édite PARAM.dta → "RISK;2.5"
T2 : OnTick() → PARAM.Cyclic() → Recharge fichier
T3 : Money management utilise 2.5% ✅
```

---

## 📂 Emplacement PARAM.dta

**Windows :**
```
%APPDATA%\MetaTrader 5\MQL5\Files\PARAM.dta
```

**Linux (Wine) :**
```
~/.mt5/drive_c/Program Files/MetaTrader 5/MQL5/Files/PARAM.dta
```

**Format :**
- UTF-8, plain text
- 1 ligne par paramètre
- Format : `KEY;VALUE`
- Commentaires : `#` en début de ligne

---

## 🚦 Cycles de Mise à Jour

### Inputs MetaTrader
- ⏰ Changement = **Recompilation + Restart EA** (lourd ❌)
- 🔒 Fixe pour toute la session

### PARAM.dta
- ⏰ Changement = **Appliqué au OnTick() suivant** (instant ✅)
- 🔄 Dynamique en live

---

## ✅ Bonnes Pratiques

1. **Utilisez PARAM.dta pour le risque** : C'est sa raison d'être
   ```ini
   RISK;1.5      # Modifiable en live
   ```

2. **Utilisez Inputs MT5 pour les settings fixes** :
   ```
   InpStrategyVersion = eSV_Razor  # À recompiler si changé
   InpAtrPeriod = 14               # À recompiler si changé
   ```

3. **Documentez vos changements** :
   ```ini
   # 2026-07-06 - Augmentation risque suite nouveau capital
   RISK;2.0
   ```

4. **Testez avant de déployer** :
   - Backtest avec les nouveaux paramètres PARAM.dta
   - Valider en paper trading avant production

5. **Gardez des sauvegardes** :
   ```bash
   cp PARAM.dta PARAM.dta.backup.2026-07-06
   ```

---

## 🔍 Dépannage

### "Le changement de PARAM.dta ne s'applique pas"

**Checklist :**
1. ✅ Le fichier PARAM.dta est-il au bon endroit ?
2. ✅ Format correct : `RISK;1.5` (pas `RISK = 1.5`)
3. ✅ Le EA est-il EN COURS D'EXÉCUTION ? (Sinon effet au prochain OnInit)
4. ✅ Vérifier les logs : `LOG.INFO("PARAM reloadé", ...)`

### "J'ai changé 2 paramètres mais un seul s'applique"

**Explication :**
- PARAM.dta surcharge SEULEMENT certains inputs
- Voir matrice ci-dessus pour confirmer quel param est supporté

### "Je veux revenir aux valeurs par défaut"

**Solution :**
1. Supprimer la ligne du fichier PARAM.dta
2. Ou redémarrer l'EA (recharge les inputs MT5)

---

## 📝 Exemple PARAM.dta Complet

```ini
# ================================================================
# Configuration PARAM.dta - Razor M5 EA v3
# Editez ce fichier SANS recompiler l'EA
# Changements appliqués au prochain OnTick()
# ================================================================

# MONEY MANAGEMENT (À ADAPTER À VOTRE CAPITAL)
RISK;1.0              # Risque par trade (%) - IMPORTANT ⭐
DAY_MAXLOSS;2.0       # Perte max journalière (%)
WEEK_MAXLOSS;5.0      # Perte max hebdomadaire (%)

# HORAIRES (HEURE SERVEUR MT5)
DAY_START;16:45       # Début session trading
DAY_END;22:00         # Fin session / clôture positions

# ÉTAT ROBOT
GO                    # Active l'EA (ou STOP pour le geler)

# OPTIONNEL - News Importante
# NEWS;07/07/2026;13:30;4;7200  # Buffer 2h autour FOMC

# OPTIONNEL - Jour OFF
# OFF;04/07/2026                # Pas de trade ce jour

# FIN DU FICHIER
```

---

## 🎓 Résumé

| Besoin | Utilisez |
|--------|----------|
| Changer risque en live | PARAM.dta (instant ✅) |
| Geler le robot | PARAM.dta (instant ✅) |
| Changer horaires | PARAM.dta (instant ✅) |
| Changer version stratégie | Input MT5 + Recompiler ❌ |
| Changer indicateurs (EMA, ATR) | Input MT5 + Recompiler ❌ |
| Configurer nouvelles dates | PARAM.dta ✅ |

**Remember :** PARAM.dta = **Production tuning** 🎯  
**Remember :** Inputs MT5 = **Development config** 🔧
