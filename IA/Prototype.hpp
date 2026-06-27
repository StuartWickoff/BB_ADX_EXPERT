void OnStart()
  {
//--- déclare et initialise la demande de trade et le résultat
   MqlTradeRequest request;
   MqlTradeResult  result;
   int total=PositionsTotal(); // nombre de positions ouvertes
//--- boucle sur toutes les positions ouvertes
   for(int i=0; i<total; i++)
     {
      //--- paramètres de l'ordre
      ulong  position_ticket=PositionGetTicket(i);// ticket de la position
      string position_symbol=PositionGetString(POSITION_SYMBOL); // symbole 
      int    digits=(int)SymbolInfoInteger(position_symbol,SYMBOL_DIGITS); // nombre de décimales
      ulong  magic=PositionGetInteger(POSITION_MAGIC); // MagicNumber de la position
      double volume=PositionGetDouble(POSITION_VOLUME);    // volume de la position
      double sl=PositionGetDouble(POSITION_SL);  // Stop Loss de la position
      double tp=PositionGetDouble(POSITION_TP);  // Take Profit de la position
      ENUM_POSITION_TYPE type=(ENUM_POSITION_TYPE)PositionGetInteger(POSITION_TYPE);  // type de la position
      //--- affiche quelques informations sur la position
      PrintFormat("#%I64u %s  %s  %.2f  %s  sl: %s  tp: %s  [%I64d]",
                  position_ticket,
                  position_symbol,
                  EnumToString(type),
                  volume,
                  DoubleToString(PositionGetDouble(POSITION_PRICE_OPEN),digits),
                  DoubleToString(sl,digits),
                  DoubleToString(tp,digits),
                  magic);
      //--- si le MagicNumber correspond et que le Stop Loss et le Take Profit ne sont pas définis
      if(magic==EXPERT_MAGIC && sl==0 && tp==0)
        { 
         //--- calcule les niveaux de prix actuels
         double price=PositionGetDouble(POSITION_PRICE_OPEN);
         double bid=SymbolInfoDouble(position_symbol,SYMBOL_BID);
         double ask=SymbolInfoDouble(position_symbol,SYMBOL_ASK);
         int    stop_level=(int)SymbolInfoInteger(position_symbol,SYMBOL_TRADE_STOPS_LEVEL);
         double price_level;
         //--- si la distance de décalage minimum autorisée en points du prix de cloturê courant n'est pas définie
         if(stop_level<=0)
            stop_level=150; // définit la distance de décalage de 150 points du priwx de clôture courant
         else
            stop_level+=50; // définit la distance de décalage à (SYMBOL_TRADE_STOPS_LEVEL + 50) points pour la fiabilité
 
         //--- calcul et arrondi des valeurs du Stop Loss et du Take Profit
         price_level=stop_level*SymbolInfoDouble(position_symbol,SYMBOL_POINT);
         if(type==POSITION_TYPE_BUY)
           {
            sl=NormalizeDouble(bid-price_level,digits);
            tp=NormalizeDouble(ask+price_level,digits);
           }
         else
           {
            sl=NormalizeDouble(ask+price_level,digits);
            tp=NormalizeDouble(bid-price_level,digits);
           }
         //--- remise à zéro de la demande et du résultat
         ZeroMemory(request);
         ZeroMemory(result);
         //--- définition des paramètres de l'opération
         request.action  =TRADE_ACTION_SLTP; // type de l'opération de trading
         request.position=position_ticket;   // ticket de la position
         request.symbol=position_symbol;     // symbole 
         request.sl      =sl;                // Stop Loss de la position
         request.tp      =tp;                // Take Profit de la position
         request.magic=EXPERT_MAGIC;         // MagicNumber de la position
         //--- affiche des informations sur la modification
         PrintFormat("Modification de #%I64d %s %s",position_ticket,position_symbol,EnumToString(type));
         //--- envoi de la demande
         if(!OrderSend(request,result))
            PrintFormat("OrderSend erreur %d",GetLastError());  // en cas d'échec de l'envoi, affiche le code de l'erreur
         //--- informations sur l'opération   
         PrintFormat("retcode=%u  deal=%I64u  order=%I64u",result.retcode,result.deal,result.order);
        }
     }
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
```

---

## 📊 Exemple de calcul

### Configuration
```
Entry Price (BUY)  : 1.10000
K_Buffer_BE        : 5 points
Point              : 0.00001 (pour EURUSD)  