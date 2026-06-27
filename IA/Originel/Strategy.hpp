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
#define     K_CStrat_TakeProfit     2.0
#define     K_CStrat_PeriodSlow     50         // 
#define     K_CStrat_PeriodFast     20         //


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
  
    // Données des indicateurs
    //------------------------
    int     m_HandleFast;       //
    int     m_HandleSlow;       //

    // Données
    //--------
    ENUM_TIMEFRAMES m_Period;
    bool            m_InitOk;
    
    // Fonctions
    //----------
    double   FindStop(const STRUCT_STRATEGY &i_datas);
    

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
    
    // Configure la classe pour les données
    //-------------------------------------
    if (!DATAS.Config(i_strategy_name, i_period, i_folder)) return(false);

    // TODO : Initialisation des spécificités de la stratégie
    //-------------------------------------------------------

    // Initialisation    //
    //---------------
    m_HandleFast = INVALID_HANDLE;
    m_HandleSlow = INVALID_HANDLE;

    // Création des handles pour les indicateurs    // 
    //------------------------------------------
    m_HandleFast = iMA(Symbol(), m_Period, K_CStrat_PeriodFast, 0, MODE_EMA, PRICE_TYPICAL);
    if (m_HandleFast == INVALID_HANDLE)
    {
        LOG.ERROR(DATAS.GetStrategyName() + "Impossible d'initialiser l'indicateur EMA rapide !!!", __FUNCTION__);
        return(false);
    }

    m_HandleSlow = iMA(Symbol(), m_Period, K_CStrat_PeriodSlow, 0, MODE_EMA, PRICE_TYPICAL);
    if (m_HandleSlow == INVALID_HANDLE)
    {
        LOG.ERROR(DATAS.GetStrategyName() + "Impossible d'initialiser l'indicateur EMA lente !!!", __FUNCTION__);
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

    // TODO : Terminaison des spécificités de la stratégie     //
    //----------------------------------------------------

    if (m_HandleFast != INVALID_HANDLE) IndicatorRelease(m_HandleFast);
    if (m_HandleSlow != INVALID_HANDLE) IndicatorRelease(m_HandleSlow);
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
    double                   l_EMAFast[];   //
    double                   l_EMASlow[];   //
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

    // Lit les valeurs des indicateurs    //
    //--------------------------------
    if (CopyBuffer(m_HandleFast, 0, 1, 2, l_EMAFast) != 2)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "Données EMA rapide non disponibles", __FUNCTION__);
        return;
    }

    if (CopyBuffer(m_HandleSlow, 0, 1, 2, l_EMASlow) != 2)
    {
        LOG.WARNING(DATAS.GetStrategyName() + "Données EMA lente non disponibles", __FUNCTION__);
        return;
    }
    ArraySetAsSeries(l_EMAFast, true);
    ArraySetAsSeries(l_EMASlow, true);

    //--------------------
    // Contrôle si achat
    //--------------------
    

    // TODO pour analyser une opportunité d'achat
    //-------------------------------------------

    // Si une opportunité d'achat est valide      // Croisement de l'EMA à la hausse
    //--------------------------------------
    if ((l_EMASlow[0] < l_EMAFast[0]) && (l_EMASlow[1] > l_EMAFast[1]) )            //if (false)
    {
        l_NoDetection = DATAS.GetNewDetection();
        DATAS.GetData(l_NoDetection, l_Datas);
        l_Datas.Trend  = eT_Bull;
        l_Datas.Entry  = l_TickData.ask;
        l_DetectionOk  = true;
    }

    //--------------------
    // Contrôle si vente
    //--------------------
    

    // TODO pour analyser une opportunité de vente
    //--------------------------------------------

    // Si une opportunité d'achat est valide       // Croisement de l'EMA à la baisse
    //--------------------------------------
    if ((l_EMASlow[0] > l_EMAFast[0]) && (l_EMASlow[1] < l_EMAFast[1]) )            //if (false)
    {
        l_NoDetection = DATAS.GetNewDetection();
        DATAS.GetData(l_NoDetection, l_Datas);
        l_Datas.Trend  = eT_Bear;
        l_Datas.Entry  = l_TickData.bid;
        l_DetectionOk  = true;
    }

    // Gère les paramètres de la détection
    //------------------------------------
    if (l_DetectionOk)
    {
        l_Datas.StopLoss    = this.FindStop(l_Datas);
        l_Datas.TakeProfit  = l_Datas.Entry + K_CStrat_TakeProfit * (l_Datas.Entry - l_Datas.StopLoss);
        l_Datas.Size        = MONEY.CalculateLotSize(l_Datas);

        // Contrôles budgétaires
        //----------------------        
        if (l_Datas.Size <= 0.0) return;

        // Détection acceptée
        //-------------------
        l_Header = LOG.InfosLogOperation(DATAS.GetStrategyName(), l_Datas.No_detection, Symbol());
        LOG.INFO(l_Header +
                 " : Opportunité " + TrendToString(l_Datas.Trend) +
                 " : Taille = " + DoubleToString(l_Datas.Size    , MONEY.GetDigitLot()) +
                 " , Entrée = " + DoubleToString(l_Datas.Entry   , Digits()) +
                 " , StopLoss = " + DoubleToString(l_Datas.StopLoss, Digits()) +
                 " , TakeProfit = " + DoubleToString(l_Datas.TakeProfit, Digits()), __FUNCTION__);

        // Enregistre les données de la détection
        //---------------------------------------
        DATAS.SetData(l_NoDetection, l_Datas);

        // Envoi l'ordre au broker
        //-----------------------        
        BROKER.SendOrder(DATAS.GetStrategyName(), l_Datas);
    }    
}


//////////////////////////////////////////////////////////
//                                                      //
//                P R I V A T E                         //
//                                                      //
//////////////////////////////////////////////////////////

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
    // Données locales       //
    //----------------
    int      l_Loop;
    double   l_Price[];

    // Valeur par défaut     //
    //------------------
    l_Loop = 0;

    // Recherche sur le prix le plus bas
    //----------------------------------
    if (i_datas.Trend == eT_Bull)
    {
        do
        {
            // Lecture de 5 bougies pour analyser le prix le plus bas       // TODO
            //-------------------------------------------------------
            if (CopyLow(NULL, m_Period, l_Loop, 5, l_Price) != 5) return(0.0);

            // Teste le bougie centrale
            //-------------------------
            if ( (l_Price[0] > l_Price[2]) &&
                 (l_Price[1] > l_Price[2]) &&
                 (l_Price[3] > l_Price[2]) &&
                 (l_Price[4] > l_Price[2]) )
            {
                return(l_Price[2]);
            }

            // Au suivant
            //-----------
            l_Loop++;
        } while (true);        
    }

    // Recherche sur le prix le plus haut
    //-----------------------------------
    else
    {
        do
        {
            // Lecture de 5 bougies pour analyser le prix le plus haut       // TODO
            //-------------------------------------------------------
            if (CopyHigh(NULL, m_Period, l_Loop, 5, l_Price) != 5) return(0.0);

            // Teste le bougie centrale
            //-------------------------
            if ( (l_Price[0] < l_Price[2]) &&
                 (l_Price[1] < l_Price[2]) &&
                 (l_Price[3] < l_Price[2]) &&
                 (l_Price[4] < l_Price[2]) )
            {
                return(l_Price[2]);
            }

            // Au suivant
            //-----------
            l_Loop++;
        } while (true);
    }

    // Sortie impossible mais c'est sécurisant
    //----------------------------------------
    return(0.0);
}