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
#include <BB_ADX_EXPERT/DST_originel.mqh>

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
  
    // Données des indicateurs et SBA
    //--------------------------------
    int     m_HandleMMA50;    // Handle MMA50

    // ✅ DONNÉES SBA — Source unique de vérité
    //-------------------------------------------
    double          m_SbaHigh;             // Plus haut 00h-09h
    double          m_SbaLow;              // Plus bas 00h-09h
    double          m_SbaMid;              // Milieu du range
    int             m_SbaDay;              // Jour courant (pour reset)
    datetime        m_SbaStart;            // 00h00
    datetime        m_SbaSession;          // 09h00
    datetime        m_SbaEnd;              // 13h00
    datetime        m_SbaClose;            // 20h00
    bool            m_OrdersPlaced;        // Flag ordres placés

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
    bool     CheckMMA50(ENUM_TREND &i_trend);
    void     ApplyBreakEven(const MqlTick &i_tick);    
    void     ForceCloseAll(void);
    bool     IsSessionValid(void);
    datetime ConvertParisToServer(int hour, int minute);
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

    void CloseOfPositions() { ForceCloseAll(); }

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

    // ✅ INITIALISER SBA (source unique de vérité)
    //---------------------------------------------
    m_SbaHigh       = 0.0;
    m_SbaLow        = 0.0;
    m_SbaMid        = 0.0;
    m_SbaDay        = -1;
    m_SbaStart      = 0;
    m_SbaSession    = 0;
    m_SbaEnd        = 0;
    m_SbaClose      = 0;
    m_OrdersPlaced  = false;

    // ✅ INITIALISER LE VERROUILLAGE
    //--------------------------------
    m_LockedDay = -1;
    m_PositionOpened = false;    
    
    // Configure la classe pour les données
    //-------------------------------------
    if (!DATAS.Config(i_strategy_name, i_period, i_folder)) return(false);

    // TODO : Initialisation des spécificités de la stratégie
    //-------------------------------------------------------

    // Initialisation
    //---------------
    m_HandleMMA50  = INVALID_HANDLE;

    // Création des handles pour les indicateurs

    // MMA50
    //------
    m_HandleMMA50  = iMA(Symbol(), K_SBA_TF, K_CStrat_MMA, 0, MODE_MMA, PRICE_CLOSE);
    if (m_HandleMMA50 == INVALID_HANDLE)
    {
        LOG.ERROR(DATAS.GetStrategyName() + "Impossible d'initialiser l'indicateur MMA50 !!!", __FUNCTION__);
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

    // TODO : Terminaison des spécificités de la stratégie
    //----------------------------------------------------

    if (m_HandleMMA50 != INVALID_HANDLE) IndicatorRelease(m_HandleMMA50);
}

//+--------------------------------------------------------------------+
//| Detection                                                          |
//| Analyse la stratégie en cas de nouvelle bougie                     |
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
    STRUCT_SYMBOL_CONFIG     l_Config = GetSymbolConfig(I_Symbol_Key);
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

    // Données statiques pour le range asiatique 00h-09h
    //--------------------------------------------------
    MqlDateTime     dt;
    TimeCurrent(dt);    
    
    // Reset journalier à minuit
    //---------------------------
    if (dt.day != m_SbaDay)
    {
        m_SbaHigh = 0.0;
        m_SbaLow  = 0.0;
        m_SbaMid  = 0.0;
        m_SbaDay  = dt.day;
        m_OrdersPlaced = false;

        // Calcule les horaires SBA pour le jour (conversion Paris → Serveur FTMO)
        //------------------------------------------------------------------------
        m_SbaStart      = ConvertParisToServer(0, 0);       // 00h00 Paris
        m_SbaSession    = ConvertParisToServer(9, 0);       // 09h00 Paris
        m_SbaEnd        = ConvertParisToServer(13, 0);      // 13h00 Paris
        m_SbaClose      = ConvertParisToServer(20, 0);      // 20h00 Paris

        LOG.INFO("Nouvelle journée SBA | Start=" + TimeToString(m_SbaStart) +
                 " | Session=" + TimeToString(m_SbaSession) +
                 " | End="     + TimeToString(m_SbaEnd) +
                 " | Close="   + TimeToString(m_SbaClose), __FUNCTION__);
    }

    // ✅ VÉRIFICATION SESSION (Jour + Mois)
    //--------------------------------------
    if (!IsSessionValid())
    {
        if (HasPendingOrderForSymbol())
        {
            LOG.INFO("Session invalide - Annulation des ordres en attente", __FUNCTION__);
            DATAS.CancelPendingOrder();
        }
        return;
    }       

    // ✅ VÉRIFICATION : Une position est-elle ouverte aujourd'hui ?
    //-------------------------------------------------------------
    if (IsPositionOpenedToday(l_TickData))
    {
        // Clôture forcée à 20h00
        //-----------------------
        if (TimeCurrent() >= m_SbaClose)
        {
            LOG.INFO("Clôture forcée des positions : SBA_Close (20h00)", __FUNCTION__);
            ForceCloseAll();            
        }
        return;
    }

    // ✅ VÉRIFICATION ZONE NEWS
    //-------------------------
    if (!PARAM.OutsideSecurityZone())
    {
        if (HasPendingOrderForSymbol())
        {
           LOG.INFO("🔴 Zone NEWS - Annulation des ordres en attente", __FUNCTION__);
           DATAS.CancelPendingOrder();
        }
        return;
    }
        
    // Clôture forcée à SBA_Close si position ouverte
    //-------------------------------------------------
    if (TimeCurrent() >= m_SbaClose)
    {
        if (PositionsTotal() > 0)
        {
            LOG.INFO("Clôture forcée des positions : SBA_Close", __FUNCTION__);
            ForceCloseAll();            
        }
        DATAS.CancelPendingOrder();
        return;
    }

    // Scanne le range asiatique 00h-09h (rescanned à chaque bougie)
    //--------------------------------------------------------------
    if (TimeCurrent() >= m_SbaStart && TimeCurrent() < m_SbaSession)
    {
        int bar_at_start = iBarShift(Symbol(), K_SBA_TF, m_SbaStart, false);
        if (bar_at_start == -1)
        {
            LOG.WARNING("Impossible de trouver la bougie à 00h00", __FUNCTION__);
            return;
        }

        double high_buf[], low_buf[];
        int nb = bar_at_start + 1;

        if (CopyHigh(Symbol(), K_SBA_TF, 0, nb, high_buf) == nb)
        {
            m_SbaHigh = 0.0;
            for(int i = 0; i < nb; i++)
                if (high_buf[i] > m_SbaHigh) m_SbaHigh = high_buf[i];
        }
        if (CopyLow(Symbol(), K_SBA_TF, 0, nb, low_buf) == nb)
        {
            m_SbaLow = 999999.0;
            for(int i = 0; i < nb; i++)
                if (low_buf[i] < m_SbaLow) m_SbaLow = low_buf[i];
        }
        m_SbaMid = (m_SbaHigh + m_SbaLow) / 2.0;
        return;
    }

    // Annulation des ordres non exécutés après SBA_End (13h00)
    //---------------------------------------------------------
    if (TimeCurrent() >= m_SbaEnd)
    {
        if (HasPendingOrderForSymbol())
        {
            LOG.INFO("SBA - End dépassé (13h00) - Annulation ordres en attente", __FUNCTION__);
            DATAS.CancelPendingOrder();
        }
        return;
    }

    // ✅ PLACEMENT DES ORDRES À 09h00
    //---------------------------------
    if (TimeCurrent() >= m_SbaSession && TimeCurrent() < m_SbaEnd && !m_OrdersPlaced && HasPendingOrderForSymbol() == false)
    {
        m_OrdersPlaced = true;

        // Vérifier que le range a bien été scanné
        //------------------------------------------
        if (m_SbaHigh == 0.0 || m_SbaLow == 0.0)
        {
            LOG.WARNING("Range SBA non disponible, skip session", __FUNCTION__);
            return;
        }

        // Vérifier que prix n'est pas déjà hors du range
        //------------------------------------------------
        double buffer_pips = I_Buffer_Points * I_Pip_Value;
        double mid = (l_TickData.ask + l_TickData.bid) / 2.0;

        if (mid > m_SbaHigh + buffer_pips)
        {
            LOG.INFO("Prix déjà au-dessus du range (haut cassé), skip session", __FUNCTION__);
            return;
        }
        if (mid < m_SbaLow - buffer_pips)
        {
            LOG.INFO("Prix déjà au-dessous du range (bas cassé), skip session", __FUNCTION__);
            return;
        }

        // Détermine le biais selon I_Bias_Mode
        //--------------------------------------
        ENUM_TREND bias_trend = eT_Unknown;
        
        if (I_Bias_Mode == eBias_BuyOnly)
        {
            bias_trend = eT_Bull;
        }
        else if (I_Bias_Mode == eBias_SellOnly)
        {
            bias_trend = eT_Bear;
        }
        else if (I_Bias_Mode == eBias_Neutral)
        {
            // Filtre avec MM50
            if (!CheckMMA50(bias_trend))
            {
                LOG.WARNING("MMA50 indisponible, skip biais Neutral", __FUNCTION__);
                return;
            }
        }

        // Gestion du BUY
        //---------------
        if (bias_trend == eT_Bull)
        {
            l_NoDetection = DATAS.GetNewDetection();
            DATAS.GetData(l_NoDetection, l_Datas);
            l_Datas.Trend      = eT_Bull;
            l_Datas.Entry      = m_SbaHigh + buffer_pips;
            l_Datas.StopLoss   = FindStop(l_Datas);
            l_Datas.TakeProfit = l_Datas.Entry + K_TP_Override * (l_Datas.Entry - l_Datas.StopLoss);
            l_DetectionOk      = true;
            LOG.INFO("Ordre BUY STOP préparé à " + DoubleToString(l_Datas.Entry, _Digits), __FUNCTION__);            
        }
        // Gestion du SELL
        //----------------
        else if (bias_trend == eT_Bear)
        {
            l_NoDetection = DATAS.GetNewDetection();
            DATAS.GetData(l_NoDetection, l_Datas);
            l_Datas.Trend      = eT_Bear;
            l_Datas.Entry      = m_SbaLow - buffer_pips;
            l_Datas.StopLoss   = FindStop(l_Datas);
            l_Datas.TakeProfit = l_Datas.Entry - K_TP_Override * (l_Datas.StopLoss - l_Datas.Entry);
            l_DetectionOk      = true;
            LOG.INFO("Ordre SELL STOP préparé à " + DoubleToString(l_Datas.Entry, _Digits), __FUNCTION__);            
        }

        // Envoie l'ordre
        //---------------
        if (l_DetectionOk)
        {        
            l_Datas.Size = MONEY.CalculateLotSize(l_Datas);

            if (l_Datas.Size <= 0.0)
            {
                LOG.WARNING("Taille de lot invalide", __FUNCTION__);
                return;
            }

            l_Header = LOG.InfosLogOperation(DATAS.GetStrategyName(), l_Datas.No_detection, Symbol());
            LOG.INFO(l_Header +
                     " : Opportunité " + TrendToString(l_Datas.Trend) +
                     " : Taille = "    + DoubleToString(l_Datas.Size,       MONEY.GetDigitLot()) +
                     " , Entry = "     + DoubleToString(l_Datas.Entry,      _Digits) +
                     " , SL = "        + DoubleToString(l_Datas.StopLoss,   _Digits) +
                     " , TP = "        + DoubleToString(l_Datas.TakeProfit, _Digits), __FUNCTION__);

            DATAS.SetData(l_NoDetection, l_Datas);
            BROKER.SendOrder(DATAS.GetStrategyName(), l_Datas);
        }
    }
}

//+------------------------------------------------------------------+
//| ManagePositions                                                  |
//| Appelée à chaque tick depuis OnTick()                            |
//| Gère dans l'ordre :                                              |
//|  1. Zone NEWS  → annulation immédiate des ordres en attente      |
//|  2. BreakEven  → déplacement du SL si ratio atteint              |
//|  3. Divergence ST/EMA → annulation si conditions invalides       |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CStrategy::ManagePositions(void)
{
    // Variables locales
    //------------------
    MqlTick              l_Tick;
    STRUCT_SYMBOL_CONFIG l_Config    = GetSymbolConfig(I_Symbol_Key);

    // Lecture du tick courant
    //------------------------
    if (!SymbolInfoTick(Symbol(), l_Tick))
    {
        LOG.WARNING("ManagePositions : Impossible de lire le tick", __FUNCTION__);
        return;
    }
    
    // Annulation ordres non déclenchés après 13h00
    //----------------------------------------------
    if (TimeCurrent() >= m_SbaEnd && m_SbaEnd > 0)
    {
        if (HasPendingOrderForSymbol())
        {
            LOG.INFO("ManagePositions : 13h00 dépassé - Annulation ordres", __FUNCTION__);
            DATAS.CancelPendingOrder();
        }
        
        if (PositionsTotal() == 0) return;        
    }
    
    // 1. FERMETURE FORCÉE À 20h00
    //------------------------------
    if (TimeCurrent() >= m_SbaClose && m_SbaClose > 0)
    {
        if (PositionsTotal() > 0)
        {
            LOG.INFO("🔒 20h00 - Clôture forcée de toutes les positions SBA", __FUNCTION__);
            ForceCloseAll();
        }
        if (HasPendingOrderForSymbol())
        {
            LOG.INFO("🔒 20h00 - Annulation des ordres en attente", __FUNCTION__);
            DATAS.CancelPendingOrder();
        }
        return;
    }

    // 2. ZONE NEWS : Priorité absolue
    //--------------------------------
    if (!PARAM.OutsideSecurityZone())
    {
        if (HasPendingOrderForSymbol())
        {
            LOG.INFO("🔴 Zone NEWS (tick) - Annulation immédiate des ordres", __FUNCTION__);
            DATAS.CancelPendingOrder();
        }

        // BE actif même en zone NEWS pour protéger les positions ouvertes
        //-----------------------------------------------------------------
        if (K_BE_Override > 0)
        {
            ApplyBreakEven(l_Tick);
        }
        return;
    }

    // 3. BREAKEVEN (si activé)
    //-------------------------
    if (K_BE_Override > 0)
    {
        ApplyBreakEven(l_Tick);
    }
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
//|  i_tick : tick courant                                           |
//| OUTPUT:                                                          |
//|  TRUE si position déjà ouverte aujourd'hui                       |
//+------------------------------------------------------------------+
bool CStrategy::IsPositionOpenedToday(const MqlTick &i_tick)
{
    MqlDateTime dt;
    TimeCurrent(dt);
    datetime day_start;
    int      l_Deals;
    
    // Reset à minuit
    //---------------
    if (dt.day != m_LockedDay)
    {
        m_LockedDay      = dt.day;
        m_PositionOpened = false;
        LOG.INFO("✅ Nouveau jour - Verrouillage réinitialisé", __FUNCTION__);
    }
    
    if (m_PositionOpened) return(true);
    
    // Détection via historique du jour
    //---------------------------------
    day_start = StringToTime(TimeToString(TimeCurrent(), TIME_DATE) + " 00:00");
    
    if (!HistorySelect(day_start, TimeCurrent())) return(false);
    l_Deals = HistoryDealsTotal();
    for(int i = l_Deals - 1; i >= 0; i--)
    {
        ulong l_Ticket = HistoryDealGetTicket(i);

        if (HistoryDealGetString(l_Ticket, DEAL_SYMBOL)                != Symbol())              continue;
        if (HistoryDealGetInteger(l_Ticket, DEAL_MAGIC)                != (K_Magic + I_Robot_ID)) continue;
        if (HistoryDealGetInteger(l_Ticket, DEAL_ENTRY)                != DEAL_ENTRY_IN)          continue;

        LOG.INFO("🔒 Position ouverte trouvée dans l'historique d'aujourd'hui", __FUNCTION__);
        m_PositionOpened = true;
        return(true);
    }

    // Détection via cassure du niveau d'entrée d'un ordre en attente
    //----------------------------------------------------------------
    for (int i = OrdersTotal() - 1; i >= 0; i--)
    {
        ulong l_Ticket = OrderGetTicket(i);

        if (OrderGetString(ORDER_SYMBOL)  != Symbol())              continue;
        if (OrderGetInteger(ORDER_MAGIC)  != (K_Magic + I_Robot_ID)) continue;

        double entry = OrderGetDouble(ORDER_PRICE_OPEN);
        long   type  = OrderGetInteger(ORDER_TYPE);

        if (type == ORDER_TYPE_BUY_STOP  && i_tick.ask >= entry)
        {
            LOG.INFO("🔒 Cassure OPR détectée — verrouillage journée (BUY)", __FUNCTION__);
            m_PositionOpened = true;
            return(true);
        }
        if (type == ORDER_TYPE_SELL_STOP && i_tick.bid <= entry)
        {
            LOG.INFO("🔒 Cassure OPR détectée — verrouillage journée (SELL)", __FUNCTION__);
            m_PositionOpened = true;
            return(true);
        }    
    }

    // Détection via positions ouvertes actuellement
    //-----------------------------------------------
    for(int i = PositionsTotal() - 1; i >= 0; i--)
    {
        ulong l_Ticket = PositionGetTicket(i);

        if (PositionGetString(POSITION_SYMBOL)  != Symbol())              continue;
        if (PositionGetInteger(POSITION_MAGIC)  != (K_Magic + I_Robot_ID)) continue;

        LOG.INFO("🔒 Position détectée (ouverte actuellement)", __FUNCTION__);
        m_PositionOpened = true;
        return(true);
    }
    
    return(false);
}

//+------------------------------------------------------------------+
//| IsSessionValid                                                   |
//| Vérifie si le jour et le mois sont valides pour trader           |
//| La configuration est lue depuis GetSymbolConfig()                |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  TRUE si le jour et le mois sont valides                         |
//+------------------------------------------------------------------+
bool CStrategy::IsSessionValid(void)
{
    STRUCT_SYMBOL_CONFIG l_Config = GetSymbolConfig(I_Symbol_Key);
    MqlDateTime          l_Dt;
    TimeCurrent(l_Dt);

    // Vérification des mois exclus
    //------------------------------
    for (int i = 0; i < l_Config.nb_excl_months; i++)
    {
        if (l_Dt.mon == l_Config.excluded_months[i]) return(false);
    }

    // Vérification des jours exclus
    //-------------------------------
    for (int i = 0; i < l_Config.nb_excl_days; i++)
    {
        if (l_Dt.day_of_week == l_Config.excluded_days[i]) return(false);
    }

    return(true);
}

//+------------------------------------------------------------------+
//| HasPositionForSymbol                                             |
//| Détecte si une position est ouverte pour l'actif                 |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  TRUE si une position est ouverte                                |
//+------------------------------------------------------------------+
bool CStrategy::HasPositionForSymbol(void)
{
    for (int i = PositionsTotal() - 1; i >= 0; i--)
    {
        ulong l_Ticket = PositionGetTicket(i);
        if (PositionGetString(POSITION_SYMBOL)  != Symbol())              continue;
        if (PositionGetInteger(POSITION_MAGIC)  != (K_Magic + I_Robot_ID)) continue;
        return(true);
    }
    return(false);
}

//+------------------------------------------------------------------+
//| HasPendingOrderForSymbol                                         |
//| Détecte si un ordre est en attente pour l'actif                  |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  TRUE si un ordre est en attente                                 |
//+------------------------------------------------------------------+
bool CStrategy::HasPendingOrderForSymbol(void)
{
    for (int i = OrdersTotal() - 1; i >= 0; i--)
    {
        ulong l_Ticket = OrderGetTicket(i);
        if (OrderGetString(ORDER_SYMBOL)  != Symbol())              continue;
        if (OrderGetInteger(ORDER_MAGIC)  != (K_Magic + I_Robot_ID)) continue;
        return(true);
    }
    return(false);
}

//+------------------------------------------------------------------+
//| FindStop                                                         |
//| Utilise les données SBA calculées dans Detection()               |
//| Retourne le SL selon I_SL_Mode (Mid ou Opposite)                 |
//| INPUT:                                                           |
//|  i_datas : données de la détection                               |
//| OUTPUT:                                                          |
//|  Prix du stop loss                                               |
//+------------------------------------------------------------------+
double CStrategy::FindStop(const STRUCT_STRATEGY &i_datas)
{
    // Vérifier que le range a bien été scanné dans Detection()
    //----------------------------------------------------------
    if (m_SbaHigh == 0.0 || m_SbaLow == 0.0)
    {
        LOG.WARNING("FindStop : Range SBA non disponible, retour 0", __FUNCTION__);
        return(0.0);
    }

    // Calcule le SL selon I_SL_Mode
    //-------------------------------
    switch(I_SL_Mode)
    {
        case eSL_Mid:
            return((m_SbaHigh + m_SbaLow) / 2.0);
            
        case eSL_Opposite:
            if (i_datas.Trend == eT_Bull)
                return(m_SbaLow);      // BUY : SL sur low
            else
                return(m_SbaHigh);     // SELL : SL sur high
            
        default:
            return((m_SbaHigh + m_SbaLow) / 2.0);
    }
}

//+------------------------------------------------------------------+
//| CheckMMA50                                                       |
//| Vérifie position du prix vs MMA50 (pour filtre Neutral)         |
//| INPUT:                                                           |
//|  i_trend : tendance détectée (par référence)                     |
//| OUTPUT:                                                          |
//|  TRUE si position OK (prix != MMA50)                             |
//+------------------------------------------------------------------+
bool CStrategy::CheckMMA50(ENUM_TREND &i_trend)
{
    double mma50_buf[];

    if (CopyBuffer(m_HandleMMA50, 0, 1, 1, mma50_buf) != 1)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "MMA50 indisponible", __FUNCTION__);
        return(false);
    }    
    ArraySetAsSeries(mma50_buf, true);

    MqlTick l_Tick;
    if (!SymbolInfoTick(Symbol(), l_Tick)) return(false);
    
    double mid = (l_Tick.ask + l_Tick.bid) / 2.0;
    
    if      (mid > mma50_buf[0]) i_trend = eT_Bull;
    else if (mid < mma50_buf[0]) i_trend = eT_Bear;
    else                         return(false);

    LOG.DEBUG("MMA50 = " + DoubleToString(mma50_buf[0], Digits()) +
              " | Trend = " + TrendToString(i_trend), __FUNCTION__);
    return(true);
}

//+------------------------------------------------------------------+
//| ApplyBreakEven                                                   |
//| Déplace le SL au niveau du prix d'entrée + buffer                |
//| dès que le ratio cible est atteint                               |
//| INPUT:                                                           |
//|  i_tick : tick courant (pour le spread)                          |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CStrategy::ApplyBreakEven(const MqlTick &i_tick)
{
    // Variables locales
    //------------------
    STRUCT_SYMBOL_CONFIG l_Config = GetSymbolConfig(I_Symbol_Key);
    MqlTradeRequest      l_Request;
    MqlTradeResult       l_Result;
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
    double   l_NewSL;
    double   l_Point;
    double   l_Spread;
    double   l_Buffer;
    bool     l_Update;
    long     l_Type;
    int      l_Digits;     

    for (int i = PositionsTotal() - 1; i >= 0; i--)
    {
        l_Ticket = PositionGetTicket(i);
        l_Symbol = PositionGetString(POSITION_SYMBOL);
        
        if (l_Symbol != Symbol())                                          continue;
        if (PositionGetInteger(POSITION_MAGIC) != (K_Magic + I_Robot_ID)) continue;

        l_OpenPrice    = PositionGetDouble(POSITION_PRICE_OPEN);
        l_CurrentSL    = PositionGetDouble(POSITION_SL);
        l_CurrentTP    = PositionGetDouble(POSITION_TP);
        l_CurrentPrice = PositionGetDouble(POSITION_PRICE_CURRENT);
        l_Type         = PositionGetInteger(POSITION_TYPE);
        l_Magic        = PositionGetInteger(POSITION_MAGIC);
        l_Digits       = (int)SymbolInfoInteger(l_Symbol, SYMBOL_DIGITS);
        l_Point        = SymbolInfoDouble(l_Symbol, SYMBOL_POINT);
        
        // ✅ FIX BE INFINI : SL déjà au-delà du prix d'entrée → BE déjà appliqué
        //------------------------------------------------------------------------
        if (l_Type == POSITION_TYPE_BUY  && l_CurrentSL >= l_OpenPrice)           continue;
        if (l_Type == POSITION_TYPE_SELL && l_CurrentSL <= l_OpenPrice
                                         && l_CurrentSL >  0.0)                   continue;

        l_InitialRisk = MathAbs(l_OpenPrice - l_CurrentSL);
        if (l_InitialRisk == 0) continue;

        if (l_Type == POSITION_TYPE_BUY)
            l_CurrentProfit = l_CurrentPrice - l_OpenPrice;
        else
            l_CurrentProfit = l_OpenPrice - l_CurrentPrice;
        
        l_Ratio = l_CurrentProfit / l_InitialRisk;

        // Ratio cible non atteint → pas encore de BE
        //--------------------------------------------
        double be_ratio = (K_BE_Override > 0) ? K_BE_Override : l_Config.breakeven_r;
        if (l_Ratio < be_ratio) continue;
        
        l_Update = false;
        l_Spread = i_tick.ask - i_tick.bid;
        l_Buffer = l_Config.buffer_be * l_Point;
                    
        if (l_Type == POSITION_TYPE_BUY)
        {
            l_NewSL = l_OpenPrice + l_Spread + (l_Config.buffer_be * 0.01);
            if (l_CurrentSL < l_NewSL) l_Update = true;
        }
        else
        {
            l_NewSL = l_OpenPrice - l_Spread - (l_Config.buffer_be * 0.01);
            if (l_CurrentSL > l_NewSL) l_Update = true;
        }
         
        LOG.INFO("🔍 BE check | " + l_Symbol +
                 " | Ratio : "     + DoubleToString(l_Ratio,      2) + "R" +
                 " | Spread : "    + DoubleToString(l_Spread,      l_Digits) +
                 " | Buffer : "    + DoubleToString(l_Buffer,      l_Digits) +
                 " | NewSL : "     + DoubleToString(l_NewSL,       l_Digits) +
                 " | CurrentSL : " + DoubleToString(l_CurrentSL,   l_Digits) +
                 " | Update : "    + (l_Update ? "OUI" : "NON"), __FUNCTION__);         

        if (!l_Update) continue;

        ZeroMemory(l_Request);
        ZeroMemory(l_Result);

        l_Request.action   = TRADE_ACTION_SLTP;
        l_Request.position = l_Ticket;
        l_Request.symbol   = l_Symbol;
        l_Request.sl       = NormalizeDouble(l_NewSL, l_Digits);
        l_Request.tp       = l_CurrentTP;
        l_Request.magic    = l_Magic;

        ResetLastError();
        if (!OrderSend(l_Request, l_Result))
        {
            LOG.ERROR("OrderSend BE échec : " + ErrorToString(GetLastError()), __FUNCTION__);
        }
        else
        {
            if (l_Result.retcode == TRADE_RETCODE_DONE         ||
                l_Result.retcode == TRADE_RETCODE_PLACED        ||
                l_Result.retcode == TRADE_RETCODE_DONE_PARTIAL)
            {
                LOG.INFO("✅ BE appliqué #" + IntegerToString(l_Ticket) +
                         " | Ratio : "       + DoubleToString(l_Ratio,  2) + "R" +
                         " | Nouveau SL : "  + DoubleToString(l_NewSL,  l_Digits), __FUNCTION__);
            }
            else
            {
                LOG.WARNING("⚠️ BE refusé #"  + IntegerToString(l_Ticket) +
                            " | Retcode : "   + IntegerToString(l_Result.retcode) +
                            " | "             + l_Result.comment, __FUNCTION__);
            }
        }
    }
}

//+------------------------------------------------------------------+
//| ForceCloseAll                                                    |
//| Ferme toutes les positions du symbole au prix de marché          |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CStrategy::ForceCloseAll(void)
{
    for(int i = PositionsTotal()-1; i >= 0; i--)
    {
        ulong ticket = PositionGetTicket(i);
        if (PositionGetString(POSITION_SYMBOL)  != Symbol())               continue;
        if (PositionGetInteger(POSITION_MAGIC)  != (K_Magic + I_Robot_ID)) continue;

        long   pos_type = PositionGetInteger(POSITION_TYPE);
        MqlTradeRequest req = {};
        MqlTradeResult  res = {};
        req.action    = TRADE_ACTION_DEAL;
        req.position  = ticket;
        req.symbol    = Symbol();
        req.volume    = PositionGetDouble(POSITION_VOLUME);
        req.price     = (pos_type == POSITION_TYPE_BUY)
                        ? SymbolInfoDouble(Symbol(), SYMBOL_BID)
                        : SymbolInfoDouble(Symbol(), SYMBOL_ASK);
        req.type      = (pos_type == POSITION_TYPE_BUY)
                        ? ORDER_TYPE_SELL : ORDER_TYPE_BUY;
        req.magic     = K_Magic + I_Robot_ID;
        req.deviation = 20;

        if (OrderSend(req, res))
            LOG.INFO("ForceClose #" + IntegerToString(ticket) + 
                     " retcode=" + IntegerToString(res.retcode), __FUNCTION__);
        else
            LOG.ERROR("ForceClose ÉCHEC #" + IntegerToString(ticket), __FUNCTION__);
    }
}

//+------------------------------------------------------------------+
//| ConvertParisToServer                                             |
//| Convertit une heure de Paris en heure serveur FTMO               |
//| FTMO suit le DST américain (GMT+2 hiver / GMT+3 été)             |
//|                                                                  |
//| Formule : offset = GetServerOffset() - (IsEuropeanSummer() ? 2 : 1)
//|                                                                  |
//| INPUT:                                                           |
//|  hour    : heure Paris (0-23)                                    |
//|  minute  : minute (0-59)                                         |
//| OUTPUT:                                                          |
//|  datetime en heure serveur FTMO                                  |
//+------------------------------------------------------------------+
datetime CStrategy::ConvertParisToServer(int hour, int minute)
{
    // Calcule l'offset : Paris → Serveur
    //------------------------------------
    // Paris = UTC+1 (hiver) ou UTC+2 (été CEST)
    // Serveur = GMT+2 (hiver US) ou GMT+3 (été US)
    // offset = Serveur - Paris
    int l_ServerOffset = GetServerOffset();
    int l_ParisOffset  = IsEuropeanSummer() ? 2 : 1;
    int l_Offset       = l_ServerOffset - l_ParisOffset;

    // Calcule l'heure serveur
    //-----------------------
    int l_ServerHour = (hour + l_Offset) % 24;
    if (l_ServerHour < 0) l_ServerHour += 24;

    // Récupère la date du jour serveur
    //----------------------------------
    datetime l_Now = TimeCurrent();
    MqlDateTime l_Dt;
    TimeToStruct(l_Now, l_Dt);

    // Crée le datetime en heure serveur
    //----------------------------------
    string l_DateStr = IntegerToString(l_Dt.year) + "." +
                       StringFormat("%02d", l_Dt.mon) + "." +
                       StringFormat("%02d", l_Dt.day) + " " +
                       StringFormat("%02d", l_ServerHour) + ":" +
                       StringFormat("%02d", minute);

    datetime l_Result = StringToTime(l_DateStr);
    
    LOG.DEBUG("ConvertParisToServer | Paris " + 
              StringFormat("%02d:%02d", hour, minute) + 
              " → Server " + StringFormat("%02d:%02d", l_ServerHour, minute) +
              " (offset=" + IntegerToString(l_Offset) + ")", __FUNCTION__);

    return(l_Result);
}
