//+---------------------------------------------------------------+
//| Corps du robot avec centralisation des opérations             |
//|                                                               |
//| (Le code est compatible MT4/MT5)                              |
//|                                                               |
//+---------------------------------------------------------------+
//|                                                               |
//| 
//|                                                               |
//+---------------------------------------------------------------+
//|                                                               |
//| TODO avec Grok : Liste des fonctions et leur rôle             |
//|
//+---------------------------------------------------------------+
//| Dépendances :
//| - Fichier Tools.mqh         : Contient les fonctions de mise
//|                               en forme
//| - Fichier Type.mqh          : Contient les constantes et les 
//|                               types généraux
//| - Fichier Log.mqh           : Contient la gestion des logs
//|
//| - Fichier Alert.mqh         : Contient la gestion des alertes
//|
//| - Fichier Parameters.mqh    : Contient la gestion des paramètres
//|
//|
//|
//+---------------------------------------------------------------+

//////////////////////////////////////////////////////////
//                                                      //
//              C O N S T A N T E S                     //
//                                                      //
//////////////////////////////////////////////////////////
#define K_Magic               1000000               // Magic number :  avec N° du bot
#define K_Repertory           "Bot_OPR\\"
#define K_SoftName            "BotOPR_001"
#define K_AlertSoundName      "alert.wav"
#define K_Cyclic              1                     // Traitement cyclique toutes les secondes


//////////////////////////////////////////////////////////
//                                                      //
//              I N C L U D E S                         //
//                                                      //
//////////////////////////////////////////////////////////
#include <BB_ADX_EXPERT/Type.mqh>
#include <BB_ADX_EXPERT/Tools.mqh>
#include <BB_ADX_EXPERT/Log.mqh>
#include <BB_ADX_EXPERT/Alert.mqh>
#include <BB_ADX_EXPERT/Parameters.mqh>
#include <BB_ADX_EXPERT/Context.mqh>
#include <BB_ADX_EXPERT/Money.mqh>
#include <BB_ADX_EXPERT/Visu.mqh>
#include <BB_ADX_EXPERT/Monitoring.mqh>
#include <BB_ADX_EXPERT/Broker.mqh>
#include <BB_ADX_EXPERT/Strategy.mqh>


//////////////////////////////////////////////////////////
//                                                      //
//                   D A T A S                          //
//                                                      //
//////////////////////////////////////////////////////////

//==============================================================================
//
//                         G R O U P E S   D ' I N P U T S
//
//==============================================================================
// STRUCTURE : Les inputs sont organisés en 2 catégories :
//   1) INPUTS SYSTÈME : Configuration générale (compte, logs, symbole)
//   2) INPUTS RAZOR M5 V3 : Configuration stratégie active
//   3) INPUTS V1/V2 : OBSOLÈTES (ne sont plus utilisés - ignorés en Razor)
//
// PRIORITÉ : Les valeurs du fichier PARAM.dta surchargeent ces inputs
//            (voir Parameters.mqh pour détails)
//
//==============================================================================

//=========================================================================================
//                         GROUPE 1 : CONFIGURATION SYSTÈME
//=========================================================================================
input group "--- SYSTÈME ---"
input uint                I_TAILLE_DU_COMPTE     = 10000;          // Taille du compte (balance initiale)
enum ENUM_BALANCE_MODE
{
    eBM_Fixed    ,  // Balance fixe (intérêts simples)
    eBM_Compound ,  // Balance réelle du compte (intérêts composés)
};
input ENUM_BALANCE_MODE   K_BalanceMode          = eBM_Fixed;      // Mode de calcul du risque
input uint                I_Robot_ID             = 0;              // ID unique du robot sur MetaTrader
input string              I_Symbol_Name          = "NAS100";       // Symbole exact dans MT5
input ENUM_SYMBOL_KEY     I_Symbol_Key           = eSK_NASDAQ;     // Actif tradé

//=========================================================================================
//                         GROUPE 2 : LOGS ET ALERTES
//=========================================================================================
input group "--- LOGS & ALERTES ---"
input ENUM_LOG_LEVEL      I_Log_Level            = eL_All;         // Niveau des logs
input ENUM_VISU           I_Visu_Height          = eV_Nothing;     // Taille affichage états
input bool                I_Text_Alert           = true;           // Alerte texte écran
input bool                I_Sound_Alert          = true;           // Alerte sonore
input bool                I_Notif_Alert          = true;           // Alerte notification

//=========================================================================================
//                         GROUPE 3 : EXÉCUTION GÉNÉRALE
//=========================================================================================
input group "--- EXÉCUTION ---"
input uint                I_Deviation            = 10;             // Slippage autorisé (points)

//==============================================================================
//##################################################################
//#                                                                #
//#              R A Z O R   M 5   (Version 3)  - ACTIF             #
//#                                                                #
//##################################################################
// Voir prologue narratif dans README.md
// V1 : TP 3.5R, SL mid-range, BE 2R      -> 30% winrate
// V2 : TP 1R,   SL extreme,  BE 0.25R    -> scratch trades infinis
// Razor M5 : Pas de TP, Kill Switch 15 min, Trailing EMA asymetrique
//==============================================================================

input group "--- STRATEGIE : VERSION ACTIVE ---"
input ENUM_STRATEGY_VERSION InpStrategyVersion   = eSV_Razor;      // Version de stratégie ACTUELLE

//=========================================================================================
//                         GROUPE 4 : RAZOR M5 - RISQUE & MONEY MANAGEMENT
//=========================================================================================
input group "--- RAZOR M5 : RISQUE ---"
input double           InpRiskPercent     = 1.0;                  // Risque par Trade (%) - PARAM.dta prime
input double           InpMinRR           = 0.5;                  // RR minimum avant Kill Switch
input double           K_Max_Risk_Auth    = 2.5;                  // Risque max fallback MinLot (%)

//=========================================================================================
//                         GROUPE 5 : RAZOR M5 - FILTRES D'ENTRÉE
//=========================================================================================
input group "--- RAZOR M5 : FILTRES ---"
input int              InpAtrPeriod       = 14;                   // Période ATR (M5) pour Buy compression
input double           InpIbsThreshold    = 0.8;                  // Seuil IBS Daily veille pour Sell

//=========================================================================================
//                         GROUPE 6 : RAZOR M5 - MODES D'EXÉCUTION
//=========================================================================================
input group "--- RAZOR M5 : ENTRÉE & PROTECTION ---"
input ENUM_ENTRY_MODE  InpEntryMode       = eEM_Market;           // Mode d'entrée (STOP / MARKET / LIMIT)
input ENUM_SL_MODE     InpSLMode          = eSLM_BreakoutCandle;  // Emplacement du Stop Loss initial
input double           InpBreakoutOffset  = 1.0;                  // Buffer anti fausse cassure (points)
input double           InpMaxSlippagePts  = 5.0;                  // Slippage max pour bascule marché
input int              InpLimitExpiryMin  = 10;                   // Expiration ordres LIMIT (min, 0=infini)

//=========================================================================================
//                         GROUPE 7 : RAZOR M5 - GESTION SORTIES (EXIT)
//=========================================================================================
input group "--- RAZOR M5 : SORTIE ---"
input int              InpTimeoutMin      = 15;                   // Temps max avant Kill Switch (min)
input int              InpEmaBuyPeriod    = 20;                   // Période Trailing EMA - BUY (M5)
input int              InpEmaSellPeriod   = 9;                    // Période Trailing EMA - SELL (M5)

//=========================================================================================
//                         GROUPE 8 : RAZOR M5 - HORAIRES (ORB)
//=========================================================================================
input group "--- RAZOR M5 : HORAIRES ORB ---"
input string           InpORB_Start       = "16:30";              // Début bougie ORB (heure serveur)
input string           InpORB_Session     = "16:45";              // Début session trading
input string           InpORB_End         = "18:30";              // Fin session (annulation ordres)
input string           InpORB_Close       = "22:00";              // Clôture forcée positions

//==============================================================================
//
//  ⚠️  INPUTS V1 / V2 OBSOLÈTES - À IGNORER EN MODE RAZOR
//
//  Les inputs ci-dessous ne sont utilisés QUE si mode V1 ou V2 est sélectionné.
//  En mode RAZOR (par défaut), ils sont COMPLÈTEMENT IGNORÉS.
//  
//  Raison : Razor M5 utilise Trailing EMA pour sortie, pas de TP/BE fixes.
//  Razor n'utilise pas EMA20/EMA50/SuperTrend pour filtres (V1/V2 feature).
//
//==============================================================================

input group "--- ⚠️ V1/V2 OBSOLÈTE : À IGNORER ---"
input uint                K_CStrat_EMA_Short     = 20;            // [V1/V2] Période EMA courte (IGNORÉ en Razor)
input uint                K_CStrat_EMA_Long      = 50;            // [V1/V2] Période EMA longue (IGNORÉ en Razor)
input uint                K_CStrat_ST_Period     = 10;            // [V1/V2] Période SuperTrend (IGNORÉ en Razor)
input uint                K_CStrat_ST_Multiplier = 3;             // [V1/V2] Multiplicateur SuperTrend (IGNORÉ)
enum ENUM_SL_TYPE
{
    eSL_Mid          ,  // [V1/V2] Milieu du range
    eSL_LowHigh      ,  // [V1/V2] Low/High de la range
    eSL_LowHighBuffer,  // [V1/V2] Low/High + buffer
};
input ENUM_SL_TYPE        K_SL_Type              = eSL_LowHigh;  // [V1/V2] Type de Stop Loss (IGNORÉ)
input double              K_SL_Buffer_Ratio      = 0.10;          // [V1/V2] Buffer SL % range (IGNORÉ)
input ENUM_TIMEFRAMES     K_ORB_TF               = PERIOD_M15;   // [V1/V2] Timeframe bougie ORB (IGNORÉ)
input double              K_TP_Override          = 1.0;           // [V1/V2] TP ratio (IGNORÉ en Razor)
input double              K_BE_Override          = 0.25;          // [V1/V2] BE ratio (IGNORÉ en Razor)
input double              K_MaxSlippage_Points   = 5.0;           // [V1/V2] Slippage max (IGNORÉ)
input double              K_MinRange_ATR_Ratio   = 0.5;           // [V1/V2] Range min ATR (IGNORÉ)
input ENUM_APPLIED_PRICE  K_ST_Source            = PRICE_MEDIAN;  // [V1/V2] Source SuperTrend (IGNORÉ)
 
//==============================================================================
//  NOTE : Voir Strategy.mqh pour comprendre comment ces inputs
//         sont conditionnés par InpStrategyVersion
//==============================================================================
 
//============================================
//---   Variables globales
//============================================
int   G_DeInit = -1;

//============================================
//---   objects
//============================================
CLog              LOG;
CAlert            ALERT;
CParameters       PARAM;
CContext          CONTEXT;
CMoney            MONEY;
CVisu             VISU;
CMonitoring       MONITORING;
CBroker           BROKER;
CStrategy         STRAT;


////////////////////////////////////////////////////////////////////
///                                                              ///
///             ###  #   #    ### #   # ### #####                ///
///            #   # ##  #     #  ##  #  #    #                  ///
///            #   # # # #     #  # # #  #    #                  ///
///            #   # #  ##     #  #  ##  #    #                  ///
///             ###  #   #    ### #   # ###   #                  ///
///                                                              ///
////////////////////////////////////////////////////////////////////
int OnInit(void)
{   
   // Variable locale
   //----------------
   bool l_CorrectInit;

   // Initialise le système de log
   //-----------------------------
   l_CorrectInit = LOG.Config(K_Repertory);
   LOG.SetLevel(I_Log_Level);
   
   // Initialise le système d'alerte
   //-------------------------------
   ALERT.Config(K_SoftName, K_AlertSoundName);
   ALERT.AlertType(I_Text_Alert, I_Sound_Alert, I_Notif_Alert);

   // Initialise les données pour le contrôle budgétaire
   //---------------------------------------------------
   MONEY.Config();
   MONEY.SetMaxRiskAuth(K_Max_Risk_Auth);

   // Initialise le contrôle du contexte
   //-----------------------------------
   CONTEXT.Config();
   
   // Initialise le système de paramètres
   //------------------------------------
   l_CorrectInit &= PARAM.Config(K_Repertory);  //--- Similaire à i += 1

   // Initialise le système d'affichage
   //----------------------------------
   VISU.Config(IntegerToString(K_Magic), I_Visu_Height);

   // Initialise le système de surveillance
   //--------------------------------------
   MONITORING.Config();

   // Initialisation de la stratégie
   //-------------------------------
   l_CorrectInit &= STRAT.Config("StrategyTest", PERIOD_CURRENT, K_Repertory);
   
   // Validation du contexte
   //-----------------------
   if (!l_CorrectInit || (G_DeInit != REASON_CHARTCHANGE))
   {
      if (!ContextValidation(l_CorrectInit))
      {
         return(INIT_FAILED);
      }
   }

   // Tentative d'initialisation des traitements cycliques
   //-----------------------------------------------------
   if (!MQLInfoInteger(MQL_TESTER))
   {
      ResetLastError();
      if (!EventSetTimer(K_Cyclic))
      {
         LOG.ERROR_CODE(GetLastError(), __FUNCTION__);
         return(INIT_FAILED);
      }
   }

   // Lancement du premier traitement général pour vérifier que tout est correct
   //---------------------------------------------------------------------------
   if (!RegularTreatments())
   {
      Alert("Absence de fichier 'Param.dta', exécution impossible !");
      LOG.ERROR("Absence de fichier 'Param.dta', exécution impossible !", __FUNCTION__);
      return(INIT_FAILED);
   }
   
   // Retour sans erreur
   //-------------------
   return(INIT_SUCCEEDED);
}

////////////////////////////////////////////////////////////////////
///                                                              ///
///          ###  #   #    ####  #### ### #   # ### #####        ///
///         #   # ##  #    #   # #     #  ##  #  #    #          ///
///         #   # # # #    #   # ###   #  # # #  #    #          ///
///         #   # #  ##    #   # #     #  #  ##  #    #          ///
///          ###  #   #    ####  #### ### #   # ###   #          ///
///                                                              ///
////////////////////////////////////////////////////////////////////
void OnDeinit(const int reason)
{
   EventKillTimer();
   LOG.End();
   STRAT.End();
   VISU.End();
   G_DeInit = reason;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
///                                                                                              ///
///          ###  #   #     ###  #   #  ###  ####  #####    ##### #     # ##### #   # #####      ///
///         #   # ##  #    #   # #   # #   # #   #   #      #     #     # #     ##  #   #        ///
///         #   # # # #    #     ##### ##### ####    #      ###    #   #  ###   # # #   #        /// 
///         #   # #  ##    #   # #   # #   # #  #    #      #       # #   #     #  ##   #        ///
///          ###  #   #     ###  #   # #   # #   #   #      #####    #    ##### #   #   #        ///
///                                                                                              ///
////////////////////////////////////////////////////////////////////////////////////////////////////
void OnChartEvent(const int      id,          // Event ID
                  const long&    lparam,      // Parameter of type long event
                  const double&  dparam,      // Parameter of type double event
                  const string&  sparam)      // Parameter of type string event
{
   // Variable locale
   //----------------
   ENUM_CHART_EVENT l_Event;                  // Evénement graphique

   // Traduit en type réel
   //---------------------
   l_Event = (ENUM_CHART_EVENT)id;
   
   // Traitement si l'affichage change
   //---------------------------------
   if (l_Event == CHARTEVENT_CHART_CHANGE)
   {
      // Mise à jour de l'affichage
      //---------------------------
      VISU.ReDraw();
   }
}

////////////////////////////////////////////////////////////////////
///                                                              ///
///             ###  #   #    ##### ### #   # #### ####          ///
///            #   # ##  #      #    #  ## ## #    #   #         ///
///            #   # # # #      #    #  # # # ###  ####          ///
///            #   # #  ##      #    #  #   # #    #  #          ///
///             ###  #   #      #   ### #   # #### #   #         ///
///                                                              ///
////////////////////////////////////////////////////////////////////
void OnTimer()
{
   // Effectue les traitements à faire régulièrement
   //-----------------------------------------------
   RegularTreatments();

   // ✅ Annulation des ordres même sans tick (marché gelé pendant news)
   //-------------------------------------------------------------------
   if (MONITORING.ReadyForStrategy())
   {
       STRAT.ManagePositions();
   }
}

////////////////////////////////////////////////////////////////////
///                                                              ///
///             ###  #   #    ##### ###  ### #   #               ///
///            #   # ##  #      #    #  #    #  #                ///
///            #   # # # #      #    #  #    ###                 ///
///            #   # #  ##      #    #  #    #  #                ///
///             ###  #   #      #   ###  ### #   #               ///
///                                                              ///
////////////////////////////////////////////////////////////////////
void OnTick()
{
   // Effectue les traitements à faire régulièrement
   //-----------------------------------------------
   RegularTreatments();

   // Traite la stratégie si les contextes sont bons
   //-----------------------------------------------
   if (!MONITORING.ReadyForStrategy()) return;
   
   // ✅ GESTION DES POSITIONS À CHAQUE TICK (BE, Trailing Stop, etc.)
   //------------------------------------------------------------------

   STRAT.ManagePositions();

   // Analyse si une détection est nouvelle pour la stratégie
   //-------------------------------------------------------
   if (CONTEXT.NewCandle())
   {
      STRAT.Detection();
   }
}

/////////////////////////////////////////////////////////////////////
//                                                                 //
//       ##### #   # #   #  ###  ##### ###  ###  #   #  ####       //
//       #     #   # ##  # #   #   #    #  #   # ##  # #           //
//  ###  ###   #   # # # # #       #    #  #   # # # #  ###    ### //
//       #     #   # #  ## #   #   #    #  #   # #  ##     #       //
//       #      ###  #   #  ###    #   ###  ###  #   # ####        //
//                                                                 //
/////////////////////////////////////////////////////////////////////
//+--------------------------------------------------------------------+
//| ContextValidation                                                  |
//| Récupère les infos des objets LOG et PARAM pour les valider        |
//| INPUT:                                                             |
//|  TRUE si les initialisations ont été faites sans erreur            |
//| OUTPUT:                                                            |
//|  TRUE si le contexte est validé                                    |
//+--------------------------------------------------------------------+
bool ContextValidation(const bool i_initResult)
{
   // Variable locale
   //----------------
   string   l_Text;
   int      l_FlagMessageBox;
   int      l_ResponseMessageBox;

   // Pour mémorisation dans les logs MetaTrader
   //-------------------------------------------
   Print(LOG.GetFolder());
   Print(PARAM.GetFileName());
   
   // Informations sur le contexte
   //-----------------------------
   l_Text               = LOG.GetFolder() + "\n\n";
   l_Text              += PARAM.GetFileName() + "\n\n";
   l_Text              += (STRAT.ConfigOk()) ? " Stratégie correctement initialisée.\n" :
                                               " Stratégie mal configurée.\n";
   l_Text              += (i_initResult) ? "" :
                                           "\nDoit-on continuer ?\n";
   l_FlagMessageBox     = (i_initResult) ? MB_OK | MB_ICONINFORMATION | MB_DEFBUTTON1 :
                                           MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2;
   l_ResponseMessageBox = MessageBox(l_Text, "Infos de démarrage", l_FlagMessageBox);
   
   if (l_ResponseMessageBox == IDNO)
   {
      return(false);
   }
   
   // Contexte valide
   //----------------
   return(true);
                                             
}

/*
ParametersExtraction
Extrait les paramètres et configure les différentes fonctions
(Pour les LOG et ALERTE, c'est directement dans les param.)
(Tous les paramètres temporels sont dans les paramètres)
INPUT
*/
void ParametersExtraction(void)
{
   // Variable locale
   //----------------
   double l_DoubleValue;
   int    l_IntValue;
   
   // Renseigne les paramètres de money management
   //---------------------------------------------
   MONEY.Config();
   MONEY.SetMaxRiskAuth(K_Max_Risk_Auth);   
   if (PARAM.GetRiskLevel(l_DoubleValue))       MONEY.SetRisk(l_DoubleValue);
   if (PARAM.GetMaxDayLoss(l_DoubleValue))      MONEY.SetDailyMaxLoss(l_DoubleValue);
   if (PARAM.GetMaxWeekLoss(l_DoubleValue))     MONEY.SetWeeklyMaxLoss(l_DoubleValue);
   if (PARAM.GetTrailingStop(l_DoubleValue))    MONEY.SetTrailingStop(l_DoubleValue);

   // Renseigne les paramètres de contexte
   //-------------------------------------
   CONTEXT.SetRun(PARAM.RobotIsRun());
   CONTEXT.SetSimulation(PARAM.RobotInSimulation());

   // Renseigne les paramètres d'affichage
   //-------------------------------------
   if (PARAM.GetVisuHeight(l_IntValue))      VISU.SetHeight(l_IntValue);
}
/*
RegularTreatments
Que ce soit en cycle ou à chaque événement sur le marché
INPUT:
None
OUTPUT:
TRUE si le traitement n'a pas d'erreur bloquante
*/
bool RegularTreatments(void)
{
   // Gère la lecture des paramètres
   //-------------------------------
   if (PARAM.CyclicFileAnalysis())
   {
      // Extraction des paramètres
      //--------------------------
      ParametersExtraction();
   }

   // Met à jour les états de contexte
   //---------------------------------
   CONTEXT.Cyclic();

   // Met à jour les données monétaires
   //----------------------------------
   MONEY.Cyclic();

   // Fait une surveillance cyclique
   //-------------------------------
   MONITORING.Cyclic();

   // Gère la fin des positions ouvertes
   //-----------------------------------
   STRAT.DeleteDetection();

   // Retourne l'information des paramètres lus au moins une fois
   // Situation bloquante avec le robot ' à poil' !
   //------------------------------------------------------------
   return(PARAM.ParametersRead());
   
}
