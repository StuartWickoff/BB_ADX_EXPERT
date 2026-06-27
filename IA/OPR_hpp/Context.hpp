//+------------------------------------------------------------------+
//| Gère le contexte du logiciel dans les environnements             |
//| MetaTrader, le marché et le courtier                            |
//| (Le code est compatible MT4 et MT5)                             |
//|                                                                  |
//| - Avertissement des changements d'états                         |
//| - Détection d'une nouvelle bougie                               |
//|                                                                  |
//+------------------------------------------------------------------+
//|                                                                  |
//| Liste des fonctions et leur rôle :                              |
//|                                                                  |
//| PUBLIC :                                                        |
//| - Config()              : Configurer la classe                  |
//| - Cyclic()              : Surveillance cyclique des changements |
//| - SetRun(state)         : Enregistre l'état de marche du robot  |
//| - SetSimulation(state)  : Enregistre le mode du robot           |
//| - GetRunState()         : Lit l'état de marche du robot         |
//| - GetSimuState()        : Lit le mode du robot                  |
//| - GetMarketState()      : Lit l'état du marché                  |
//| - GetMarketOpen()       : Indique si le marché est ouvert ou pas|
//| - GetNetworkState()     : Indique l'état du réseau avec le courtier
//| - GetBrokerState()      : Indique la disponibilité du courtier  |
//| - GetTerminalState()    : Lit la configuration du terminal      |
//| - GetSoftState()        : Lit l'état du logiciel                |
//| - GetGeneralState()     : Lit la synthèse des états pour trader |
//| - NewCandle()           : Détection d'une nouvelle bougie       |
//|                                                                  |
//| PRIVATE :                                                       |
//| - CheckMarketOpen()     : Vérification de l'ouverture du marché |
//| - CheckMarketData()     : Vérification des données du marché    |
//| - CheckNetworkState()   : Vérification de l'état du réseau      |
//| - CheckBrokerState()    : Vérification de la config du courtier |
//| - CheckTerminalState()  : Vérification de la config du terminal |
//| - CheckSoftwareState()  : Vérification de la config du logiciel |
//|                                                                  |
//+------------------------------------------------------------------+

//////////////////////////////////////////////////////////
//                                                      //
//                  C L A S S                           //
//                                                      //
//////////////////////////////////////////////////////////

class CContext
{
//================================
//---  PRIVATE
//================================
private:

    // DonnÃ©es pour les sessions du marchÃ©
    //------------------------------------
    uint        m_CheckTick;          // Pour le contrÃ´le d'un marchÃ© figÃ©
    datetime    m_ServerTime;         // Pour vÃ©rifier si le marchÃ© est figÃ©

    // DonnÃ©es pour les Ã©tats
    //-----------------------
    bool      m_Run;           // Le robot est en mode RUN
    bool      m_Simulation;    // Le robot est en mode SIMULATION
    bool      m_MarketOpen;    // Le marchÃ© est ouvert
    bool      m_MarketOk;      // Le marchÃ© fourni des donnÃ©es
    bool      m_NetworkOk;     // Le rÃ©seau est opÃ©rationnel
    bool      m_BrokerOk;      // La conf du broker permet le trading
    bool      m_TerminalOk;    // La conf du terminal permet le trading automatique
    bool      m_SoftOk;        // La conf du logiciel permet le trading automatique

    // Fonctions
    //---
    void CheckMarketOpen(void);
    void CheckMarketData(void);
    void CheckNetworkState(void);
    void CheckBrokerState(void);
    void CheckTerminalState(void);
    void CheckSoftwareState(void);

//================================
//---  PUBLIC
//================================
public:
    // DonnÃ©es pour dÃ©tecter une nouvelle bougie
    //------------------------------------------
    datetime    m_LastZeroBarTime;            // DerniÃ¨re bougie de #0

    // Fonctions
    //----------
    void Config(void);
    void Cyclic(void);

    // Infos venants de l'extÃ©rieur
    //-----------------------------
    void SetRun             (const bool i_state)           {m_Run        = i_state;  }
    void SetSimulation      (const bool i_state)           {m_Simulation = i_state;  }

    // Fonctions pour lire les Ã©tats
    //------------------------------
    bool GetRunState        (void)         { return(m_Run);        }
    bool GetSimuState       (void)         { return(m_Simulation); }
    bool GetMarketState     (void)         { return(m_MarketOk);   }
    bool GetMarketOpen      (void)         { return(m_MarketOpen); }
    bool GetNetworkState    (void)         { return(m_NetworkOk);  }
    bool GetBrokerState     (void)         { return(m_BrokerOk);   }
    bool GetTerminalState   (void)         { return(m_TerminalOk); }
    bool GetSoftState       (void)         { return(m_SoftOk);     }
    bool GetGeneralState    (void);
    bool NewCandle          (void);
};

//////////////////////////////////////////////////////////
//                                                      //
//              F U N C T I O N S                       //
//                                                      //
//////////////////////////////////////////////////////////
//+------------------------------------------------------------------+
//| Config                                                           |
//| Initialise les paramÃ¨tres de l'objet                            |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CContext::Config(void)
{
   // Initialise les Ã©tats
   //---------------------
   m_LastZeroBarTime = 0;

   m_CheckTick   = GetTickCount();
   m_ServerTime  = TimeCurrent();

   m_Run         = true;
   m_Simulation  = false;
   m_MarketOpen  = false;
   m_MarketOk    = false;
   m_NetworkOk   = false;
   m_BrokerOk    = false;
   m_TerminalOk  = false;
   m_SoftOk      = false;
}

//+------------------------------------------------------------------+
//| Cyclic                                                           |
//| Analyse les donnÃ©es contextuelles pour dÃ©finir les Ã©tats       |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CContext::Cyclic(void)
{
    // VÃ©rification globale du contexte
    //---------------------------------
    this.CheckMarketOpen();
    this.CheckMarketData();
    this.CheckNetworkState();
    this.CheckBrokerState();    
    this.CheckTerminalState();
    this.CheckSoftwareState();
}

//+------------------------------------------------------------------+
//| GetGeneralState                                                  |
//| Retourne l'Ã©tat pour savoir si le logiciel est bien configurÃ©  |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  TRUE si le logiciel est bien configurÃ©                         |
//+------------------------------------------------------------------+
bool CContext::GetGeneralState(void)
{
    // Variable locale
    //---------------
    bool l_ConfigOk;

    // DÃ©fini l'Ã©tat du logiciel pour trader
    //--------------------------------------
    l_ConfigOk  = MQLInfoInteger(MQL_TESTER);
    l_ConfigOk |= (m_MarketOk && m_NetworkOk && m_BrokerOk && m_TerminalOk && m_SoftOk);
    return(l_ConfigOk);
}

//+------------------------------------------------------------------+
//| NewCandle                                                        |
//| DÃ©tecte une nouvelle bougie et nettoie les dÃ©tections obslÃ¨tes |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  TRUE si une nouvelle bougie est dÃ©tectÃ©e                      |
//+------------------------------------------------------------------+
bool CContext::NewCandle(void)
{
    // Variable locale
    //----------------
    datetime   l_Times[];
    bool       l_NewCandle;

    // Lit les temps des bougies
    //--------------------------
    if (CopyTime(Symbol(), PERIOD_CURRENT, 0, 2, l_Times) != 2)
    {
        return(false);
    }
    ArraySetAsSeries(l_Times, true);

    // ContrÃ´le si la bougie 0 est passÃ©e en seconde position
    // Donc, nouvelle bougie
    //-------------------------------------------------------
    l_NewCandle = (m_LastZeroBarTime == l_Times[1]);

    // MÃ©morisation
    //-------------
    m_LastZeroBarTime = l_Times[0];
    return(l_NewCandle);

    
}

//////////////////////////////////////////////////////////
//                                                      //
//                P R I V A T E                         //
//                                                      //
//////////////////////////////////////////////////////////
//+------------------------------------------------------------------+
//| CheckMarketOpen                                                  |
//| VÃ©rification pour savoir si le marchÃ© est ouvert ou non        |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CContext::CheckMarketOpen(void)
{
    // Local data
    //-----------
    datetime    l_CurrentTime;
    bool        l_PrevState;       // VÃ©rification de l'Ã©volution de l'Ã©tat

    // Initialisation
    //---------------
    l_PrevState  = m_MarketOpen;
    m_MarketOpen = true;

    // VÃ©rification si le temps du marchÃ© est bloquÃ© depuis plus d'une minute
    //-----------------------------------------------------------------------
    l_CurrentTime = TimeCurrent();
    if (l_CurrentTime == m_ServerTime)
    {
        if ((GetTickCount() - m_CheckTick) >= 60000)
        {
            m_MarketOpen = false;
        }
    }
    else
    {
        m_ServerTime = l_CurrentTime;
        m_CheckTick  = GetTickCount();
    }

    // Information en cas de changement d'Ã©tat
    //----------------------------------------
    if (!l_PrevState && m_MarketOpen)
    {
        LOG.INFO("Le marchÃ© " + Symbol() +" est ouvert" , __FUNCTION__);
    }
    if (l_PrevState && !m_MarketOpen)
    {
        LOG.WARNING("Le marchÃ© " + Symbol() +" est figÃ© depuis une minute" , __FUNCTION__);   
    }
}
//+------------------------------------------------------------------+
//| CheckMarketData                                                  |
//| VÃ©rification pour savoir si le marchÃ© a des donnÃ©es           |
//| disponibles                                                       |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CContext::CheckMarketData(void)
{
    // Variables locales
    //------------------
    double       l_MinLot;          // Taille de lot minimum
    double       l_MaxLot;          // Taille de lot maximum
    double       l_StepLot;         // Pas pour un lot
    bool         l_PrevState;       // VÃ©rification de l'Ã©volution de l'Ã©tat

    // Initialisation
    //---------------
    l_PrevState  = m_MarketOk;
    l_MinLot     = SymbolInfoDouble(Symbol(), SYMBOL_VOLUME_MIN);
    l_MaxLot     = SymbolInfoDouble(Symbol(), SYMBOL_VOLUME_MAX);
    l_StepLot    = SymbolInfoDouble(Symbol(), SYMBOL_VOLUME_STEP);

    // Extrait l'Ã©tat
    //---------------
    m_MarketOk = ((l_MinLot != 0) && (l_MaxLot != 0) && (l_StepLot != 0));

    // Information en cas de changement d'Ã©tat
    //----------------------------------------
    if (l_PrevState && !m_MarketOk)
    {
        LOG.WARNING("Le marchÃ© " + Symbol() + " n'est pas utilisable", __FUNCTION__);
    }
    if (!l_PrevState && m_MarketOk)
    {
        LOG.INFO("Le marchÃ© " + Symbol() + " est utilisable", __FUNCTION__);
    }
}

//+------------------------------------------------------------------+
//| CheckNetworkState                                                |
//| VÃ©rification pour savoir si le rÃ©seau est opÃ©rationnel        |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CContext::CheckNetworkState(void)
{
    // Variables locales
    //------------------
    bool         l_PrevState;       // VÃ©rification de l'Ã©volution de l'Ã©tat
    
    // Initialisation
    //---------------
    l_PrevState = m_NetworkOk;

    // Extrait l'Ã©tat
    //---------------
    m_NetworkOk = TerminalInfoInteger(TERMINAL_CONNECTED);

    // Information en cas de changement d'Ã©tat
    //----------------------------------------
    if (l_PrevState && !m_NetworkOk)
    {
        LOG.WARNING("Le rÃ©seau n'est pas connectÃ©", __FUNCTION__);
    }
    if (!l_PrevState && m_NetworkOk)
    {
        LOG.INFO("Le rÃ©seau est connectÃ©", __FUNCTION__);
    }   
}
//+------------------------------------------------------------------+
//| CheckBrokerState                                                 |
//| VÃ©rification pour savoir si le courtier est bien configurÃ©     |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CContext::CheckBrokerState(void)
{
    // Variables locales
    //------------------
    bool         l_PrevState;       // VÃ©rification de l'Ã©volution de l'Ã©tat

    // Initialisation
    //---------------
    l_PrevState = m_BrokerOk;

    // Extrait l'Ã©tat
    //---------------
    m_BrokerOk = AccountInfoInteger(ACCOUNT_TRADE_ALLOWED) && AccountInfoInteger(ACCOUNT_TRADE_EXPERT);

    // Information en cas de changement d'Ã©tat
    //----------------------------------------
    if (l_PrevState && !m_BrokerOk)
    {
        LOG.WARNING("Le compte n'est pas configurÃ© pour le trading", __FUNCTION__);
    }
    if (!l_PrevState && m_BrokerOk)
    {
        LOG.INFO("Le compte est bien configurÃ© pour le trading", __FUNCTION__);
    }   
}

//+------------------------------------------------------------------+
//| CheckTerminalState                                               |
//| VÃ©rification pour savoir si le terminal est bien configurÃ©     |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CContext::CheckTerminalState(void)
{
    // Variables locales
    //------------------
    bool         l_PrevState;       // VÃ©rification de l'Ã©volution de l'Ã©tat

    // Initialisation
    //---------------
    l_PrevState = m_TerminalOk;

    // Extrait l'Ã©tat
    //---------------
    m_TerminalOk = (bool)TerminalInfoInteger(TERMINAL_TRADE_ALLOWED);

    // Information en cas de changement d'Ã©tat
    //----------------------------------------
    if (l_PrevState && !m_TerminalOk)
    {
        LOG.WARNING("Le trading automatique est dÃ©sactivÃ© dans le terminal", __FUNCTION__);
    }
    if (!l_PrevState && m_TerminalOk)
    {
        LOG.INFO("Le trading automatique est activÃ© dans le terminal", __FUNCTION__);
    }   
}
//+------------------------------------------------------------------+
//| CheckSoftwareState                                               |
//| VÃ©rification pour savoir si le logiciel est bien configurÃ©     |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  None                                                            |
//+------------------------------------------------------------------+
void CContext::CheckSoftwareState(void)
{
    // Variables locales
    //------------------
    bool         l_PrevState;       // VÃ©rification de l'Ã©volution de l'Ã©tat

    // Initialisation
    //---------------
    l_PrevState = m_SoftOk;

    // Extrait l'Ã©tat
    //---------------
    m_SoftOk = (bool)MQLInfoInteger(MQL_TRADE_ALLOWED);

    // Information en cas de changement d'Ã©tat
    //----------------------------------------
    if (l_PrevState && !m_SoftOk)
    {
        LOG.WARNING("Le logiciel n'est pas configurÃ© pour le trading automatique", __FUNCTION__);
    }
    if (!l_PrevState && m_SoftOk)
    {
        LOG.INFO("Le logiciel est configurÃ© pour le trading automatique", __FUNCTION__);
    }   
}




