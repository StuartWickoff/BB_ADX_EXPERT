# 🧹 Guide de Nettoyage - Archivage Dossiers Obsolètes

## ⚠️ Avant de Commencer

**SAUVEGARDE D'ABORD** (backup complet du dossier BB_ADX_EXPERT) :
```bash
cp -r BB_ADX_EXPERT BB_ADX_EXPERT_BACKUP_2026-07-06
```

---

## 📋 Dossiers à Supprimer

| Dossier | Contenu | Raison | Priorité |
|---------|---------|--------|----------|
| `avant_razor/` | Ancienne V1/V2 | Remplacé par structure Razor | 🔴 URGENT |
| `before/` | Très ancienne version | Non utilisée | 🟡 Important |
| `/IA` | Prototypes C++ | Exploratoire, jamais utilisé | 🟢 Optionnel |
| `opr_complet_originel/` | Archive très vieille | Non utilisée | 🟢 Optionnel |
| `opr_nasdaq_be0.25_r1/` | Archive backtest | Désuète | 🟢 Optionnel |
| `sba/` | Variante non-Razor | Pas utilisée | 🟢 Optionnel |
| `test_optimisation_python/` | Tests Python old | Non utilisée | 🟡 Important |
| `z/` | Divers (archive) | Fourre-tout | 🟢 Optionnel |
| `Nouveau fichier vide` | Fichier orphelin | Clutter | 🔴 SUPPRIMER |

---

## 📍 Dossiers à CONSERVER

| Dossier | Raison |
|---------|--------|
| `/` (root) | **PRODUCTION** - Razor M5 V3 actif |
| `razor-m5-v3-files/` | **BACKUP** - Synchroniser régulièrement |

---

## 🔴 Phase 1 : Nettoyage Urgent

**Supprimer immédiatement :**

```bash
#!/bin/bash
cd /home/david/.mt5/drive_c/Program\ Files/MetaTrader\ 5/MQL5/Include/BB_ADX_EXPERT/

# 1. Archiver avant_razor (peut contenir des bonnes idées)
mkdir -p ARCHIVES_2026-07-06
mv avant_razor/ ARCHIVES_2026-07-06/

# 2. Supprimer fichier vide
rm -f "Nouveau fichier vide"

echo "✅ Nettoyage urgent terminé"
```

---

## 🟡 Phase 2 : Nettoyage Important

**À faire après backtest en production (1-2 semaines) :**

```bash
#!/bin/bash
cd /home/david/.mt5/drive_c/Program\ Files/MetaTrader\ 5/MQL5/Include/BB_ADX_EXPERT/

# Archiver les dossiers tests/before
mkdir -p ARCHIVES_2026-07-06
mv before/ ARCHIVES_2026-07-06/
mv test_optimisation_python/ ARCHIVES_2026-07-06/

echo "✅ Nettoyage important terminé"
```

---

## 🟢 Phase 3 : Nettoyage Optionnel

**Si développement futur inexistant :**

```bash
#!/bin/bash
cd /home/david/.mt5/drive_c/Program\ Files/MetaTrader\ 5/MQL5/Include/BB_ADX_EXPERT/

# Archiver prototypes et archives
mkdir -p ARCHIVES_2026-07-06
mv IA/ ARCHIVES_2026-07-06/ 2>/dev/null
mv opr_complet_originel/ ARCHIVES_2026-07-06/ 2>/dev/null
mv opr_nasdaq_be0.25_r1/ ARCHIVES_2026-07-06/ 2>/dev/null
mv sba/ ARCHIVES_2026-07-06/ 2>/dev/null
mv z/ ARCHIVES_2026-07-06/ 2>/dev/null

# Compresser l'archive pour gain de place
tar -czf ARCHIVES_2026-07-06.tar.gz ARCHIVES_2026-07-06/
rm -rf ARCHIVES_2026-07-06/

echo "✅ Nettoyage complet terminé - archive : ARCHIVES_2026-07-06.tar.gz"
```

---

## 📊 Structure Avant/Après

### Avant (Actuel - Mélange) 🔴

```
BB_ADX_EXPERT/
├── Alert.mqh ✅
├── BB_ADX_expert.mqh ✅
├── BB_ADX_expert.hpp
├── Broker.mqh ✅
├── Context.mqh ✅
├── Datas.mqh ✅
├── DST.mqh ✅
├── DST_originel.mqh
├── Log.mqh ✅
├── Money.mqh ✅
├── Monitoring.mqh ✅
├── Nouveau fichier vide ❌
├── Parameters.mqh ✅
├── Parameters_private.mqh
├── Parameters_public.mqh
├── README.md
├── Strategy.mqh ✅
├── Strategy_cloture_fonctionnel.mqh
├── strategy_sbo.hpp
├── strategy.hpp
├── Tools.mqh ✅
├── Type.mqh ✅
├── Visu.mqh ✅
├── avant_razor/ ❌ (40+ fichiers)
├── before/ ❌ (10+ fichiers)
├── IA/ ❌
├── opr_complet_originel/ ❌
├── opr_nasdaq_be0.25_r1/ ❌
├── razor-m5-v3-files/ ✅ (BACKUP)
├── sba/ ❌
├── test_optimisation_python/ ❌
└── z/ ❌
```

### Après (Nettoyé) 🟢

```
BB_ADX_EXPERT/
├── Alert.mqh ✅
├── BB_ADX_expert.mqh ✅
├── Broker.mqh ✅
├── Context.mqh ✅
├── Datas.mqh ✅
├── DST.mqh ✅
├── Log.mqh ✅
├── Money.mqh ✅
├── Monitoring.mqh ✅
├── Parameters.mqh ✅
├── README.md
├── Strategy.mqh ✅
├── Tools.mqh ✅
├── Type.mqh ✅
├── Visu.mqh ✅
├── razor-m5-v3-files/ ✅ (BACKUP)
│
├── STRUCTURE_PROJET.md 📄 (NEW)
├── PRIORITE_PARAM_VS_INPUTS.md 📄 (NEW)
├── GUIDE_REFACTORING.md 📄 (NEW)
│
└── ARCHIVES_2026-07-06.tar.gz (Archive compressée)
```

**Gagnant :** 📉 De ~100+ fichiers → ~25 fichiers (réduction 75%)

---

## 🚀 Script Complet (Recommandé)

**À exécuter UNE FOIS après backtest réussi :**

```bash
#!/bin/bash
# cleanup_razor_ea.sh

set -e  # Exit on error

PROJECT_DIR="/home/david/.mt5/drive_c/Program Files/MetaTrader 5/MQL5/Include/BB_ADX_EXPERT"
ARCHIVE_DATE=$(date +%Y-%m-%d)
ARCHIVE_NAME="ARCHIVES_${ARCHIVE_DATE}"

cd "$PROJECT_DIR"

echo "🚀 Nettoyage Razor EA - $(date)"
echo "================================================"

# Backup complet (sécurité)
echo "📦 Création backup complet..."
tar -czf "BB_ADX_EXPERT_BACKUP_${ARCHIVE_DATE}.tar.gz" \
  --exclude="$ARCHIVE_NAME*" \
  --exclude="*.o" \
  --exclude=".git" \
  .
echo "✅ Backup créé : BB_ADX_EXPERT_BACKUP_${ARCHIVE_DATE}.tar.gz"

# Créer dossier archive
mkdir -p "$ARCHIVE_NAME"

# Archiver les dossiers obsolètes
echo "📁 Archivage dossiers obsolètes..."
for dir in avant_razor before IA opr_* sba test_optimisation_python z; do
  if [ -d "$dir" ]; then
    echo "  → Archivage $dir..."
    mv "$dir" "$ARCHIVE_NAME/" 2>/dev/null || true
  fi
done

# Supprimer fichiers orphelins
echo "🗑️  Suppression fichiers orphelins..."
rm -f "Nouveau fichier vide" "*.hpp" "DST_originel.mqh" \
  "Strategy_cloture_fonctionnel.mqh" "strategy_sbo.hpp" \
  "Parameters_private.mqh" "Parameters_public.mqh" 2>/dev/null || true

# Compresser l'archive
echo "🗜️  Compression archive..."
tar -czf "${ARCHIVE_NAME}.tar.gz" "$ARCHIVE_NAME/"
rm -rf "$ARCHIVE_NAME"

echo "================================================"
echo "✅ Nettoyage réussi !"
echo ""
echo "📊 Résumé :"
echo "  - Backup : BB_ADX_EXPERT_BACKUP_${ARCHIVE_DATE}.tar.gz"
echo "  - Archive : ${ARCHIVE_NAME}.tar.gz"
echo "  - Production : Ready (root + razor-m5-v3-files)"
echo ""
echo "🎯 Prochaines étapes :"
echo "  1. Vérifier compilation des fichiers .mqh"
echo "  2. Backtest complet avec Razor M5 V3"
echo "  3. Production en paper trading 1 semaine"
```

**Utilisation :**
```bash
chmod +x cleanup_razor_ea.sh
./cleanup_razor_ea.sh
```

---

## ✅ Checklist Post-Nettoyage

- [ ] Backup créé et testé
- [ ] Archive créée avec succès
- [ ] Dossiers production (root + razor-m5-v3-files) **INTACTS**
- [ ] Nouvelle documentation visible dans l'IDE
- [ ] Recompilation sans erreur
- [ ] Backtest Razor M5 réussi
- [ ] Paper trading 1 semaine OK
- [ ] Archive compressée versionnée (GitLab/Drive)

---

## 📝 Notes

1. **Pourquoi garder razor-m5-v3-files ?**
   - Backup immuable des fichiers de production
   - Permet rollback rapide en cas de problème
   - Référence pour vérifications

2. **Pourquoi archiver plutôt que supprimer ?**
   - Récupération possible si besoin
   - Historique conservé
   - Légalement tracé

3. **Fréquence de nettoyage ?**
   - 1 fois par major release (ex: V3→V4)
   - Pas besoin de nettoyage fréquent après ça

---

## 🆘 En Cas de Problème

**Si la compilation échoue après nettoyage :**

```bash
# Restaurer depuis backup
tar -xzf BB_ADX_EXPERT_BACKUP_2026-07-06.tar.gz
# Analyse du problème
```

**Si des fichiers essentiels ont été supprimés :**

```bash
# Extraire depuis archive
tar -xzf ARCHIVES_2026-07-06.tar.gz
# Récupérer le fichier manquant
```

---

**Créé le** : 2026-07-06  
**Par** : Refactoring Automation  
**Statut** : ✅ Prêt pour exécution
