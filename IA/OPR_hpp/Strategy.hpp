//+------------------------------------------------------------------+
//|                                                                  |
//| Gérer une stratégie en s'appuyant sur les données                |
//| communes                                                         |
//| (Le code est compatible MT4 et MT5)                              |
//|                                                                  |
//| - Détection d'une opportunité                                    |
//| - Affectation avec un ticket ouvert                              |
//| - Gestion des positions avec les détections                      |
//|                                                                  |
//+------------------------------------------------------------------+
//| Liste  des fonctions : (A compléter avec IA)


//////////////////////////////////////////////////////////
//                                                      //
//              C O N S T A N T E S                     //
//                                                      //
//////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////
//                                                      //
//                 I N C L U D E S                      //
//                                                      //
//////////////////////////////////////////////////////////
#include <BB_ADX_EXPERT/Datas.mqh>

//////////////////////////////////////////////////////////
//                                                      //
//                  C L A S S                           //
//                                                      //
//////////////////////////////////////////////////////////
class CStrategy
{
//==================================
//--- PRIVATE
//==================================    
private:
    // Données de la stratégie
    //------------------------
    CDatas        DATAS;
  
    // Données des indicateurs  et ORB  //
    //--------------------------------
    int     m_HandleEMA20;    // Handle EMA20
    int     m_HandleEMA50;    // Handle EMA50
    int     m_HandleST;       // Handle SuperTrend

    // ✅ VARIABLES POUR VERROUILLAGE JOURNALIER
    //-------------------------------------------
    int             m_LockedDay;           // Jour verrouillé
    bool            m_PositionOpened;      // Flag position ouverte
    
    // Données
    //--------
    ENUM_TIMEFRAMES m_Period;
    bool            m_InitOk;

    // Fonctions
    //----------
    double   FindStop(const STRUCT_STRATEGY &i_datas);
    bool     CheckSuperTrend(ENUM_TREND &i_trend);
    bool     CheckEMA(ENUM_TREND &i_trend);
    void     ApplyBreakEven(void);    
    bool     IsSessionValid(void);
    bool     IsPositionOpenedToday(const MqlTick &i_tick);
    bool     HasPositionForSymbol(void);
    bool     HasPendingOrderForSymbol(void);

//==================================
//--- PUBLIC
//==================================    
public:
    // Fonctions
    //----------
    bool   Config(const string            i_strategy_name,
                  const ENUM_TIMEFRAMES   i_period,
                  const string            i_folder);

    bool   ConfigOk(void) { return(m_InitOk);  }

    void    End(void);

    // Infos venants de l'extérieur
    //-----------------------------
    void    SetTicket(const int i_detection, const int i_Ticket)     { DATAS.SetTicket(i_detection, i_Ticket); }

    // Gestion des données
    //--------------------
    int    GetPositionNb(void)                                      { return(DATAS.GetPositionNb()); }

    void    DeleteDetection(void)                                    { DATAS.DeleteDetection(); }

    void    CloseOfPositions(void)                                   { DATAS.CloseOfPositions(); }

    void    Detection(void);

    void    ManagePositions(void);                                   
};

//+------------------------------------------------------------------+
//| Config                                                           |
//| Initialise l'objet avec la création des indicateurs              |
//| INPUT:                                                           |
//|  Nom de la stratégie                                             |
//|  Période de la stratégie                                         |                                                                 
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
bool CStrategy::Config(const string            i_strategy_name,
                       const ENUM_TIMEFRAMES   i_period,
                       const string            i_folder)
{
    // Initialisation (également des indicateurs)
    //---------------    
    m_InitOk = false;
    m_Period = i_period;    

    // ✅ INITIALISER LE VERROUILLAGE
    //--------------------------------
    m_LockedDay = -1;
    m_PositionOpened = false;    
    
    // Configure la classe pour les données
    //-------------------------------------
    if (!DATAS.Config(i_strategy_name, i_period, i_folder)) return(false);

    // TODO : Initialisation des spécificités de la stratégie
    //-------------------------------------------------------

    // Initialisation    //
    //---------------
    m_HandleEMA20  = INVALID_HANDLE;
    m_HandleEMA50  = INVALID_HANDLE;
    m_HandleST     = INVALID_HANDLE;       

    // Création des handles pour les indicateurs    // 
    //------------------------------------------

    // EMA20 et EMA50 (M5)
    //--------------------
    m_HandleEMA20  = iMA(Symbol(), PERIOD_M5, K_CStrat_EMA_Short, 0, MODE_EMA, PRICE_CLOSE);
    if (m_HandleEMA20 == INVALID_HANDLE)
    {
        LOG.ERROR(DATAS.GetStrategyName() + "Impossible d'initialiser l'indicateur EMA20 !!!", __FUNCTION__);
        return(false);
    }
    m_HandleEMA50 = iMA(Symbol(), PERIOD_M5, K_CStrat_EMA_Long, 0, MODE_EMA, PRICE_CLOSE);
    if (m_HandleEMA50 == INVALID_HANDLE)
    {
        LOG.ERROR(DATAS.GetStrategyName() + "Impossible d'initialiser l'indicateur EMA50 !!!", __FUNCTION__);
        return(false);
    }
    // SuperTrend (H1)
    //----------------
    m_HandleST    = iCustom(Symbol(), PERIOD_H1, "SuperTrend", 10, 3.0); 
    if (m_HandleST == INVALID_HANDLE)
    {
        LOG.ERROR(DATAS.GetStrategyName() + "Impossible d'initialiser l'indicateur RSI !!!", __FUNCTION__);
        return(false);
    }
    
    // Fin de l'initialisation
    //------------------------
    m_InitOk = true;
    LOG.INFO(DATAS.GetStrategyName() + "Stratégie OPR initialisée", __FUNCTION__);
    return(true);
}

//+------------------------------------------------------------------+
//| End                                                              |
//| Ferme l'objet                                                    |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CStrategy::End(void)
{ 
    // Gère les données de la stratégie
    //---------------------------------
    DATAS.End(); 

    // TODO : Terminaison des spécificités de la stratégie     //
    //----------------------------------------------------

    if (m_HandleEMA20  != INVALID_HANDLE) IndicatorRelease(m_HandleEMA20);
    if (m_HandleEMA50 != INVALID_HANDLE) IndicatorRelease(m_HandleEMA50);
    if (m_HandleST    != INVALID_HANDLE) IndicatorRelease(m_HandleST);
}

//+--------------------------------------------------------------------+
//| Detection                                                          |
//| Analyse la stratégie en cas de nouvelle bougie (Les ticks pour moi)|
//| INPUT:                                                             |
//|  None                                                              |
//| OUTPUT:                                                            |    
//|  None                                                              |
//+--------------------------------------------------------------------+
void CStrategy::Detection(void)
{ 
    // Variables locales
    //------------------
    STRUCT_STRATEGY          l_Datas;
    int                      l_NoDetection;
    bool                     l_DetectionOk;
    MqlTick                  l_TickData;
    string                   l_Header;
    
    // Initialise le traitement
    //-------------------------
    l_NoDetection = 0;
    l_DetectionOk = false;
    ZeroMemory(l_Datas);

    // Lit les dernières données du marché    
    //------------------------------------
    if (!SymbolInfoTick(Symbol(), l_TickData)) 
    {
        LOG.WARNING(DATAS.GetStrategyName() + "Lecture des données récentes du marché impossible", __FUNCTION__);
        return;
    }

    // Données et valeurs statiques pour qu'elles ne changent pas à chaque tick
    //-------------------------------------------------------------------------
    static datetime opr_start = 0;
    static datetime opr_session = 0;
    static datetime opr_end = 0;
    static datetime opr_close = 0;
    static datetime safe_read_time = 0;
    static double opr_high = 0.0;
    static double opr_low  = 0.0;
    static int    opr_day  = -1;   
    MqlDateTime   dt;
    TimeCurrent(dt);    
    
    // On ne rentre ici qu'une seule fois par jour, à minuit (ou au premier tick du jour)
    //-----------------------------------------------------------------------------------
    if (dt.day != opr_day)
    { 
        // Reset journalier
        //-----------------        
        opr_high = 0.0;
        opr_low  = 0.0;
        opr_day  = dt.day;        

        // On calcule les heures cibles une seule fois pour toute la journée
        //------------------------------------------------------------------
        string today_str = TimeToString(TimeCurrent(), TIME_DATE);
        opr_start = StringToTime(today_str + " " + IntegerToString(K_OPR_Start_Hour) + ":" + IntegerToString(K_OPR_Start_Min));
        safe_read_time = opr_start + (15 * 60); 
        opr_session = StringToTime(today_str + " " + IntegerToString(K_OPR_Session_Hour) + ":" + IntegerToString(K_OPR_Session_Min));
        opr_end = StringToTime(today_str + " " + IntegerToString(K_OPR_End_Hour) + ":" + IntegerToString(K_OPR_End_Min));
        opr_close = StringToTime(today_str + " " + IntegerToString(K_OPR_Close_Hour) + ":" + IntegerToString(K_OPR_Close_Min));
                             
        LOG.INFO("Nouvelle journée : Cible OPR fixée à " + TimeToString(opr_start), __FUNCTION__);
    }

    // ✅ VÉRIFICATION SESSION (Jour + Mois)
    //--------------------------------------
    if (!IsSessionValid())
    {
        // Annule les ordres si la session devient invalide
        //--------------------------------------------------
        if (OrdersTotal() > 0)
        {
            LOG.INFO("Session invalide - Annulation des ordres en attente", __FUNCTION__);
            DATAS.CancelPendingOrder();
        }
        return;
    }       

    // ✅ VÉRIFICATION : Une position est-elle ouverte aujourd'hui ?
    //------------------------------------------------------------------
    if (IsPositionOpenedToday(l_TickData))
    {
        // Position déjà ouverte aujourd'hui, plus d'ordres autorisés
        return;
    }
        
    // Clôture forcée à OPR_Close
    //---------------------------
    if (TimeCurrent() >= opr_close)
    {
        // S'il existe une position
        //-------------------------
        if (PositionsTotal() > 0)
        {
            // On ferme toutes les positions
            //------------------------------
            LOG.INFO("Clôture forcée des positions : OPR_Close", __FUNCTION__);
            DATAS.CloseOfPositions();            
        }
        // Annule les ordres en attente (on ne sais jamais !!!)
        //-----------------------------------------------------
        DATAS.CancelPendingOrder();
        return;
    }

  /*  // Gestion des positions ouvertes (BE en RR)
    //------------------------------------------
    if (K_CStrat_Apply_BE)
    {
        ManagePositions();
    }*/
    

    // Logique de récupération de l'opr high et low
    //---------------------------------------------
    if (TimeCurrent() >= safe_read_time)
    {
        if (opr_high == 0.0 || opr_low == 0.0)
        {
            double high_buf[], low_buf[];
            
            // On demande la bougie d'ouverture
            //---------------------------------
            if (CopyHigh(Symbol(), PERIOD_M15, opr_start, 1, high_buf) == 1) 
            {
                opr_high = high_buf[0];
                LOG.INFO("OPR High enregistré: " + DoubleToString(opr_high, _Digits), __FUNCTION__);
            }
            else
            {
                LOG.WARNING("Impossible de lire OPR High", __FUNCTION__);
                return;
            }
            
            if (CopyLow(Symbol(), PERIOD_M15, opr_start, 1, low_buf) == 1) 
            {
                opr_low = low_buf[0];
                LOG.INFO("OPR Low enregistré: " + DoubleToString(opr_low, _Digits), __FUNCTION__);
            }
            else
            {
                LOG.WARNING("Impossible de lire OPR Low", __FUNCTION__);
                return;
            }                        
        }
    }
    else
    {
        return;  // Trop tôt
    }

    // Annulation de tout ordre non exécuté après OPR_End
    //---------------------------------------------------
    if (TimeCurrent() >= opr_end)
    {
        // Si un ordre existe
        //-------------------                
        if (OrdersTotal() > 0)   // Nombre d'ordre en attente différent de 0
        {
            // Annulation des ordres stop restants
            // -----------------------------------
            LOG.INFO("OPR - End dépassé - Annulation ordres en attente", __FUNCTION__);
            DATAS.CancelPendingOrder();
        }
        return;
    }

    // === ANALYSE INDICATEURS ===
    ENUM_TREND st_trend = eT_Unknown;
    ENUM_TREND ema_trend = eT_Unknown;
    
    if (!CheckSuperTrend(st_trend)) return;
    if (!CheckEMA(ema_trend)) return;

    // SI ORDRE EN ATTENTE, VERIFIER VALIDITE
    //---------------------------------------
    if (HasPendingOrderForSymbol())
    {

        // Vérifier si conditions toujours valides
        //----------------------------------------
        if (st_trend != ema_trend)
        {
            LOG.INFO("Divergence ST/EMA - Annulation ordre", __FUNCTION__);
            DATAS.CancelPendingOrder();
        }
        return;  // Un ordre existe déjà         
    }

    // Analyse OPR (Seulement si pas de trade en cours)
    //-------------------------------------------------
    if (HasPositionForSymbol()) return; 

    // Convergence obligatoire
    //------------------------
    if (st_trend != ema_trend) return;

    // Recherche de l'offset
    //----------------------
    double offset = K_OPR_Offset_Points;

    //--------------------
    // Contrôle si achat
    //--------------------
    if ((st_trend == eT_Bull) && (TimeCurrent() >= opr_session) && (TimeCurrent() < opr_end))
    {
        if (l_TickData.ask > opr_high + offset)
        {
            // On est en dehors du range OPR
            //-------------------------------
            LOG.INFO("Range OPR déjà cassé par le haut", __FUNCTION__);
            return;
        }
        else
        {
            // On place l'ordre buy stop
            //--------------------------
            l_NoDetection = DATAS.GetNewDetection();
            DATAS.GetData(l_NoDetection, l_Datas);
            l_Datas.Trend  = eT_Bull;
            l_Datas.Entry  = opr_high + offset;
            l_Datas.StopLoss    = this.FindStop(l_Datas);
            l_Datas.TakeProfit  = l_Datas.Entry + K_OPR_RiskReward * (l_Datas.Entry - l_Datas.StopLoss);
            l_DetectionOk  = true;
            LOG.INFO("Ordre BUY STOP placé", __FUNCTION__);            
        }
    }

    //--------------------
    // Contrôle si vente
    //--------------------    
    else if ((st_trend == eT_Bear) && (TimeCurrent() >= opr_session) && (TimeCurrent() < opr_end))
    {
        if (l_TickData.bid < opr_low - offset)
        {
            // On est en dehors du range OPR
            //-------------------------------
            LOG.INFO("Range OPR déjà cassé par le bas", __FUNCTION__);
            return;
        }
        else
        {
            // On place l'ordre sell stop
            //--------------------------
            l_NoDetection = DATAS.GetNewDetection();
            DATAS.GetData(l_NoDetection, l_Datas);
            l_Datas.Trend  = eT_Bear;
            l_Datas.Entry  = opr_low - offset;
            l_Datas.StopLoss    = this.FindStop(l_Datas);
            l_Datas.TakeProfit  = l_Datas.Entry - K_OPR_RiskReward * (l_Datas.StopLoss - l_Datas.Entry);
            l_DetectionOk  = true;
            LOG.INFO("Ordre SELL STOP placé", __FUNCTION__);            
        }
    }

    // Gère les paramètres de la détection + Marquage
    //-----------------------------------------------
    if (l_DetectionOk)
    {        
        l_Datas.Size = MONEY.CalculateLotSize(l_Datas);

        // Contrôles budgétaires
        //----------------------        
        if (l_Datas.Size <= 0.0)
        {
            LOG.WARNING("Taille de lot invalide", __FUNCTION__);
            return;
        }

        // Détection acceptée
        //-------------------
        l_Header = LOG.InfosLogOperation(DATAS.GetStrategyName(), l_Datas.No_detection, Symbol());
        LOG.INFO(l_Header +
                 " : Opportunité " + TrendToString(l_Datas.Trend) +
                 " : Taille = " + DoubleToString(l_Datas.Size    , MONEY.GetDigitLot()) +
                 " , Entry = " + DoubleToString(l_Datas.Entry   , Digits()) +
                 " , SL = " + DoubleToString(l_Datas.StopLoss, Digits()) +
                 " , TP = " + DoubleToString(l_Datas.TakeProfit, Digits()), __FUNCTION__);

        // Enregistre les données de la détection
        //---------------------------------------
        DATAS.SetData(l_NoDetection, l_Datas);

        // Envoi l'ordre au broker
        //------------------------
        if (st_trend != ema_trend)
        {
            LOG.INFO(" Invalidation immédiate - ST != EMA", __FUNCTION__);
            return;
        }
        BROKER.SendOrder(DATAS.GetStrategyName(), l_Datas);
    }    
}

//+------------------------------------------------------------------+
//| ManagePositions                                                  |
//| Gestion des positions                                            |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CStrategy::ManagePositions(void)
{
    ApplyBreakEven();
}
//////////////////////////////////////////////////////////
//                                                      //
//                P R I V A T E                         //
//                                                      //
//////////////////////////////////////////////////////////
//+------------------------------------------------------------------+
//| IsPositionOpenedToday                                            |
//| Détecte si une position est ouverte, verrouille si oui           |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  TRUE si position déjà ouverte aujourd'hui                       |
//+------------------------------------------------------------------+
bool CStrategy::IsPositionOpenedToday(const MqlTick &i_tick)
{
    // Variables statiques pour le verrouillage
    //------------------------------------------
    MqlDateTime dt;
    TimeCurrent(dt);
    datetime day_start;
    int    l_Deals;
    
    // Reset à minuit
    //---------------
    if (dt.day != m_LockedDay)
    {
        m_LockedDay = dt.day;
        m_PositionOpened = false;
        LOG.INFO("✅ Nouveau jour - Verrouillage réinitialisé", __FUNCTION__);
    }
    
    // Si déjà verrouillé, retourner TRUE directement
    //------------------------------------------------
    if (m_PositionOpened)
    {
        return(true);
    }
    
    // ✅ DÉTECTION : Y a-t-il une transaction aujourd'hui ?
    //-------------------------------------------------------
    day_start = StringToTime(TimeToString(TimeCurrent(), TIME_DATE) + " 00:00");
    
    // Sélection de l'historique
    //--------------------------
    if (!HistorySelect(day_start, TimeCurrent())) return(false);
    l_Deals = HistoryDealsTotal();
    for(int i = l_Deals - 1; i >= 0; i--)
    {
        ulong l_Ticket = HistoryDealGetTicket(i);

        if (HistoryDealGetString(l_Ticket, DEAL_SYMBOL) != Symbol()) continue;
        if(HistoryDealGetInteger(l_Ticket, DEAL_MAGIC) != (K_Magic + I_Robot_ID)) continue;

        long l_EntryType = HistoryDealGetInteger(l_Ticket, DEAL_ENTRY);

        // 🔒 Nous ne verrouillons QUE quand il y a eu une entrée
        //-------------------------------------------------------
        if (l_EntryType == DEAL_ENTRY_IN)
        {
            LOG.INFO("🔒 Position ouverte trouvée dans l'historique d'aujourd'hui", __FUNCTION__);
            m_PositionOpened = true;
            return(true);
        }
    }

    // 🔒 Vérifier si le prix a déjà cassé le niveau d'entrée de l'ordre
    //------------------------------------------------------------------
    for (int i = OrdersTotal() - 1; i >= 0; i--)
    {
        ulong l_Ticket = OrderGetTicket(i);

        if (OrderGetString(ORDER_SYMBOL) != Symbol()) continue;
        if (OrderGetInteger(ORDER_MAGIC) != (K_Magic + I_Robot_ID)) continue;

        double entry = OrderGetDouble(ORDER_PRICE_OPEN);
        long type    = OrderGetInteger(ORDER_TYPE);

        // BUY STOP cassé
        //---------------
        if (type == ORDER_TYPE_BUY_STOP && i_tick.ask >= entry)
        {
            LOG.INFO("🔒 Cassure OPR détectée — verrouillage journée (BUY)", __FUNCTION__);
            m_PositionOpened = true;
            return(true);
        }

        // SELL STOP cassé
        //----------------
        if (type == ORDER_TYPE_SELL_STOP && i_tick.bid <= entry)
        {
            LOG.INFO("🔒 Cassure OPR détectée — verrouillage journée (SELL)", __FUNCTION__);
            m_PositionOpened = true;
            return(true);
        }    
    }

    // VERIFIER SI POSITION OUVERTE ACTUELLEMENT
    //------------------------------------------
    for(int i = PositionsTotal() - 1; i >= 0; i--)
    {
        ulong l_Ticket = PositionGetTicket(i);

        if (PositionGetString(POSITION_SYMBOL) != Symbol()) continue;

        if (PositionGetInteger(POSITION_MAGIC) != (K_Magic + I_Robot_ID)) continue;

        LOG.INFO("🔒 Position détectée (ouverte actuellement)", __FUNCTION__);
        m_PositionOpened = true;
        return(true);
    }
    
    // Aucune position ouverte
    //------------------------
    return(false);
}

//+------------------------------------------------------------------+
//| IsSessionValid                                                   |
//|  Vérifie si le jour et le mois sont valides pour trader          |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  TRUE si le jour et le mois sont valides                         |
//+------------------------------------------------------------------+
bool CStrategy::IsSessionValid(void)
{
    // Variables locales
    //------------------
    string sym = Symbol();
    MqlDateTime dt;
    TimeCurrent(dt);

    // NAS100 : exclure avril
    //-----------------------
    if (sym == "US100.cash" && dt.mon == 4) return(false);

    // XAUUSD : exclure mars et octobre
    //---------------------------------
    if (sym == "XAUUSD" && (dt.mon == 3 || dt.mon == 10)) return(false);

    // DE30EUR : uniquement lundi–jeudi
    //---------------------------------
    if (sym == "GER40.cash" && (dt.day_of_week < 1 || dt.day_of_week > 4)) return(false);

    // Autres actifs : toujours valides
    //---------------------------------
    return(true);
}

//+------------------------------------------------------------------+
//| HasPositionForSymbol                                             |
//| Détecte si une position est ouverte pour un actif                |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  TRUE si une position est ouverte                                |
//+------------------------------------------------------------------+
bool CStrategy::HasPositionForSymbol(void)
{
    // Recherche les positions liées au symbol
    //----------------------------------------
    for (int i = PositionsTotal() - 1; i >= 0; i--)
    {
        ulong l_Ticket = PositionGetTicket(i);
        if (PositionGetString(POSITION_SYMBOL) != Symbol()) continue;
        if (PositionGetInteger(POSITION_MAGIC) != (K_Magic + I_Robot_ID)) continue;
        return(true);
    }
    // Aucune position ouverte
    //------------------------
    return(false);
}

//+------------------------------------------------------------------+
//| HasPendingOrderForSymbol                                         |
//| Détecte si une ordre est en attente pour un actif                |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  TRUE si une ordre est en attente                                |
//+------------------------------------------------------------------+
bool CStrategy::HasPendingOrderForSymbol(void)
{
    // Recherche les ordres liées au symbol
    //-------------------------------------
    for (int i = OrdersTotal() - 1; i >= 0; i--)
    {
        ulong l_Ticket = OrderGetTicket(i);
        if (OrderGetString(ORDER_SYMBOL) != Symbol()) continue;
        if (OrderGetInteger(ORDER_MAGIC) != (K_Magic + I_Robot_ID)) continue;
        return(true);
    }
    // Aucun ordre en attente
    //-----------------------
    return(false);
}

//+------------------------------------------------------------------+
//| FindStop                                                         |
//| Calcul le stop loss                                              |
//| INPUT:                                                           |
//|  Données de la détection                                         |
//| OUTPUT:                                                          |
//|  0.0 si le prix ne peux être trouvé                              |
//|  Prix du stop loss                                               |
//+------------------------------------------------------------------+
double CStrategy::FindStop(const STRUCT_STRATEGY &i_datas)
{
    // OPR High et OPR Low
    //--------------------
    
    // Variables statiques (pour qu'elles gardent leur valeur entre les ticks)
    //------------------------------------------------------------------------
    static datetime opr_start = 0;
    static datetime safe_read_time = 0;
    static double opr_high = 0.0;
    static double opr_low  = 0.0;
    static int    opr_day  = -1;

    MqlDateTime dt;
    TimeCurrent(dt);


    // On ne rentre ici qu'une seule fois par jour, à minuit (ou au premier tick du jour)
    //-----------------------------------------------------------------------------------
    if (dt.day != opr_day)
    {
        opr_high = 0.0;
        opr_low  = 0.0;
        opr_day  = dt.day;

        // On calcule les heures CIBLES une seule fois pour toute la journée
        //------------------------------------------------------------------
        string today_str = TimeToString(TimeCurrent(), TIME_DATE);
        opr_start = StringToTime(today_str + " " + 
                                 IntegerToString(K_OPR_Start_Hour) + ":" + 
                                 IntegerToString(K_OPR_Start_Min));
        safe_read_time = opr_start + (15 * 60);
        
        LOG.INFO("Nouvelle journée : Cible OPR fixée à " + TimeToString(opr_start), __FUNCTION__);
    }


    // On vérifie l'heure et si on a besoin des données
    //-------------------------------------------------
    if (TimeCurrent() >= safe_read_time)
    {
        if (opr_high == 0.0 || opr_low == 0.0)
        {
            double high_buf[], low_buf[];            
            // On demande la bougie de 16h30
            //-------------------------------
            if (CopyHigh(Symbol(), PERIOD_M15, opr_start, 1, high_buf) == 1) 
            {
                opr_high = high_buf[0];
                LOG.INFO("OPR High enregistré: " + DoubleToString(opr_high, _Digits), __FUNCTION__);
            }
            else
            {
                LOG.WARNING("Impossible de lire OPR High", __FUNCTION__);
            }
            
            if (CopyLow(Symbol(), PERIOD_M15, opr_start, 1, low_buf) == 1) 
            {
                opr_low = low_buf[0];
                LOG.INFO("OPR Low enregistré: " + DoubleToString(opr_low, _Digits), __FUNCTION__);
            }
            else
            {
                LOG.WARNING("Impossible de lire OPR Low", __FUNCTION__);
            }                        
        }
    }
    // Retourne le milieu de range
    //----------------------------
   return((opr_high + opr_low) / 2.0);
}

//+------------------------------------------------------------------+
//| CheckSuperTrend                                                  |
//| Vérifie direction ST (bougie clôturé)                            |
//| INPUT:                                                           |
//|  Données sur la tendance                                         |
//| OUTPUT:                                                          |
//|  TRUE si on a une tendance de la ST                              |
//+------------------------------------------------------------------+
bool CStrategy::CheckSuperTrend(ENUM_TREND &i_trend)
{
    // Variable locale
    //-----------------
    double st_direction[];

    // Buffer de la supertrend
    //------------------------
    if (CopyBuffer(m_HandleST, 2, 1, 1, st_direction) != 1)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "SuperTrend indisponible", __FUNCTION__);
        return(false);
    }    
    ArraySetAsSeries(st_direction, true);

    // Vérification de la tendance
    //----------------------------
    if (st_direction[0] > 0.0)
    {
        i_trend = eT_Bull;
    }
    else if (st_direction[0] < 0.0)
    {
        i_trend = eT_Bear;
    }
    else
    {
        return(false);
    }
    return(true);
}

//+------------------------------------------------------------------+
//| CheckEMA                                                         |
//| Vérifie EMA20 vs EMA50 (bougie clôturée)                         |
//| INPUT:                                                           |
//|  Données sur la tendance                                         |
//| OUTPUT:                                                          |
//|  TRUE si on a une tendance sur les EMAs                          |
//+------------------------------------------------------------------+
bool CStrategy::CheckEMA(ENUM_TREND &i_trend)
{
    // Variable locale
    //-----------------
    double ema20[];
    double ema50[];

    // Buffer des EMAs
    //----------------
    if (CopyBuffer(m_HandleEMA20, 0, 1, 1, ema20) != 1)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "EMA20 indisponible", __FUNCTION__);
        return(false);
    }    
    if (CopyBuffer(m_HandleEMA50, 0, 1, 1, ema50) != 1)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "EMA50 indisponible", __FUNCTION__);
        return(false);
    }    
    ArraySetAsSeries(ema20, true);
    ArraySetAsSeries(ema50, true);

    // Vérification de la tendance
    //----------------------------
    if (ema20[0] > ema50[0])
    {
        i_trend = eT_Bull;
    }
    else if (ema20[0] < ema50[0])
    {
        i_trend = eT_Bear;
    }
    else
    {
        return(false);
    }
    return(true);
}

//+------------------------------------------------------------------+
//| ApplyBreakEven                                                   |
//| Gestion des positions avec mise au breakeven (+ buffer)          |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CStrategy::ApplyBreakEven(void)
{
    // Variables locales
    //------------------
    MqlTradeRequest     l_Request;
    MqlTradeResult      l_Result;
    ulong    l_Ticket;
    ulong    l_Magic;
    string   l_Symbol;
    double   l_OpenPrice;
    double   l_CurrentSL;
    double   l_CurrentTP;
    double   l_CurrentPrice;
    double   l_CurrentProfit;
    double   l_Ratio;
    double   l_InitialRisk;
    double   l_NewSL;              // ✅ NOUVEAU : SL calculé avec buffer
    double   l_Point;              // ✅ NOUVEAU : valeur du point
    bool     l_Update;
    long     l_Type;
    int      l_Digits;

    // Gestion du BreakEven
    //---------------------
    for (int i = PositionsTotal() - 1; i >= 0; i--)
    {
        l_Ticket = PositionGetTicket(i);
        l_Symbol = PositionGetString(POSITION_SYMBOL);
        
        // Filtre sur symbole et magic
        //----------------------------
        if(l_Symbol != Symbol()) continue;
        if(PositionGetInteger(POSITION_MAGIC) != (K_Magic + I_Robot_ID)) continue;

        // Récupération des données de position
        //-------------------------------------
        l_OpenPrice    = PositionGetDouble(POSITION_PRICE_OPEN);
        l_CurrentSL    = PositionGetDouble(POSITION_SL);
        l_CurrentTP    = PositionGetDouble(POSITION_TP);
        l_CurrentPrice = PositionGetDouble(POSITION_PRICE_CURRENT);
        l_Type         = PositionGetInteger(POSITION_TYPE);
        l_Magic        = PositionGetInteger(POSITION_MAGIC);
        l_Digits       = (int)SymbolInfoInteger(l_Symbol, SYMBOL_DIGITS);
        l_Point        = SymbolInfoDouble(l_Symbol, SYMBOL_POINT);  // ✅ Valeur du point

        // Calcul du risque initial
        //-------------------------
        l_InitialRisk = MathAbs(l_OpenPrice - l_CurrentSL);
        if(l_InitialRisk == 0) continue;

        // Calcul du profit actuel en points
        //----------------------------------
        l_CurrentProfit = 0;
        if(l_Type == POSITION_TYPE_BUY)
        {
            l_CurrentProfit = l_CurrentPrice - l_OpenPrice;
        }
        else 
        {
            l_CurrentProfit = l_OpenPrice - l_CurrentPrice;
        }
        
        // Calcul du ratio RR
        //-------------------
        l_Ratio = l_CurrentProfit / l_InitialRisk;

        // Vérification si BE doit être appliqué
        //--------------------------------------
        if(l_Ratio >= K_OPR_BreakEven_R)
        {
            l_Update = false;
            
            // ✅ CALCUL DU NOUVEAU SL AVEC BUFFER
            //------------------------------------
            if(l_Type == POSITION_TYPE_BUY)
            {
                // BUY : Entry + Buffer (protège du spread)
                //------------------------------------------
                l_NewSL = l_OpenPrice + (K_Buffer_BE * l_Point);
                
                // Vérifier si SL encore sous le nouveau BE
                //------------------------------------------
                if(l_CurrentSL < l_NewSL)
                {
                    l_Update = true;
                }
            }
            else  // POSITION_TYPE_SELL
            {
                // SELL : Entry - Buffer (protège du spread)
                //-------------------------------------------
                l_NewSL = l_OpenPrice - (K_Buffer_BE * l_Point);
                
                // Vérifier si SL encore au-dessus du nouveau BE
                //-----------------------------------------------
                if(l_CurrentSL > l_NewSL)
                {
                    l_Update = true;
                }
            }

            // Si mise à jour nécessaire
            //--------------------------
            if(l_Update)
            {
                // Prépare la requête
                //-------------------
                ZeroMemory(l_Request);
                ZeroMemory(l_Result);

                l_Request.action   = TRADE_ACTION_SLTP;
                l_Request.position = l_Ticket;
                l_Request.symbol   = l_Symbol;
                l_Request.sl       = NormalizeDouble(l_NewSL, l_Digits);  // ✅ Utilise le nouveau SL
                l_Request.tp       = l_CurrentTP;
                l_Request.magic    = l_Magic;

                // Envoi de la requête
                //--------------------
                ResetLastError();
                if (!OrderSend(l_Request, l_Result))
                {
                    LOG.ERROR("OrderSend BE échec : " + ErrorToString(GetLastError()), __FUNCTION__);
                }
                else
                {
                    // Vérification du retcode
                    //------------------------
                    if(l_Result.retcode == TRADE_RETCODE_DONE || 
                       l_Result.retcode == TRADE_RETCODE_PLACED ||
                       l_Result.retcode == TRADE_RETCODE_DONE_PARTIAL)
                    {
                        LOG.INFO("✅ BE appliqué au Ticket #" + IntegerToString(l_Ticket) + 
                                 " | Ratio : " + DoubleToString(l_Ratio, 2) + "R" +
                                 " | Nouveau SL : " + DoubleToString(l_NewSL, l_Digits) + 
                                 " (Entry + " + DoubleToString(K_Buffer_BE, 0) + " pts)", __FUNCTION__);
                    }
                    else
                    {
                        LOG.WARNING("⚠️ BE refusé pour Ticket #" + IntegerToString(l_Ticket) + 
                                   " | Retcode : " + IntegerToString(l_Result.retcode) + 
                                   " | " + l_Result.comment, __FUNCTION__);
                    }
                }
            }
        }                                
    }
}