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
    MqlTick    l_Tick;
    ENUM_TREND l_StTrend  = eT_Unknown;
    ENUM_TREND l_EmaTrend = eT_Unknown;

    // Lecture du tick courant (nécessaire pour BE et spread)
    //-------------------------------------------------------
    if (!SymbolInfoTick(Symbol(), l_Tick))
    {
        LOG.WARNING("ManagePositions : Impossible de lire le tick", __FUNCTION__);
        return;
    }
    
    // 1. ZONE NEWS : Priorité absolue
    //--------------------------------
    if (!PARAM.OutsideSecurityZone())
    {
       // On annule les ordres en attente immédiatement
       //----------------------------------------------
        if (HasPendingOrderForSymbol())
        {
            LOG.INFO("🔴 Zone NEWS (tick) - Annulation immédiate des ordres", __FUNCTION__);
            DATAS.CancelPendingOrder();
        }

        // BE actif même en zone NEWS pour protéger les positions ouvertes
        //-----------------------------------------------------------------
        if (K_CStrat_Apply_BE)
        {
            ApplyBreakEven(l_Tick);
        }
        return;
    }

    // 2. BREAKEVEN : Déplace le SL au BE dès que le ratio cible est atteint
    //----------------------------------------------------------------------        
    if (K_CStrat_Apply_BE)
    {
        ApplyBreakEven(l_Tick);
    }

    // 3. DIVERGENCE ST/EMA
    //---------------------
    if (HasPendingOrderForSymbol())
    {
        // Si les indicateurs ne convergent plus
        //--------------------------------------
        if (!CheckSuperTrend(l_StTrend) || !CheckEMA(l_EmaTrend) || (l_StTrend != l_EmaTrend))
        {
            // On annule l'ordre en attente
            //-----------------------------
            LOG.INFO("⚡ Divergence ST/EMA (tick) - Annulation ordre", __FUNCTION__);
            DATAS.CancelPendingOrder();
        }
    }
}