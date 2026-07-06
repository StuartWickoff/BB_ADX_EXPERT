# BB_ADX_EXPERT — Razor M5

Expert Advisor MQL5 pour **NASDAQ (NAS100)** — Stratégie **Opening Range Breakout (ORB)** avec gestion de sortie asymétrique.

> ⚠️ Le nom du dépôt "BB_ADX" est historique et trompeur : il ne s'agit **pas** d'une stratégie Bollinger Bands + ADX. Le nom a été conservé pour ne pas casser les références au code source.

---

# PROLOGUE : CONTEXTE ET ÉVOLUTION DE LA STRATÉGIE

**À l'attention du Développeur / LLM Codeur :**
Avant de lire les spécifications techniques du robot "Razor M5", il est crucial de comprendre l'historique de cette stratégie. Ce projet est l'aboutissement de plusieurs itérations sur le Nasdaq (US100). Les règles imposées dans le cahier des charges ne sont pas arbitraires : elles sont la réponse directe aux échecs des versions V1 et V2 face à la microstructure très spécifique du Nasdaq à l'ouverture américaine.

## La Version 1 (V1) : Le mythe du grand ratio

La première itération de la stratégie visait de grands mouvements directionnels.

* **Configuration :** Take Profit (TP) fixé à 3.5R, Stop Loss (SL) placé au milieu du range (Mid-ORB), et une mise à Break-Even (BE) déclenchée à 2R.
* **Le Problème :** Le taux de réussite (Win Rate) s'est effondré à 30%. Le Stop Loss au milieu du range était beaucoup trop serré pour la volatilité du Nasdaq, entraînant des invalidations prématurées sur de simples bruits de marché. De plus, espérer systématiquement 3.5R à l'ouverture demandait un momentum directionnel parfait qui n'arrive pas tous les jours. Résultat : une courbe d'équité en dents de scie et une forte frustration psychologique.

## La Version 2 (V2) : La sur-protection fatale

Pour corriger le faible taux de réussite de la V1, la stratégie a été radicalement inversée vers une approche hyper-conservatrice.

* **Configuration :** Take Profit réduit à 1R, Stop Loss élargi et placé à l'extrême opposé du range, et une mise à Break-Even (BE) ultra-rapide déclenchée dès 0.25R de profit.
* **Le Problème :** Cette version a généré un nombre incalculable de "sorties à zéro" (scratch trades). Le Nasdaq est un actif qui "respire" brutalement. En plaçant le BE à 0.25R, le robot étouffait le trade à la moindre micro-correction. Le prix revenait toucher le BE avant d'exploser dans le sens prévu (sans nous). De plus, avec un SL très large et un TP bloqué à 1R, le ratio risque/récompense global détruisait l'espérance mathématique du système.

## La Solution : La Version Actuelle ("Razor")

Les échecs de la V1 et la V2 ont mis en lumière une réalité mathématique sur le Nasdaq : **on ne peut pas micro-gérer ce marché avec des objectifs de prix fixes (TP) ou des sécurisations prématurées (BE).** Le cahier des charges qui suit a été conçu pour éliminer ces biais à travers deux piliers fondamentaux :

1. **L'abandon des cibles de prix :** Il n'y a plus de TP fixe ni de Break-Even basé sur des Ratios. La gestion de la sortie est désormais déléguée à 100% au marché via un *Trailing Stop dynamique* basé sur une Moyenne Mobile Exponentielle (EMA). Si le marché donne 5R, on prend 5R. S'il se retourne, l'EMA nous sort.
2. **Le "Kill Switch" temporel :** Le Nasdaq à l'ouverture est une question de vitesse (Momentum). Si un trade ne part pas franchement dans les 15 minutes, c'est que l'impulsion est morte. Le robot coupe alors la position, évitant ainsi d'être piégé dans une consolidation stérile.

**Conclusion pour le codeur :** Ne tentez pas de réintroduire des logiques de Break-Even classique ou de Take Profit fixe dans le code qui suit. Respectez scrupuleusement la logique de sortie par Trailing EMA et de Time-out. L'objectif de cette architecture est de capter l'asymétrie de la tendance sans jamais brider les gains, tout en filtrant le "chop" (bruit) via le facteur temps.

---

# L'étude statistique : Pourquoi ce système fonctionne

L'étude montre que l'Open Range Breakout (ORB) classique appliqué aveuglément sur le Nasdaq est perdant sur le long terme à cause des algorithmes à haute fréquence qui piègent les traders retail. Pour obtenir un avantage statistique (edge), l'étude introduit une **asymétrie totale** entre les achats et les ventes.

## 1. Le Pilier Achat : La Compression d'Énergie (ATR)

* **Le constat :** Le Nasdaq a un biais haussier naturel. Les plus grands mouvements haussiers ne démarrent pas dans le chaos, mais après une phase de calme.
* **La règle :** Si la volatilité (ATR) baisse entre 15h00 et 15h30, cela signifie que les institutionnels accumulent des positions en scre... (en cachette) sans faire bouger le prix. À 15h30, l'ouverture de Wall Street agit comme un élastique qu'on relâche : la cassure du *High* est explosive et saine.
* *Si l'ATR augmente avant l'open, le marché est déjà trop nerveux ; on n'achète pas.*

## 2. Le Pilier Vente : L'Épuisement et la Panique (IBS)

* **Le constat :** Vendre le Nasdaq dans une tendance baissière normale est difficile car les rebonds sont violents. Les meilleures opportunités de vente à l'ouverture se produisent sous forme de "krach éclair" à court terme.
* **La règle :** On cherche un marché qui a clôturé au plus haut de sa forme la veille (IBS > 0.8). Le lendemain, si l'ouverture ne parvient pas à monter et casse au contraire le *Low* des 5 premières minutes, les acheteurs de la veille sont pris au piège. Ils coupent tous leurs positions en même temps, déclenchant une cascade de liquidations mécaniques.

## 3. La Gestion : La Dégradation Temporelle (15 min)

* **Le constat :** Le momentum de l'ouverture américaine a une durée de vie très courte.
* **La règle :** L'étude quant démontre que si le mouvement ne s'est pas extrait de la zone de bruit dans les 15 premières minutes, le trade se transforme en pile ou face. Le *Kill Switch* temporel élimine le hasard : on sort si le marché hésite, et on laisse courir avec l'EMA si le marché s'emballe.

---

# Architecture du projet

## Fichiers MQL5 (versions actives)

| Fichier | Rôle |
|---------|------|
| `fichiers_expert/BB_ADX_expert.mq5` | Point d'entrée compilable MetaEditor |
| `BB_ADX_expert.mqh` | Inputs + `OnInit` / `OnTick` / `OnTimer` / `OnDeinit` |
| `Strategy.mqh` | Logique de détection + gestion des positions (classe `CStrategy`) |
| `Broker.mqh` | Envoi ordres (BUY/SELL MARKET/STOP) |
| `Money.mqh` | Calcul lot size, daily/weekly max loss |
| `Parameters.mqh` | Lecture `PARAM.dta` (live tuning) |
| `Context.mqh` | États du contexte + `NewCandle()` |
| `Monitoring.mqh` | Surveillance, `ReadyForStrategy()` |
| `Datas.mqh` | Stockage détections/positions persistantes |
| `DST.mqh` | Configuration symbole + `GetSymbolConfig()` |
| `Type.mqh` | Enums + structures partagées |
| `Tools.mqh` | Fonctions utilitaires (erreur, string, etc.) |
| `Log.mqh` / `Alert.mqh` / `Visu.mqh` | Logs, alertes, affichage |
| `indicateur_ST/supertrend.mq5` | Indicateur SuperTrend (utilisé en V1/V2 uniquement) |

## Modules historiques (à ignorer pour Razor)

- `MQLBacktest/`, `opr_complet_originel/`, `opr_nasdaq_actuel/`, `Nouveau dossier 1/` : sauvegardes de versions antérieures
- `IA/` : prototypes C++ exploratoires (`.hpp`)

---

# Cahier des charges Razor M5 — inputs de backtest

Les inputs sont ajoutés à `BB_ADX_expert.mqh` dans des groupes, pour pouvoir tout backtester sans recompiler.

| Groupe | Input | Défaut | Rôle |
|--------|-------|--------|------|
| Version | `InpStrategyVersion` | `eSV_Razor` | Sélection V1 / V2 / RAZOR |
| Risque | `InpRiskPercent` | `1.0` | Risque par trade (%) |
| Risque | `InpMinRR` | `0.5` | RR minimum avant Kill Switch |
| Filtres | `InpAtrPeriod` | `14` | Période ATR M5 pour Buy (compression) |
| Filtres | `InpIbsThreshold` | `0.8` | Seuil IBS daily pour Sell |
| Exécution | `InpEntryMode` | `eEM_Market` | STOP / MARKET / LIMIT |
| Exécution | `InpSLMode` | `eSLM_BreakoutCandle` | SL BreakoutCandle / Orb50 / StructuralExtreme |
| Exécution | `InpBreakoutOffset` | `1.0` | Buffer anti fausse cassure (pts) |
| Exécution | `InpMaxSlippagePts` | `5.0` | Slippage max bascule marché (pts) |
| Exécution | `InpLimitExpiryMin` | `10` | Expiration ordres LIMIT (min) |
| Sortie | `InpTimeoutMin` | `15` | Kill Switch temporel (min) |
| Sortie | `InpEmaBuyPeriod` | `20` | Période EMA trailing BUY |
| Sortie | `InpEmaSellPeriod` | `9` | Période EMA trailing SELL |
| ORB | `InpORB_Start` | `"16:30"` | Début bougie ORB |
| ORB | `InpORB_Session` | `"16:45"` | Début session de trading |
| ORB | `InpORB_End` | `"18:30"` | Fin session (annulation ordres) |
| ORB | `InpORB_Close` | `"22:00"` | Clôture forcée des positions |

## Stratégie d'optimisation MT5

1. Varier `InpEntryMode` (0=STOP, 1=MARKET, 2=LIMIT) pour définir si le Nasdaq préfère être acheté au marché, sur ordre stop ou sur retest limite.
2. Varier `InpSLMode` (0=BreakoutCandle, 1=Orb50, 2=StructuralExtreme) pour voir si un stop ultra-serré (bougie) ou plus large (structural) maximise le profit net.
3. Varier `InpEmaBuyPeriod` / `InpEmaSellPeriod` pour optimiser la vitesse du trailing.
4. Varier `InpTimeoutMin` et `InpMinRR` pour calibrer le Kill Switch.

---

# Status

- ✅ Enums `ENUM_STRATEGY_VERSION`, `ENUM_ENTRY_MODE`, `ENUM_SL_MODE`, `ENUM_SIDE` ajoutés dans `Type.mqh`
- ✅ Inputs Razor M5 ajoutés dans `BB_ADX_expert.mqh` (groupes Risk/Filters/Execution/Exit/ORB)
- 🚧 Implémentation de la logique Razor dans `Strategy.mqh` : à faire (filtres asymétriques ATR+IBS, 3 modes d'entrée, 3 modes de SL, Trailing EMA, Kill Switch 15min)
- 🚧 Suppression de la logique V2 (ApplyBreakEven, K_TP_Override, K_BE_Override) en mode Razor : à faire
