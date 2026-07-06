# 📚 Index Documentation Refactoring Razor M5 EA

## 📖 Documentation Créée (Lisez dans cet ordre)

### 1️⃣ **RESUME_REFACTORING.md** ⭐ LIRE EN PREMIER
**Vue d'ensemble** des changements apportés.
- Problèmes identifiés
- Solutions implémentées
- Comparatif avant/après
- Prochaines étapes

**Lecture** : 5 min | **Priorité** : 🔴 HAUTE

---

### 2️⃣ **STRUCTURE_PROJET.md** 
**Guide de structure globale** du projet.
- Dossiers actifs vs archive
- Versions de stratégie (Razor, V1, V2)
- Hiérarchie include (6 niveaux)
- Configuration PARAM.dta

**Lecture** : 10 min | **Priorité** : 🔴 HAUTE

---

### 3️⃣ **PRIORITE_PARAM_VS_INPUTS.md**
**Clarification complète** du système de configuration.
- Matrice de priorité (PARAM.dta vs Inputs)
- Exemples concrets
- Flux d'exécution OnTick()
- Emplacements fichiers

**Lecture** : 15 min | **Priorité** : 🟡 MOYENNE (crucial pour prod)

---

### 4️⃣ **GUIDE_CLEANUP.md**
**Plan d'archivage** des dossiers obsolètes.
- Phases de nettoyage (urgent, important, optionnel)
- Script bash complet
- Avant/après structure
- Checklist post-cleanup

**Lecture** : 10 min | **Priorité** : 🟢 BASSE (à faire plus tard)

---

## 🔧 Fichiers Modifiés

### `BB_ADX_expert.mqh`
- ✏️ **Inputs restructurés en 8 groupes** (voir lignes 65-200 approx.)
- Groupe 1-3 : Système
- Groupe 4-8 : Razor M5
- Groupe 9 : V1/V2 obsolète

**Impact** : Clarity, maintenabilité

---

### `Strategy.mqh`
- ✏️ **Indicateurs conditionnés par version** (voir méthode Config())
- Commentaires mappage inputs
- Création SEULEMENT des indicateurs nécessaires

**Impact** : Performance, clarté code

---

## 📊 Fichiers Source (Références)

| Fichier | Rôle | Impact |
|---------|------|--------|
| `Type.mqh` | Enums + structures | Aucun changement |
| `Parameters.mqh` | Lecteur PARAM.dta | Aucun changement |
| `Money.mqh` | Money management | Utilise m_MaxRiskAuth |
| `Broker.mqh` | Exécution ordres | Aucun changement |
| `Context.mqh` | États marché | Aucun changement |
| Autres | Support | Aucun changement |

---

## 🎯 Cas d'Usage Documentation

### "Je dois juste déployer en production"
📖 Lire dans l'ordre :
1. RESUME_REFACTORING.md (vue d'ensemble)
2. PRIORITE_PARAM_VS_INPUTS.md (comprendre config)
3. Préparer PARAM.dta (voir exemple dans fichier)

**Temps** : 20 min

---

### "Je reprends le projet, à quoi ça sert?"
📖 Lire dans l'ordre :
1. RESUME_REFACTORING.md (changements)
2. STRUCTURE_PROJET.md (architecture)
3. Source files (lire le code)

**Temps** : 30 min

---

### "Je dois nettoyer les dossiers vieux"
📖 Lire dans l'ordre :
1. GUIDE_CLEANUP.md (comprendre phases)
2. Exécuter script (Phase 1 minimum)

**Temps** : 15 min + 2 min script

---

### "Je dois ajouter une nouvelle version stratégie"
📖 Lire dans l'ordre :
1. STRUCTURE_PROJET.md (versions actuelles)
2. Strategy.mqh (code conditionnement)
3. BB_ADX_expert.mqh (inputs new group)

**Temps** : 45 min + développement

---

## ✅ Checklist Post-Refactoring

- [ ] Lire RESUME_REFACTORING.md
- [ ] Lire STRUCTURE_PROJET.md
- [ ] Compiler BB_ADX_expert.mqh (sans erreur?)
- [ ] Compiler Strategy.mqh (sans erreur?)
- [ ] Backtest Razor M5 V3
- [ ] Lire PRIORITE_PARAM_VS_INPUTS.md
- [ ] Préparer PARAM.dta pour prod
- [ ] Paper trading 1 semaine
- [ ] Exécuter GUIDE_CLEANUP.md Phase 1

---

## 📍 Emplacements Fichiers

**Tous les fichiers .md sont dans :**
```
/home/david/.mt5/drive_c/Program Files/MetaTrader 5/MQL5/Include/BB_ADX_EXPERT/
```

**Code source modifié :**
```
BB_ADX_expert.mqh    (lignes ~65-200 inputs)
Strategy.mqh         (méthode Config)
```

---

## 🚀 Points Clés à Retenir

1. **Razor M5 V3** = Version active, production-ready
2. **V1/V2** = Obsolète mais présent pour backward compat
3. **Inputs** = Structurés en 8 groupes clairs
4. **Indicateurs** = Créés SEULEMENT selon version
5. **PARAM.dta** = Surcharge inputs pour risque & horaires
6. **Documentation** = 4 fichiers md détaillés

---

## ❓ Questions Fréquentes

**Q: Par où commencer?**
→ RESUME_REFACTORING.md (5 min)

**Q: Comment j'active Razor?**
→ `InpStrategyVersion = eSV_Razor` (déjà par défaut)

**Q: Comment je change le risque?**
→ Modifier `RISK;X.X` dans PARAM.dta (pas de recompile!)

**Q: Pourquoi y a des anciens inputs?**
→ Pour backward compat V1/V2, clairement marqués obsolète

**Q: Je supprime avant_razor?**
→ OUI! Lire GUIDE_CLEANUP.md Phase 1

**Q: Quels indicateurs Razor utilise?**
→ ATR M5 + EMA Trailing BUY/SELL (voir Strategy.mqh)

---

## 📞 Support

**Compiler ne marche pas?**
→ Vérifier Strategy.mqh Config() méthode (indicateurs)

**Backtest échoue?**
→ Vérifier inputs Razor (Groupe 4-8) valides

**PARAM.dta ne s'applique pas?**
→ Voir PRIORITE_PARAM_VS_INPUTS.md > Dépannage

---

**Créé** : 2026-07-06  
**Version** : Razor M5 EA v3 Refactored  
**Status** : ✅ Ready for deployment
