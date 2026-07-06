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

//========================================================
// MAPPAGE DES INPUTS PAR VERSION DE STRATÉGIE
//========================================================
// Mode RAZOR (InpStrategyVersion = eSV_Razor):
//   - InpRiskPercent, InpMinRR, InpAtrPeriod, InpIbsThreshold
//   - InpEntryMode, InpSLMode, InpBreakoutOffset
//   - InpTimeoutMin, InpEmaBuyPeriod, InpEmaSellPeriod (Trailing EMA)
//   - InpORB_Start, InpORB_Session, InpORB_End, InpORB_Close
//   ⚠️  IGNORENT : K_CStrat_EMA_Short/Long, K_CStrat_ST_*, K_TP_Override, K_BE_Override
//
// Mode V1 / V2 (legacy):
//   - K_CStrat_EMA_Short, K_CStrat_EMA_Long (EMA20/50 filters)
//   - K_CStrat_ST_Period, K_CStrat_ST_Multiplier (SuperTrend filter)
//   - K_TP_Override, K_BE_Override (Fixed TP/BE)
//   - K_SL_Type, K_SL_Buffer_Ratio
//========================================================

//////////////////////////////////////////////////////////
//                                                      //
//                 I N C L U D E S                      //
//                                                      //
//////////////////////////////////////////////////////////
#include <BB_ADX_EXPERT/Datas.mqh>
#include <BB_ADX_EXPERT/DST.mqh>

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
  
    // Données des indicateurs et ORB
    //--------------------------------
    int     m_HandleEMA20;     // Handle EMA20 (V1/V2 : filtre tendance M5)
    int     m_HandleEMA50;     // Handle EMA50 (V1/V2 : filtre tendance M5)
    int     m_HandleST;        // Handle SuperTrend (V1/V2 : filtre tendance H1)
    int     m_HandleATR;       // Handle ATR (filtre range ORB)
    int     m_HandleATR_M5;          // Handle ATR M5 (Razor : filtre compression BUY)
    int     m_HandleEMA_Trail_Buy;   // Handle EMA trailing BUY  (M5, InpEmaBuyPeriod)
    int     m_HandleEMA_Trail_Sell;  // Handle EMA trailing SELL (M5, InpEmaSellPeriod)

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
    double   FindStop       (const STRUCT_STRATEGY &i_datas);
    double   FindStopRazor  (const STRUCT_STRATEGY &i_datas, ENUM_TREND i_trend);
    bool     CheckSuperTrend(ENUM_TREND &i_trend);
    bool     CheckEMA       (ENUM_TREND &i_trend);
    bool     CheckATRCompression(void);                            // Razor BUY : ATR baisse entre 15h00 et 15h30
    bool     CheckIBS       (void);                                // Razor SELL : IBS de la veille > seuil
    void     ApplyBreakEven       (const MqlTick &i_tick);     // V1/V2 : déplacement SL au prix d'entrée
    void     ApplyTimeoutClose    (const MqlTick &i_tick);     // Razor : Kill Switch 15 min
    void     ApplyEMATrailingClose(const MqlTick &i_tick);     // Razor : Trailing Stop EMA (clôture M5)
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

    // Initialisation tous les handles
    //--------------------------------
    m_HandleEMA20   = INVALID_HANDLE;
    m_HandleEMA50   = INVALID_HANDLE;
    m_HandleST      = INVALID_HANDLE;
    m_HandleATR     = INVALID_HANDLE;
    m_HandleATR_M5          = INVALID_HANDLE;
    m_HandleEMA_Trail_Buy   = INVALID_HANDLE;
    m_HandleEMA_Trail_Sell  = INVALID_HANDLE;

    //========================================================================
    // CRÉATION DES INDICATEURS EN FONCTION DE LA VERSION
    //========================================================================
    
    //====== MODE RAZOR M5 V3 (ACTIF) ======================================
    if (InpStrategyVersion == eSV_Razor)
    {
        // RAZOR n'utilise que :
        //  - ATR M5 pour filtre compression BUY
        //  - EMA Trailing pour sortie
        
        // ✅ ATR sur M5 pour le filtre de compression (Buy)
        //---------------------------------------------------
        m_HandleATR_M5 = iATR(Symbol(), PERIOD_M5, InpAtrPeriod);
        if (m_HandleATR_M5 == INVALID_HANDLE)
        {
            LOG.ERROR(DATAS.GetStrategyName() + " - Impossible initialiser ATR M5 (Razor)", __FUNCTION__);
            return(false);
        }
        
        // ✅ EMA Trailing pour sortie BUY (M5)
        //-------------------------------------
        m_HandleEMA_Trail_Buy = iMA(Symbol(), PERIOD_M5, InpEmaBuyPeriod, 0, MODE_EMA, PRICE_CLOSE);
        if (m_HandleEMA_Trail_Buy == INVALID_HANDLE)
        {
            LOG.ERROR(DATAS.GetStrategyName() + " - Impossible initialiser EMA Trailing BUY (Razor)", __FUNCTION__);
            return(false);
        }
        
        // ✅ EMA Trailing pour sortie SELL (M5)
        //--------------------------------------
        m_HandleEMA_Trail_Sell = iMA(Symbol(), PERIOD_M5, InpEmaSellPeriod, 0, MODE_EMA, PRICE_CLOSE);
        if (m_HandleEMA_Trail_Sell == INVALID_HANDLE)
        {
            LOG.ERROR(DATAS.GetStrategyName() + " - Impossible initialiser EMA Trailing SELL (Razor)", __FUNCTION__);
            return(false);
        }
        
        LOG.INFO(DATAS.GetStrategyName() + " - Stratégie RAZOR M5 V3 initialisée", __FUNCTION__);
    }
    
    //====== MODE V1 / V2 (LEGACY) ==========================================
    else if (InpStrategyVersion == eSV_V1 || InpStrategyVersion == eSV_V2)
    {
        // V1/V2 utilisent :
        //  - EMA20/EMA50 pour filtrer tendance courte (M5)
        //  - SuperTrend pour filtrer tendance longue (H1)
        //  - ATR pour range minimum
        
        // ⚠️ EMA20 et EMA50 (M5) - V1/V2 seulement
        //------------------------------------------
        m_HandleEMA20 = iMA(Symbol(), PERIOD_M5, K_CStrat_EMA_Short, 0, MODE_EMA, PRICE_CLOSE);
        if (m_HandleEMA20 == INVALID_HANDLE)
        {
            LOG.ERROR(DATAS.GetStrategyName() + " - Impossible initialiser EMA20 (V1/V2)", __FUNCTION__);
            return(false);
        }
        
        m_HandleEMA50 = iMA(Symbol(), PERIOD_M5, K_CStrat_EMA_Long, 0, MODE_EMA, PRICE_CLOSE);
        if (m_HandleEMA50 == INVALID_HANDLE)
        {
            LOG.ERROR(DATAS.GetStrategyName() + " - Impossible initialiser EMA50 (V1/V2)", __FUNCTION__);
            return(false);
        }
        
        // ⚠️ SuperTrend (H1) - V1/V2 seulement
        //-------------------------------------
        // Paramètres : ATRPeriod, Multiplier, SourcePrice, TakeWicksIntoAccount
        // Note : le fichier indicateur doit s'appeler "supertrend.ex5" (minuscules)
        m_HandleST = iCustom(Symbol(), PERIOD_H1, "supertrend",
                             K_CStrat_ST_Period,      // ATRPeriod
                             K_CStrat_ST_Multiplier,  // Multiplier
                             K_ST_Source,             // SourcePrice
                             true);                   // TakeWicksIntoAccount
        if (m_HandleST == INVALID_HANDLE)
        {
            LOG.ERROR(DATAS.GetStrategyName() + " - Impossible initialiser SuperTrend (V1/V2)", __FUNCTION__);
            return(false);
        }
        
        // ⚠️ ATR (K_ORB_TF) - V1/V2 seulement
        //-----------------------------------
        m_HandleATR = iATR(Symbol(), K_ORB_TF, 14);
        if (m_HandleATR == INVALID_HANDLE)
        {
            LOG.ERROR(DATAS.GetStrategyName() + " - Impossible initialiser ATR (V1/V2)", __FUNCTION__);
            return(false);
        }
        
        LOG.INFO(DATAS.GetStrategyName() + " - Stratégie V" + IntegerToString(InpStrategyVersion+1) + " initialisée", __FUNCTION__);
    }
    
    //====== MODE INCONNU ===================================================
    else
    {
        LOG.ERROR(DATAS.GetStrategyName() + " - Version stratégie inconnue : " + IntegerToString(InpStrategyVersion), __FUNCTION__);
        return(false);
    }
    
    // Fin de l'initialisation
    //------------------------
    m_InitOk = true;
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

    if (m_HandleEMA20  != INVALID_HANDLE) IndicatorRelease(m_HandleEMA20);
    if (m_HandleEMA50  != INVALID_HANDLE) IndicatorRelease(m_HandleEMA50);
    if (m_HandleST     != INVALID_HANDLE) IndicatorRelease(m_HandleST);
    if (m_HandleATR    != INVALID_HANDLE) IndicatorRelease(m_HandleATR);
    if (m_HandleATR_M5          != INVALID_HANDLE) IndicatorRelease(m_HandleATR_M5);
    if (m_HandleEMA_Trail_Buy   != INVALID_HANDLE) IndicatorRelease(m_HandleEMA_Trail_Buy);
    if (m_HandleEMA_Trail_Sell  != INVALID_HANDLE) IndicatorRelease(m_HandleEMA_Trail_Sell);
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

    // Données et valeurs statiques pour qu'elles ne changent pas à chaque tick
    //-------------------------------------------------------------------------
    static datetime opr_start     = 0;
    static datetime opr_session   = 0;
    static datetime opr_end       = 0;
    static datetime opr_close     = 0;
    static datetime safe_read_time = 0;
    static double   opr_high      = 0.0;
    static double   opr_low       = 0.0;
    static int      opr_day       = -1;   
    MqlDateTime     dt;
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

        // Récupère les heures OPR :
        //   - Razor : depuis les inputs (InpORB_*)
        //   - V1/V2  : valeurs historiques codées en dur
        //------------------------------------------------------------
        string today_str = TimeToString(TimeCurrent(), TIME_DATE);
        if (InpStrategyVersion == eSV_Razor)
        {
            opr_start      = StringToTime(today_str + " " + InpORB_Start);
            opr_session    = StringToTime(today_str + " " + InpORB_Session);
            opr_end        = StringToTime(today_str + " " + InpORB_End);
            opr_close      = StringToTime(today_str + " " + InpORB_Close);
        }
        else
        {
            opr_start      = StringToTime(today_str + " 16:30");
            opr_session    = StringToTime(today_str + " 16:45");
            opr_end        = StringToTime(today_str + " 18:30");
            opr_close      = StringToTime(today_str + " 22:00");
        }
        safe_read_time = opr_start + PeriodSeconds(K_ORB_TF);

        LOG.INFO("Nouvelle journée : OPR Start=" + TimeToString(opr_start) +
                 " | Session=" + TimeToString(opr_session) +
                 " | End="     + TimeToString(opr_end) +
                 " | Close="   + TimeToString(opr_close), __FUNCTION__);
    }

    // ✅ VÉRIFICATION SESSION (Jour + Mois)
    //--------------------------------------
    if (!IsSessionValid())
    {
        if (OrdersTotal() > 0)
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
        
    // Clôture forcée à OPR_Close
    //---------------------------
    if (TimeCurrent() >= opr_close)
    {
        if (PositionsTotal() > 0)
        {
            LOG.INFO("Clôture forcée des positions : OPR_Close", __FUNCTION__);
            DATAS.CloseOfPositions();            
        }
        DATAS.CancelPendingOrder();
        return;
    }

    // Logique de récupération de l'OPR high et low
    //----------------------------------------------
    if (TimeCurrent() >= safe_read_time)
    {
        if (opr_high == 0.0 || opr_low == 0.0)
        {
            double high_buf[], low_buf[];
            
            if (CopyHigh(Symbol(), K_ORB_TF, opr_start, 1, high_buf) == 1) 
            {
                opr_high = high_buf[0];
                LOG.INFO("OPR High enregistré: " + DoubleToString(opr_high, _Digits), __FUNCTION__);
            }
            else
            {
                LOG.WARNING("Impossible de lire OPR High", __FUNCTION__);
                return;
            }
            
            if (CopyLow(Symbol(), K_ORB_TF, opr_start, 1, low_buf) == 1) 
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

    // Annulation des ordres non exécutés après OPR_End
    //--------------------------------------------------
    if (TimeCurrent() >= opr_end)
    {
        if (OrdersTotal() > 0)
        {
            LOG.INFO("OPR - End dépassé - Annulation ordres en attente", __FUNCTION__);
            DATAS.CancelPendingOrder();
        }
        return;
    }
    
    // Après le bloc qui lit opr_high et opr_low, avant "=== ANALYSE INDICATEURS ==="
   // Filtre ATR — range ORB trop petite
   //------------------------------------
   if (K_MinRange_ATR_Ratio > 0.0)
   {
       double atr_buf[];
       if (CopyBuffer(m_HandleATR, 0, 1, 1, atr_buf) == 1)
       {
           double range = opr_high - opr_low;
           double atr   = atr_buf[0];
           if (range < K_MinRange_ATR_Ratio * atr)
           {
               LOG.INFO("Range ORB trop petite (" + DoubleToString(range, _Digits) +
                        ") vs ATR×ratio ("        + DoubleToString(K_MinRange_ATR_Ratio * atr, _Digits) +
                        ") - Session ignorée", __FUNCTION__);
               return;
           }
       }
       else
       {
           LOG.WARNING("ATR indisponible - filtre range ignoré", __FUNCTION__);
       }
   }

    // === ANALYSE INDICATEURS ===
    //----------------------------
    // Razor  : filtres ASYMETRIQUES (ATR compression pour BUY, IBS pour SELL)
    // V1/V2  : filtres SYMETRIQUES (SuperTrend H1 + EMA M5 convergence)
    //-----------------------------------------------------------------------
    ENUM_TREND st_trend  = eT_Unknown;
    ENUM_TREND ema_trend = eT_Unknown;
    bool l_BuyOk  = false;
    bool l_SellOk = false;

    if (InpStrategyVersion == eSV_Razor)
    {
        // Razor : pas de convergence, on teste chaque cote independamment
        l_BuyOk  = CheckATRCompression();
        l_SellOk = CheckIBS();
    }
    else
    {
        // V1/V2 : convergence SuperTrend + EMA
        if (!CheckSuperTrend(st_trend)) return;
        if (!CheckEMA(ema_trend))       return;
        l_BuyOk  = (st_trend == eT_Bull) && (ema_trend == eT_Bull);
        l_SellOk = (st_trend == eT_Bear) && (ema_trend == eT_Bear);
    }

    // SI ORDRE EN ATTENTE, VÉRIFIER VALIDITÉ
    //----------------------------------------
    if (HasPendingOrderForSymbol())
    {
        if (InpStrategyVersion == eSV_Razor)
        {
            // Razor : on laisse l'ordre vivre (kill switch + expiration LIMIT gèrent la sortie)
            return;
        }
        else if (st_trend != ema_trend)
        {
            LOG.INFO("Divergence ST/EMA - Annulation ordre", __FUNCTION__);
            DATAS.CancelPendingOrder();
            return;
        }
        return;
    }

    // Analyse OPR (seulement si pas de trade en cours)
    //-------------------------------------------------
    if (HasPositionForSymbol()) return;

    // Offset anti fausse cassure
    //----------------------------
    double offset;
    double rr;
    if (InpStrategyVersion == eSV_Razor)
    {
        offset = InpBreakoutOffset;
        rr     = 0.0;
    }
    else
    {
        offset = l_Config.offset_points;
        rr     = (K_TP_Override > 0) ? K_TP_Override : l_Config.risk_reward;
    }

    //--------------------
    // Contrôle si achat
    //--------------------
    bool l_BuyWindow = (TimeCurrent() >= opr_session) && (TimeCurrent() < opr_end);
    if (l_BuyOk && l_BuyWindow)
    {
        if (InpStrategyVersion == eSV_Razor)
        {
            // RAZOR BUY : 3 modes d'entree selon InpEntryMode
            if (InpEntryMode == eEM_Stop)
            {
                l_NoDetection = DATAS.GetNewDetection();
                DATAS.GetData(l_NoDetection, l_Datas);
                l_Datas.Trend    = eT_Bull;
                l_Datas.Entry    = opr_high + offset;
                l_Datas.StopLoss = this.FindStopRazor(l_Datas, eT_Bull);
                l_Datas.TakeProfit = 0.0;
                l_Datas.IsMarketOrder = false;
                l_Datas.EntryMode     = eEM_Stop;
                l_Datas.InitialRisk   = MathAbs(l_Datas.Entry - l_Datas.StopLoss);
                l_DetectionOk = true;
                LOG.INFO("RAZOR BUY STOP place | Entry=" + DoubleToString(l_Datas.Entry, _Digits) +
                         " | SL=" + DoubleToString(l_Datas.StopLoss, _Digits), __FUNCTION__);
            }
            else if (InpEntryMode == eEM_Market)
            {
                if (l_TickData.ask > opr_high + offset)
                {
                    double l_Slippage = (l_TickData.ask - (opr_high + offset));
                    if ((InpMaxSlippagePts > 0.0) && (l_Slippage > InpMaxSlippagePts))
                    {
                        LOG.INFO("RAZOR BUY MARKET : cassure trop lointaine (" + DoubleToString(l_Slippage, 0) +
                                 " pts) > max (" + DoubleToString(InpMaxSlippagePts, 0) + " pts) - abandon", __FUNCTION__);
                    }
                    else
                    {
                        l_NoDetection = DATAS.GetNewDetection();
                        DATAS.GetData(l_NoDetection, l_Datas);
                        l_Datas.Trend    = eT_Bull;
                        l_Datas.Entry    = l_TickData.ask;
                        l_Datas.StopLoss = this.FindStopRazor(l_Datas, eT_Bull);
                        l_Datas.TakeProfit = 0.0;
                        l_Datas.IsMarketOrder = true;
                        l_Datas.EntryMode     = eEM_Market;
                        l_Datas.InitialRisk   = MathAbs(l_Datas.Entry - l_Datas.StopLoss);
                        l_DetectionOk = true;
                        LOG.INFO("RAZOR BUY MARKET | Slippage=" + DoubleToString(l_Slippage, 0) + " pts", __FUNCTION__);
                    }
                }
            }
            else // eEM_Limit
            {
                double l_M5Close[];
                if (CopyClose(Symbol(), PERIOD_M5, 1, 1, l_M5Close) == 1)
                {
                    if (l_M5Close[0] > opr_high + offset)
                    {
                        l_NoDetection = DATAS.GetNewDetection();
                        DATAS.GetData(l_NoDetection, l_Datas);
                        l_Datas.Trend    = eT_Bull;
                        l_Datas.Entry    = opr_high + offset;
                        l_Datas.StopLoss = this.FindStopRazor(l_Datas, eT_Bull);
                        l_Datas.TakeProfit = 0.0;
                        l_Datas.IsMarketOrder = false;
                        l_Datas.EntryMode     = eEM_Limit;
                        l_Datas.InitialRisk   = MathAbs(l_Datas.Entry - l_Datas.StopLoss);
                        l_DetectionOk = true;
                        LOG.INFO("RAZOR BUY LIMIT place sur retest ORB_High", __FUNCTION__);
                    }
                }
                else
                {
                    LOG.WARNING(DATAS.GetStrategyName() + "BUY LIMIT : lecture Close M5 echec", __FUNCTION__);
                }
            }
        }
        else // V1/V2
        {
            if (l_TickData.ask > opr_high + offset)
            {
                double l_Slippage = (l_TickData.ask - (opr_high + offset));
                if ((K_MaxSlippage_Points > 0.0) && (l_Slippage > K_MaxSlippage_Points))
                {
                    LOG.INFO("Cassure trop lointaine (" + DoubleToString(l_Slippage, 0) +
                             " pts) > max autorise (" + DoubleToString(K_MaxSlippage_Points, 0) +
                             " pts) - abandon", __FUNCTION__);
                    return;
                }
                l_NoDetection = DATAS.GetNewDetection();
                DATAS.GetData(l_NoDetection, l_Datas);
                l_Datas.Trend         = eT_Bull;
                l_Datas.Entry         = l_TickData.ask;
                l_Datas.StopLoss      = this.FindStop(l_Datas);
                l_Datas.TakeProfit    = l_Datas.Entry + rr * (l_Datas.Entry - l_Datas.StopLoss);
                l_Datas.IsMarketOrder = true;
                l_Datas.EntryMode     = eEM_Market;
                l_Datas.InitialRisk   = MathAbs(l_Datas.Entry - l_Datas.StopLoss);
                l_DetectionOk         = true;
                LOG.WARNING("[INSTANT BREAKOUT] Bascule ordre au MARCHE | Slippage : " +
                            DoubleToString(l_Slippage, 0) + " pts", __FUNCTION__);
            }
            else
            {
                l_NoDetection = DATAS.GetNewDetection();
                DATAS.GetData(l_NoDetection, l_Datas);
                l_Datas.Trend         = eT_Bull;
                l_Datas.Entry         = opr_high + offset;
                l_Datas.StopLoss      = this.FindStop(l_Datas);
                l_Datas.TakeProfit    = l_Datas.Entry + rr * (l_Datas.Entry - l_Datas.StopLoss);
                l_Datas.IsMarketOrder = false;
                l_Datas.EntryMode     = eEM_Stop;
                l_Datas.InitialRisk   = MathAbs(l_Datas.Entry - l_Datas.StopLoss);
                l_DetectionOk         = true;
                LOG.INFO("Ordre BUY STOP place", __FUNCTION__);
            }
        }
    }

    //--------------------
    // Contrôle si vente
    //--------------------
    else if (l_SellOk && l_BuyWindow)
    {
        if (InpStrategyVersion == eSV_Razor)
        {
            // RAZOR SELL : 3 modes d'entree selon InpEntryMode
            if (InpEntryMode == eEM_Stop)
            {
                l_NoDetection = DATAS.GetNewDetection();
                DATAS.GetData(l_NoDetection, l_Datas);
                l_Datas.Trend    = eT_Bear;
                l_Datas.Entry    = opr_low - offset;
                l_Datas.StopLoss = this.FindStopRazor(l_Datas, eT_Bear);
                l_Datas.TakeProfit = 0.0;
                l_Datas.IsMarketOrder = false;
                l_Datas.EntryMode     = eEM_Stop;
                l_Datas.InitialRisk   = MathAbs(l_Datas.Entry - l_Datas.StopLoss);
                l_DetectionOk = true;
                LOG.INFO("RAZOR SELL STOP place | Entry=" + DoubleToString(l_Datas.Entry, _Digits) +
                         " | SL=" + DoubleToString(l_Datas.StopLoss, _Digits), __FUNCTION__);
            }
            else if (InpEntryMode == eEM_Market)
            {
                if (l_TickData.bid < opr_low - offset)
                {
                    double l_Slippage = ((opr_low - offset) - l_TickData.bid);
                    if ((InpMaxSlippagePts > 0.0) && (l_Slippage > InpMaxSlippagePts))
                    {
                        LOG.INFO("RAZOR SELL MARKET : cassure trop lointaine (" + DoubleToString(l_Slippage, 0) +
                                 " pts) > max (" + DoubleToString(InpMaxSlippagePts, 0) + " pts) - abandon", __FUNCTION__);
                    }
                    else
                    {
                        l_NoDetection = DATAS.GetNewDetection();
                        DATAS.GetData(l_NoDetection, l_Datas);
                        l_Datas.Trend    = eT_Bear;
                        l_Datas.Entry    = l_TickData.bid;
                        l_Datas.StopLoss = this.FindStopRazor(l_Datas, eT_Bear);
                        l_Datas.TakeProfit = 0.0;
                        l_Datas.IsMarketOrder = true;
                        l_Datas.EntryMode     = eEM_Market;
                        l_Datas.InitialRisk   = MathAbs(l_Datas.Entry - l_Datas.StopLoss);
                        l_DetectionOk = true;
                        LOG.INFO("RAZOR SELL MARKET | Slippage=" + DoubleToString(l_Slippage, 0) + " pts", __FUNCTION__);
                    }
                }
            }
            else // eEM_Limit
            {
                double l_M5Close[];
                if (CopyClose(Symbol(), PERIOD_M5, 1, 1, l_M5Close) == 1)
                {
                    if (l_M5Close[0] < opr_low - offset)
                    {
                        l_NoDetection = DATAS.GetNewDetection();
                        DATAS.GetData(l_NoDetection, l_Datas);
                        l_Datas.Trend    = eT_Bear;
                        l_Datas.Entry    = opr_low - offset;
                        l_Datas.StopLoss = this.FindStopRazor(l_Datas, eT_Bear);
                        l_Datas.TakeProfit = 0.0;
                        l_Datas.IsMarketOrder = false;
                        l_Datas.EntryMode     = eEM_Limit;
                        l_Datas.InitialRisk   = MathAbs(l_Datas.Entry - l_Datas.StopLoss);
                        l_DetectionOk = true;
                        LOG.INFO("RAZOR SELL LIMIT place sur retest ORB_Low", __FUNCTION__);
                    }
                }
                else
                {
                    LOG.WARNING(DATAS.GetStrategyName() + "SELL LIMIT : lecture Close M5 echec", __FUNCTION__);
                }
            }
        }
        else // V1/V2
        {
            if (l_TickData.bid < opr_low - offset)
            {
                double l_Slippage = ((opr_low - offset) - l_TickData.bid);
                if ((K_MaxSlippage_Points > 0.0) && (l_Slippage > K_MaxSlippage_Points))
                {
                    LOG.INFO("Cassure trop lointaine (" + DoubleToString(l_Slippage, 0) +
                             " pts) > max autorise (" + DoubleToString(K_MaxSlippage_Points, 0) +
                             " pts) - abandon", __FUNCTION__);
                    return;
                }
                l_NoDetection = DATAS.GetNewDetection();
                DATAS.GetData(l_NoDetection, l_Datas);
                l_Datas.Trend         = eT_Bear;
                l_Datas.Entry         = l_TickData.bid;
                l_Datas.StopLoss      = this.FindStop(l_Datas);
                l_Datas.TakeProfit    = l_Datas.Entry - rr * (-l_Datas.Entry + l_Datas.StopLoss);
                l_Datas.IsMarketOrder = true;
                l_Datas.EntryMode     = eEM_Market;
                l_Datas.InitialRisk   = MathAbs(l_Datas.Entry - l_Datas.StopLoss);
                l_DetectionOk         = true;
                LOG.WARNING("[INSTANT BREAKOUT] Bascule ordre au MARCHE | Slippage : " +
                            DoubleToString(l_Slippage, 0) + " pts", __FUNCTION__);
            }
            else
            {
                l_NoDetection = DATAS.GetNewDetection();
                DATAS.GetData(l_NoDetection, l_Datas);
                l_Datas.Trend         = eT_Bear;
                l_Datas.Entry         = opr_low - offset;
                l_Datas.StopLoss      = this.FindStop(l_Datas);
                l_Datas.TakeProfit    = l_Datas.Entry - rr * (-l_Datas.Entry + l_Datas.StopLoss);
                l_Datas.IsMarketOrder = false;
                l_Datas.EntryMode     = eEM_Stop;
                l_Datas.InitialRisk   = MathAbs(l_Datas.Entry - l_Datas.StopLoss);
                l_DetectionOk         = true;
                LOG.INFO("Ordre SELL STOP place", __FUNCTION__);
            }
        }
    }

    // Gère les paramètres de la détection
    //--------------------------------------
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
                 " , Entry = "     + DoubleToString(l_Datas.Entry,      Digits()) +
                 " , SL = "        + DoubleToString(l_Datas.StopLoss,   Digits()) +
                 " , TP = "        + DoubleToString(l_Datas.TakeProfit, Digits()), __FUNCTION__);

        DATAS.SetData(l_NoDetection, l_Datas);

        // Invalidation de dernière minute (V1/V2 uniquement)
        //-------------------------------------------------------
        if (InpStrategyVersion != eSV_Razor)
        {
            if (st_trend != ema_trend)
            {
                LOG.INFO(" Invalidation immédiate - ST != EMA", __FUNCTION__);
                return;
            }
        }
        // Mémorise l'heure de détection (pour Kill Switch)
        l_Datas.EntryTime = TimeCurrent();
        BROKER.SendOrder(DATAS.GetStrategyName(), l_Datas);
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
    ENUM_TREND           l_StTrend   = eT_Unknown;
    ENUM_TREND           l_EmaTrend  = eT_Unknown;

    // Lecture du tick courant
    //------------------------
    if (!SymbolInfoTick(Symbol(), l_Tick))
    {
        LOG.WARNING("ManagePositions : Impossible de lire le tick", __FUNCTION__);
        return;
    }
    
    // 1. ZONE NEWS : Priorité absolue
    //--------------------------------
    if (!PARAM.OutsideSecurityZone())
    {
        if (HasPendingOrderForSymbol())
        {
            LOG.INFO("Zone NEWS (tick) - Annulation immediate des ordres", __FUNCTION__);
            DATAS.CancelPendingOrder();
        }

        if (InpStrategyVersion == eSV_Razor)
        {
            // Razor : Kill Switch reste actif en zone NEWS (protection)
            ApplyTimeoutClose(l_Tick);
        }
        else if (l_Config.apply_be)
        {
            // V1/V2 : BE actif meme en zone NEWS
            ApplyBreakEven(l_Tick);
        }
        return;
    }

    // 2. GESTION DES POSITIONS OUVERTES
    //-----------------------------------
    if (InpStrategyVersion == eSV_Razor)
    {
        // Razor : Kill Switch temporel (15 min par defaut)
        ApplyTimeoutClose(l_Tick);
        // Razor : Trailing Stop EMA (sortie algorithme à la clôture M5)
        ApplyEMATrailingClose(l_Tick);
    }
    else
    {
        // V1/V2 : Break Even
        if (l_Config.apply_be)
        {
            ApplyBreakEven(l_Tick);
        }
    }

    // 3. DIVERGENCE ST/EMA (V1/V2 uniquement)
    //-----------------------------------------
    if (InpStrategyVersion != eSV_Razor)
    {
        if (HasPendingOrderForSymbol())
        {
            if (!CheckSuperTrend(l_StTrend) || !CheckEMA(l_EmaTrend) || (l_StTrend != l_EmaTrend))
            {
                LOG.INFO("Divergence ST/EMA (tick) - Annulation ordre", __FUNCTION__);
                DATAS.CancelPendingOrder();
            }
        }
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
//| Calcule le stop loss (milieu du range OPR)                       |
//| INPUT:                                                           |
//|  i_datas : données de la détection                               |
//| OUTPUT:                                                          |
//|  Prix du stop loss (milieu du range OPR)                         |
//+------------------------------------------------------------------+
double CStrategy::FindStop(const STRUCT_STRATEGY &i_datas)
{
    static datetime opr_start      = 0;
    static datetime safe_read_time = 0;
    static double   opr_high       = 0.0;
    static double   opr_low        = 0.0;
    static int      opr_day        = -1;

    MqlDateTime dt;
    TimeCurrent(dt);

    if (dt.day != opr_day)
    {
        opr_high = 0.0;
        opr_low  = 0.0;
        opr_day  = dt.day;

        // Récupère uniquement start_h/m (FindStop n'a besoin que de opr_start)
        //-----------------------------------------------------------------------
        string today_str = TimeToString(TimeCurrent(), TIME_DATE);
        opr_start        = StringToTime(today_str + " 16:30");
        safe_read_time   = opr_start + PeriodSeconds(K_ORB_TF);

        LOG.INFO("FindStop | OPR Start=" + TimeToString(opr_start), __FUNCTION__);
    }

    if (TimeCurrent() >= safe_read_time)
    {
        if (opr_high == 0.0 || opr_low == 0.0)
        {
            double high_buf[], low_buf[];

            if (CopyHigh(Symbol(), K_ORB_TF, opr_start, 1, high_buf) == 1) 
            {
                opr_high = high_buf[0];
                LOG.INFO("OPR High enregistré: " + DoubleToString(opr_high, _Digits), __FUNCTION__);
            }
            else
            {
                LOG.WARNING("Impossible de lire OPR High", __FUNCTION__);
            }
            
            if (CopyLow(Symbol(), K_ORB_TF, opr_start, 1, low_buf) == 1) 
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

    // Retourne le milieu de range comme stop loss
    //---------------------------------------------
    double range = opr_high - opr_low;

   if (i_datas.Trend == eT_Bull)
   {
       switch(K_SL_Type)
       {
           case eSL_Mid:           return((opr_high + opr_low) / 2.0);
           case eSL_LowHigh:       return(opr_low);
           case eSL_LowHighBuffer: return(opr_low - range * K_SL_Buffer_Ratio);
       }
   }
   else
   {
       switch(K_SL_Type)
       {
           case eSL_Mid:           return((opr_high + opr_low) / 2.0);
           case eSL_LowHigh:       return(opr_high);
           case eSL_LowHighBuffer: return(opr_high + range * K_SL_Buffer_Ratio);
       }
   }
   return((opr_high + opr_low) / 2.0); // fallback
}

//+------------------------------------------------------------------+
//| CheckSuperTrend                                                  |
//| Vérifie direction ST (bougie clôturée)                           |
//| INPUT:                                                           |
//|  i_trend : tendance détectée (par référence)                     |
//| OUTPUT:                                                          |
//|  TRUE si on a une tendance de la ST                              |
//+------------------------------------------------------------------+
bool CStrategy::CheckSuperTrend(ENUM_TREND &i_trend)
{
    double st_direction[];

    if (CopyBuffer(m_HandleST, 2, 1, 1, st_direction) != 1)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "SuperTrend indisponible", __FUNCTION__);
        return(false);
    }    
    ArraySetAsSeries(st_direction, true);

    if      (st_direction[0] > 0.0) i_trend = eT_Bull;
    else if (st_direction[0] < 0.0) i_trend = eT_Bear;
    else                            return(false);

    return(true);
}

//+------------------------------------------------------------------+
//| CheckEMA                                                         |
//| Vérifie EMA20 vs EMA50 (bougie clôturée)                         |
//| INPUT:                                                           |
//|  i_trend : tendance détectée (par référence)                     |
//| OUTPUT:                                                          |
//|  TRUE si on a une tendance sur les EMAs                          |
//+------------------------------------------------------------------+
bool CStrategy::CheckEMA(ENUM_TREND &i_trend)
{
    double ema20[];
    double ema50[];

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

    if      (ema20[0] > ema50[0]) i_trend = eT_Bull;
    else if (ema20[0] < ema50[0]) i_trend = eT_Bear;
    else                          return(false);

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
            l_NewSL = l_OpenPrice + l_Spread + l_Buffer;
            if (l_CurrentSL < l_NewSL) l_Update = true;
        }
        else
        {
            l_NewSL = l_OpenPrice - l_Spread - l_Buffer;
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
        
        // Éviter race condition, ordre BE arrive après TP durant une news volatile
        //-------------------------------------------------------------------------
        if (!PositionSelectByTicket(l_Ticket))
        {
            LOG.INFO("✅ Position #" + IntegerToString(l_Ticket) +
                     " déjà fermée (TP/SL atteint) - BE ignoré", __FUNCTION__);
            continue;
        }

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


/////////////////////////////////////////////////////////////////////
//                                                                 //
//                R A Z O R   M 5   F O N C T I O N S              //
//                                                                 //
/////////////////////////////////////////////////////////////////////

//+------------------------------------------------------------------+
//| CheckATRCompression (Razor - filtre BUY)                         |
//| Compare l'ATR(M5) a 15h00 vs 15h30 (heure serveur).             |
//| Regle : si ATR a baisse -> les institutionnels accumulent        |
//|         en cachette -> cassure saine attendue a l'open US.       |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  TRUE si la compression est validee (ATR a baisse)               |
//+------------------------------------------------------------------+
bool CStrategy::CheckATRCompression(void)
{
    MqlDateTime l_Dt;
    datetime    l_T1500, l_T1530;
    double      l_AtrBuf[];
    double      l_Atr1500 = 0.0;
    double      l_Atr1530 = 0.0;
    int         l_Shift1500, l_Shift1530;
    string      l_TodayStr;

    TimeCurrent(l_Dt);
    l_TodayStr = TimeToString(TimeCurrent(), TIME_DATE);
    l_T1500 = StringToTime(l_TodayStr + " 15:00");
    l_T1530 = StringToTime(l_TodayStr + " 15:30");

    if (TimeCurrent() < l_T1530)
    {
        LOG.INFO(DATAS.GetStrategyName() + "ATR Compression : trop tot (avant 15:30)", __FUNCTION__);
        return(false);
    }

    l_Shift1500 = iBarShift(Symbol(), PERIOD_M5, l_T1500, false);
    l_Shift1530 = iBarShift(Symbol(), PERIOD_M5, l_T1530, false);

    if (l_Shift1500 < 0 || l_Shift1530 < 0)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "ATR Compression : iBarShift echec", __FUNCTION__);
        return(false);
    }

    if (CopyBuffer(m_HandleATR_M5, 0, l_Shift1500, 1, l_AtrBuf) != 1)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "ATR Compression : lecture ATR 15h00 echec", __FUNCTION__);
        return(false);
    }
    l_Atr1500 = l_AtrBuf[0];

    if (CopyBuffer(m_HandleATR_M5, 0, l_Shift1530, 1, l_AtrBuf) != 1)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "ATR Compression : lecture ATR 15h30 echec", __FUNCTION__);
        return(false);
    }
    l_Atr1530 = l_AtrBuf[0];

    bool l_Ok = (l_Atr1530 < l_Atr1500);

    LOG.INFO(DATAS.GetStrategyName() +
             "ATR Compression : ATR(15h00)=" + DoubleToString(l_Atr1500, _Digits) +
             " | ATR(15h30)=" + DoubleToString(l_Atr1530, _Digits) +
             " | Compression=" + (l_Ok ? "OUI" : "NON"), __FUNCTION__);

    return(l_Ok);
}

//+------------------------------------------------------------------+
//| CheckIBS (Razor - filtre SELL)                                   |
//| IBS = (Close - Low) / (High - Low) calcule sur la veille.        |
//| Regle : si IBS > InpIbsThreshold -> acheteurs pieges -> SELL OK.  |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  TRUE si l'IBS de la veille est au-dessus du seuil               |
//+------------------------------------------------------------------+
bool CStrategy::CheckIBS(void)
{
    double l_High[], l_Low[], l_Close[];
    double l_HighY, l_LowY, l_CloseY;
    double l_IBS;
    bool   l_Ok;

    if (CopyHigh(Symbol(), PERIOD_D1, 1, 1, l_High) != 1)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "IBS : lecture High D1 echec", __FUNCTION__);
        return(false);
    }
    if (CopyLow(Symbol(), PERIOD_D1, 1, 1, l_Low) != 1)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "IBS : lecture Low D1 echec", __FUNCTION__);
        return(false);
    }
    if (CopyClose(Symbol(), PERIOD_D1, 1, 1, l_Close) != 1)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "IBS : lecture Close D1 echec", __FUNCTION__);
        return(false);
    }

    l_HighY  = l_High[0];
    l_LowY   = l_Low[0];
    l_CloseY = l_Close[0];

    if (l_HighY <= l_LowY)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "IBS : range D1 nul", __FUNCTION__);
        return(false);
    }

    l_IBS = (l_CloseY - l_LowY) / (l_HighY - l_LowY);
    l_Ok  = (l_IBS >= InpIbsThreshold);

    LOG.INFO(DATAS.GetStrategyName() +
             "IBS (veille)=" + DoubleToString(l_IBS, 3) +
             " | Seuil=" + DoubleToString(InpIbsThreshold, 2) +
             " | Sell autorise=" + (l_Ok ? "OUI" : "NON"), __FUNCTION__);

    return(l_Ok);
}

//+------------------------------------------------------------------+
//| FindStopRazor (Razor - 3 modes de SL)                            |
//| Calcul le SL initial selon InpSLMode :                           |
//|   - eSLM_BreakoutCandle    : Low/High de la bougie de cassure M5 |
//|   - eSLM_Orb50             : milieu du range OPR                 |
//|   - eSLM_StructuralExtreme : extreme OPR + buffer                |
//| INPUT:                                                           |
//|  i_datas : donnees de la detection                               |
//|  i_trend : sens de la detection (eT_Bull / eT_Bear)              |
//| OUTPUT:                                                          |
//|  Prix du stop loss                                               |
//+------------------------------------------------------------------+
double CStrategy::FindStopRazor(const STRUCT_STRATEGY &i_datas, ENUM_TREND i_trend)
{
    double l_Range = 0.0;
    double l_SL    = 0.0;
    double l_Point = SymbolInfoDouble(Symbol(), SYMBOL_POINT);

    static datetime s_OprStart  = 0;
    static datetime s_SafeRead  = 0;
    static double   s_OprHigh   = 0.0;
    static double   s_OprLow    = 0.0;
    static int      s_OprDay    = -1;
    MqlDateTime l_Dt;
    TimeCurrent(l_Dt);

    if (l_Dt.day != s_OprDay)
    {
        s_OprHigh = 0.0;
        s_OprLow  = 0.0;
        s_OprDay  = l_Dt.day;

        string l_Today = TimeToString(TimeCurrent(), TIME_DATE);
        s_OprStart = StringToTime(l_Today + " " + InpORB_Start);
        s_SafeRead = s_OprStart + PeriodSeconds(K_ORB_TF);
    }

    if (TimeCurrent() >= s_SafeRead && (s_OprHigh == 0.0 || s_OprLow == 0.0))
    {
        double l_HB[], l_LB[];
        if (CopyHigh(Symbol(), K_ORB_TF, s_OprStart, 1, l_HB) == 1) s_OprHigh = l_HB[0];
        if (CopyLow (Symbol(), K_ORB_TF, s_OprStart, 1, l_LB) == 1) s_OprLow  = l_LB[0];
    }

    l_Range = s_OprHigh - s_OprLow;

    // Mode 1 : BREAKOUT_CANDLE - SL = Low/High de la bougie M5 qui a casse
    if (InpSLMode == eSLM_BreakoutCandle)
    {
        double l_M5High[], l_M5Low[];
        if (CopyHigh(Symbol(), PERIOD_M5, 1, 1, l_M5High) != 1 ||
            CopyLow (Symbol(), PERIOD_M5, 1, 1, l_M5Low)  != 1)
        {
            LOG.WARNING(DATAS.GetStrategyName() + "FindStopRazor : lecture M5 echec, fallback ORB_50", __FUNCTION__);
            return((s_OprHigh + s_OprLow) / 2.0);
        }
        if (i_trend == eT_Bull) l_SL = l_M5Low[0];
        else                    l_SL = l_M5High[0];
        LOG.INFO(DATAS.GetStrategyName() +
                 "FindStopRazor [BREAKOUT_CANDLE] SL=" + DoubleToString(l_SL, _Digits),
                 __FUNCTION__);
        return(l_SL);
    }

    // Mode 2 : ORB_50 - SL = milieu du range OPR
    if (InpSLMode == eSLM_Orb50)
    {
        l_SL = (s_OprHigh + s_OprLow) / 2.0;
        LOG.INFO(DATAS.GetStrategyName() +
                 "FindStopRazor [ORB_50] SL=" + DoubleToString(l_SL, _Digits),
                 __FUNCTION__);
        return(l_SL);
    }

    // Mode 3 : STRUCTURAL_EXTREME - SL = extreme OPR + buffer
    if (InpSLMode == eSLM_StructuralExtreme)
    {
        double l_Buffer = l_Range * K_SL_Buffer_Ratio;  // reutilise l'input existant
        if (i_trend == eT_Bull) l_SL = s_OprLow  - l_Buffer;
        else                    l_SL = s_OprHigh + l_Buffer;
        LOG.INFO(DATAS.GetStrategyName() +
                 "FindStopRazor [STRUCTURAL_EXTREME] SL=" + DoubleToString(l_SL, _Digits) +
                 " | Buffer=" + DoubleToString(l_Buffer, _Digits),
                 __FUNCTION__);
        return(l_SL);
    }

    // Fallback
    l_SL = (s_OprHigh + s_OprLow) / 2.0;
    return(l_SL);
}

//+------------------------------------------------------------------+
//| ApplyTimeoutClose (Razor - Kill Switch 15 min)                   |
//| Pour chaque position ouverte :                                   |
//|   si (TimeCurrent - PositionTime) > InpTimeoutMin*60             |
//|   ET profit/InitialRisk < InpMinRR -> cloture immediate          |
//| INPUT:                                                           |
//|  i_tick : tick courant                                           |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CStrategy::ApplyTimeoutClose(const MqlTick &i_tick)
{
    ulong    l_Ticket;
    string   l_Symbol;
    long     l_Type;
    double   l_OpenPrice;
    double   l_CurrentSL;
    double   l_CurrentPrice;
    double   l_Profit;
    double   l_InitialRisk;
    double   l_RR;
    datetime l_OpenTime;
    int      l_ElapsedSec;
    int      l_Digits;
    MqlTradeRequest l_Request;
    MqlTradeResult  l_Result;

    for (int i = PositionsTotal() - 1; i >= 0; i--)
    {
        l_Ticket = PositionGetTicket(i);
        l_Symbol = PositionGetString(POSITION_SYMBOL);

        if (l_Symbol != Symbol())                                          continue;
        if (PositionGetInteger(POSITION_MAGIC) != (K_Magic + I_Robot_ID)) continue;

        l_OpenPrice    = PositionGetDouble(POSITION_PRICE_OPEN);
        l_CurrentSL    = PositionGetDouble(POSITION_SL);
        l_CurrentPrice = PositionGetDouble(POSITION_PRICE_CURRENT);
        l_Type         = PositionGetInteger(POSITION_TYPE);
        l_OpenTime     = (datetime)PositionGetInteger(POSITION_TIME);
        l_Digits       = (int)SymbolInfoInteger(l_Symbol, SYMBOL_DIGITS);

        l_ElapsedSec = (int)(TimeCurrent() - l_OpenTime);
        if (l_ElapsedSec < InpTimeoutMin * 60) continue;

        // Risque initial = |Entry - SL courant| (SL non modifie en Razor pur)
        l_InitialRisk = MathAbs(l_OpenPrice - l_CurrentSL);
        if (l_InitialRisk <= 0.0) continue;

        if (l_Type == POSITION_TYPE_BUY)
            l_Profit = l_CurrentPrice - l_OpenPrice;
        else
            l_Profit = l_OpenPrice - l_CurrentPrice;

        l_RR = l_Profit / l_InitialRisk;

        LOG.INFO("KILL SWITCH check #" + IntegerToString(l_Ticket) +
                 " | Elaps=" + IntegerToString(l_ElapsedSec/60) + " min" +
                 " | RR=" + DoubleToString(l_RR, 2) +
                 " | MinRR=" + DoubleToString(InpMinRR, 2) +
                 " | " + (l_RR < InpMinRR ? "CLOTURE" : "OK"), __FUNCTION__);

        if (l_RR >= InpMinRR) continue;

        if (!PositionSelectByTicket(l_Ticket))
        {
            LOG.INFO("Position #" + IntegerToString(l_Ticket) +
                     " deja fermee - Kill Switch ignore", __FUNCTION__);
            continue;
        }

        ZeroMemory(l_Request);
        ZeroMemory(l_Result);

        l_Request.action    = TRADE_ACTION_DEAL;
        l_Request.position  = l_Ticket;
        l_Request.symbol    = l_Symbol;
        l_Request.volume    = PositionGetDouble(POSITION_VOLUME);
        l_Request.deviation = I_Deviation;
        l_Request.magic     = K_Magic + I_Robot_ID;
        l_Request.type      = (l_Type == POSITION_TYPE_BUY) ? ORDER_TYPE_SELL : ORDER_TYPE_BUY;
        l_Request.price     = (l_Type == POSITION_TYPE_BUY) ? i_tick.bid : i_tick.ask;
        l_Request.comment   = "RAZOR-KILL-SWITCH";

        ResetLastError();
        if (!OrderSend(l_Request, l_Result))
        {
            LOG.ERROR("Kill Switch OrderSend echec : " + ErrorToString(GetLastError()), __FUNCTION__);
        }
        else
        {
            if (l_Result.retcode == TRADE_RETCODE_DONE         ||
                l_Result.retcode == TRADE_RETCODE_PLACED        ||
                l_Result.retcode == TRADE_RETCODE_DONE_PARTIAL)
            {
                LOG.WARNING("KILL SWITCH execute #" + IntegerToString(l_Ticket) +
                            " | RR=" + DoubleToString(l_RR, 2) +
                            " | Temps=" + IntegerToString(l_ElapsedSec/60) + " min", __FUNCTION__);
            }
            else
            {
                LOG.WARNING("Kill Switch refuse #" + IntegerToString(l_Ticket) +
                            " | Retcode : " + IntegerToString(l_Result.retcode) +
                            " | " + l_Result.comment, __FUNCTION__);
            }
        }
    }
}

//+------------------------------------------------------------------+
//| ApplyEMATrailingClose (Razor - Trailing Stop EMA)                |
//| Sortie ALGORITHMIQUE à la CLÔTURE de la bougie M5.               |
//| Le SL physique reste sur sa valeur initiale (parachute).         |
//|                                                                  |
//| Règle :                                                          |
//|   BUY  : si Close[1] < EMA_Buy[1]  -> fermer au marché           |
//|   SELL : si Close[1] > EMA_Sell[1] -> fermer au marché           |
//|                                                                  |
//| IMPORTANT : ne s'exécute qu'une fois par nouvelle bougie M5.     |
//| INPUT:                                                           |
//|  i_tick : tick courant (pour prix de fermeture au marché)        |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CStrategy::ApplyEMATrailingClose(const MqlTick &i_tick)
{
    // ---- Détection nouvelle bougie M5 (une seule fois par barre) ----
    //----------------------------------------------------------------
    static datetime s_LastM5Bar = 0;
    datetime l_CurrentM5Bar = 0;
    datetime   l_TimesBuf[];

    if (CopyTime(Symbol(), PERIOD_M5, 0, 1, l_TimesBuf) != 1)
    {
        // Echec lecture -> on ne fait rien (évite spam de fermetures)
        return;
    }
    l_CurrentM5Bar = l_TimesBuf[0];

    // Pas de nouvelle bougie M5 -> on sort sans rien faire
    //-------------------------------------------------------
    if (l_CurrentM5Bar == s_LastM5Bar) return;
    s_LastM5Bar = l_CurrentM5Bar;

    // ---- Lecture Close[1] (clôture de la bougie M5 précédente) ----
    //----------------------------------------------------------------
    double l_CloseBuf[];
    if (CopyClose(Symbol(), PERIOD_M5, 1, 1, l_CloseBuf) != 1)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "EMA Trailing : lecture Close[1] M5 échec", __FUNCTION__);
        return;
    }
    double l_Close1 = l_CloseBuf[0];

    // ---- Pour chaque position ouverte, appliquer la règle EMA ----
    //---------------------------------------------------------------
    ulong    l_Ticket;
    string   l_Symbol;
    long     l_Type;
    int      l_Digits;
    double   l_EmaBuf[];
    double   l_Ema1;
    bool     l_DoClose;
    MqlTradeRequest l_Request;
    MqlTradeResult  l_Result;

    for (int i = PositionsTotal() - 1; i >= 0; i--)
    {
        l_Ticket = PositionGetTicket(i);
        l_Symbol = PositionGetString(POSITION_SYMBOL);

        if (l_Symbol != Symbol())                                          continue;
        if (PositionGetInteger(POSITION_MAGIC) != (K_Magic + I_Robot_ID)) continue;

        l_Type   = PositionGetInteger(POSITION_TYPE);
        l_Digits = (int)SymbolInfoInteger(l_Symbol, SYMBOL_DIGITS);

        l_DoClose = false;
        l_Ema1    = 0.0;

        // BUY : Close[1] < EMA_Buy[1] -> fermer
        //---------------------------------------
        if (l_Type == POSITION_TYPE_BUY)
        {
            if (CopyBuffer(m_HandleEMA_Trail_Buy, 0, 1, 1, l_EmaBuf) != 1)
            {
                LOG.WARNING(DATAS.GetStrategyName() + "EMA Trailing BUY : lecture EMA[1] échec", __FUNCTION__);
                continue;
            }
            l_Ema1 = l_EmaBuf[0];
            if (l_Close1 < l_Ema1)
            {
                l_DoClose = true;
                LOG.WARNING("📉 EMA Trailing BUY : Close[1]=" + DoubleToString(l_Close1, l_Digits) +
                            " < EMA" + IntegerToString(InpEmaBuyPeriod) + "[1]=" + DoubleToString(l_Ema1, l_Digits) +
                            " -> fermeture #" + IntegerToString(l_Ticket), __FUNCTION__);
            }
        }
        // SELL : Close[1] > EMA_Sell[1] -> fermer
        //-----------------------------------------
        else if (l_Type == POSITION_TYPE_SELL)
        {
            if (CopyBuffer(m_HandleEMA_Trail_Sell, 0, 1, 1, l_EmaBuf) != 1)
            {
                LOG.WARNING(DATAS.GetStrategyName() + "EMA Trailing SELL : lecture EMA[1] échec", __FUNCTION__);
                continue;
            }
            l_Ema1 = l_EmaBuf[0];
            if (l_Close1 > l_Ema1)
            {
                l_DoClose = true;
                LOG.WARNING("📈 EMA Trailing SELL : Close[1]=" + DoubleToString(l_Close1, l_Digits) +
                            " > EMA" + IntegerToString(InpEmaSellPeriod) + "[1]=" + DoubleToString(l_Ema1, l_Digits) +
                            " -> fermeture #" + IntegerToString(l_Ticket), __FUNCTION__);
            }
        }
        else
        {
            continue;
        }

        if (!l_DoClose) continue;

        // Anti race-condition : la position existe-t-elle encore ?
        //----------------------------------------------------------
        if (!PositionSelectByTicket(l_Ticket))
        {
            LOG.INFO("Position #" + IntegerToString(l_Ticket) +
                     " déjà fermée - EMA Trailing ignoré", __FUNCTION__);
            continue;
        }

        // Envoi ordre de fermeture au marché
        //------------------------------------
        ZeroMemory(l_Request);
        ZeroMemory(l_Result);

        l_Request.action    = TRADE_ACTION_DEAL;
        l_Request.position  = l_Ticket;
        l_Request.symbol    = l_Symbol;
        l_Request.volume    = PositionGetDouble(POSITION_VOLUME);
        l_Request.deviation = I_Deviation;
        l_Request.magic     = K_Magic + I_Robot_ID;
        l_Request.type      = (l_Type == POSITION_TYPE_BUY) ? ORDER_TYPE_SELL : ORDER_TYPE_BUY;
        l_Request.price     = (l_Type == POSITION_TYPE_BUY) ? i_tick.bid : i_tick.ask;
        l_Request.comment   = "RAZOR-EMA-TRAILING-CLOSE";

        ResetLastError();
        if (!OrderSend(l_Request, l_Result))
        {
            LOG.ERROR("EMA Trailing OrderSend échec : " + ErrorToString(GetLastError()), __FUNCTION__);
        }
        else
        {
            if (l_Result.retcode == TRADE_RETCODE_DONE         ||
                l_Result.retcode == TRADE_RETCODE_PLACED        ||
                l_Result.retcode == TRADE_RETCODE_DONE_PARTIAL)
            {
                LOG.INFO("✅ EMA Trailing exécuté #" + IntegerToString(l_Ticket) +
                         " | Type=" + (l_Type == POSITION_TYPE_BUY ? "BUY" : "SELL") +
                         " | Close[1]=" + DoubleToString(l_Close1, l_Digits) +
                         " | EMA[1]=" + DoubleToString(l_Ema1, l_Digits), __FUNCTION__);
            }
            else
            {
                LOG.WARNING("⚠️ EMA Trailing refusé #" + IntegerToString(l_Ticket) +
                            " | Retcode : " + IntegerToString(l_Result.retcode) +
                            " | " + l_Result.comment, __FUNCTION__);
            }
        }
    }
}

