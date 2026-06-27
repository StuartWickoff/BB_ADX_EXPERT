//+------------------------------------------------------------------+
//|                                                Strategy_SBO.mq5 |
//|                                  Structure Break of Asia (SBO)   |
//|                                                                  |
//+------------------------------------------------------------------+
#property strict


//+------------------------------------------------------------------+
//| INPUTS : Paramètres à optimiser dans le Strategy Tester          |
//+------------------------------------------------------------------+
//+------------------------------------------------------------------+
//| Classe Principale CStrategy                                      |
//+------------------------------------------------------------------+
class CStrategy
{
private:
   //--- Gestion des données internes
   CDatas          m_Datas;
   string          m_StrategyName;
   bool            m_Initialized;
   
   //--- Variables journalières
   datetime        m_LastBarTime;      // Pour détecter 09h00
   double          m_AsiaHigh;         // Plus haut 00h-09h
   double          m_AsiaLow;          // Plus bas 00h-09h
   bool            m_RangeCalculated;  // Flag range calculé
   bool            m_OrdersPlaced;     // Flag ordres placés
   
   //--- Handles indicateurs (si besoin, ici MM50 optionnelle)
   int             m_HandleMMA50;
   
   double GetSLPrice(bool isSell, double entry);
   double GetTPPrice(bool isSell, double entry, double sl);

public:
   //--- Cycle de vie
   bool   Config(const string name, const ENUM_TIMEFRAMES tf, const string folder);
   void   End();
   
   //--- Boucle principale
   void   OnTick();
   void   OnTimer(); // Optionnel si besoin de précision horaire sans tick
   
   //--- Helpers externes
   int    GetPositionNb() { return m_Datas.GetPositionNb(); }
};

//+------------------------------------------------------------------+
//| Configuration Initiale                                           |
//+------------------------------------------------------------------+
bool CStrategy::Config(const string name, const ENUM_TIMEFRAMES tf, const string folder)
{
   m_StrategyName = name + "_SBO";
   m_Initialized  = false;
   m_RangeCalculated = false;
   m_OrdersPlaced    = false;
   m_LastBarTime     = 0;
   m_AsiaHigh        = 0;
   m_AsiaLow         = 999999;
   
   ArrayFree(m_MfeTrack);
   
   if(!m_Datas.Config(m_StrategyName, tf, folder)) return false;
   
   // Initialisation EMA50 (optionnel, si on veut filtrer par tendance)
   m_HandleEMA50 = iMA(Symbol(), Inp_Timeframe, 50, 0, MODE_EMA, PRICE_CLOSE);
   if(m_HandleEMA50 == INVALID_HANDLE)
   {
      LOG.WARNING("Impossible de créer l'EMA50, continuation sans filtre tendance", __FUNCTION__);
   }
   
   m_Initialized = true;
   LOG.INFO("Stratégie SBO initialisée sur " + Symbol() + " TF:" + EnumToString(Inp_Timeframe), __FUNCTION__);
   return true;
}

//+------------------------------------------------------------------+
//| Nettoyage                                                        |
//+------------------------------------------------------------------+
void CStrategy::End()
{
   if(m_HandleEMA50 != INVALID_HANDLE) IndicatorRelease(m_HandleEMA50);
   m_Datas.End();
}

//+------------------------------------------------------------------+
//| Boucle Principale (Appelée depuis OnTick du bot principal)       |
//+------------------------------------------------------------------+
void CStrategy::OnTick()
{
   if(!m_Initialized) return;
   if(!CONTEXT.GetGeneralState()) return;

   datetime now = TimeCurrent(); // Serveur GMT+2 = Paris
   MqlDateTime dt;
   TimeToStruct(now, dt);
   
   // 1. Vérification Jour/Mois
   if(!IsSessionDay() || !IsSessionMonth())
   {
      // Si on est hors session mais qu'un ordre traîne, on annule tout
      if(m_OrdersPlaced) 
      {
         LOG.INFO("Hors session trading : Annulation des ordres", __FUNCTION__);
         m_Datas.CancelPendingOrder();
         m_OrdersPlaced = false;
      }
      // Fermeture forcée si position ouverte un jour interdit (cas rare)
      if(m_Datas.GetPositionNb() > 0)
      {
         LOG.INFO("Hors session : Clôture forcée", __FUNCTION__);
         m_Datas.CloseOfPositions();
      }
      return;
   }

   // 2. Gestion Horloge (Reset quotidien à 00h00)
   if(dt.hour == 0 && dt.min == 0 && m_RangeCalculated)
   {
      m_RangeCalculated = false;
      m_OrdersPlaced    = false;
      m_AsiaHigh        = 0;
      m_AsiaLow         = 999999;
      LOG.INFO("Nouveau jour : Reset des compteurs SBO", __FUNCTION__);
   }

   // 3. Calcul du Range Asiatique (00h00 à 09h00)
   // On scanne en continu jusqu'à 09h00
   if(!m_RangeCalculated && dt.hour < 9)
   {
      CalculateAsiaRange();
      return; // On attend la fin de la période
   }

   // 4. Placement des Ordres à 09h00 précises
   if(!m_OrdersPlaced && dt.hour == 9 && dt.min >= 0 && dt.min < 10) 
   {
      if(m_RangeCalculated)
      {
         PlaceOrders();
      }
      return;
   }

   // 5. Gestion des ordres en attente (Annulation à 13h00)
   if(dt.hour >= 13)
   {
      if(m_OrdersPlaced)
      {
         // Vérifie s'il reste des pending orders
         if(OrdersTotal() > 0)
         {
            LOG.INFO("13h00 dépassé : Annulation des ordres non déclenchés", __FUNCTION__);
            m_Datas.CancelPendingOrder();
            m_OrdersPlaced = false; // On considère la session de placement terminée
         }
      }
   }

   // 6. Gestion des positions ouvertes
   if(m_Datas.GetPositionNb() > 0)
   {
      TrackMFE(); // Mise à jour MFE pour le TimeStop
      
      // Clôture forcée à 20h00
      if(dt.hour >= 20)
      {
         LOG.INFO("20h00 atteint : Clôture forcée de toutes les positions", __FUNCTION__);
         m_Datas.CloseOfPositions();
         return;
      }
      
      // Gestion BreakEven & TimeStop
      ManageOpenPositions();
      if(Inp_TimeStop_Enabled) CheckTimeStop();
   }
}

//+------------------------------------------------------------------+
//| Calcul du High/Low Asiatique                                     |
//+------------------------------------------------------------------+
void CStrategy::CalculateAsiaRange()
{
   // On récupère les bougies depuis 00h00 jusqu'à maintenant
   datetime startOfDay = StringToTime(TimeToString(TimeCurrent(), TIME_DATE) + " 00:00");
   
   double highBuf[], lowBuf[];
   int copied = CopyHighLow(Symbol(), Inp_Timeframe, startOfDay, TimeCurrent(), highBuf, lowBuf);
   
   if(copied > 0)
   {
      for(int i=0; i<copied; i++)
      {
         if(highBuf[i] > m_AsiaHigh) m_AsiaHigh = highBuf[i];
         if(lowBuf[i] < m_AsiaLow)   m_AsiaLow  = lowBuf[i];
      }
      m_RangeCalculated = true;
      // LOG.DEBUG("Range Asie partiel: H=" + DoubleToString(m_AsiaHigh,_Digits) + " L=" + DoubleToString(m_AsiaLow,_Digits), __FUNCTION__);
   }
}

//+------------------------------------------------------------------+
//| Placement des Ordres Stop                                        |
//+------------------------------------------------------------------+
void CStrategy::PlaceOrders()
{
   double bufferPrice = Inp_BufferPoints * _Point;
   double sl, tp, entry;
   bool orderSent = false;

   // Détermination du sens
   bool trySell = Inp_BiasSell;
   bool tryBuy  = !Inp_BiasSell;

   // --- VENTE ---
   if(trySell && m_AsiaLow > 0)
   {
      entry = m_AsiaLow - bufferPrice;
      sl    = GetSLPrice(true, entry);
      tp    = GetTPPrice(true, entry, sl);
      
      if(sl < entry && tp < entry && sl > 0) // Validation basique
      {
         STRUCT_STRATEGY param;
         ZeroMemory(param);
         param.No_detection = m_Datas.GetNewDetection();
         param.Trend        = eT_Bear;
         param.Entry        = entry;
         param.StopLoss     = sl;
         param.TakeProfit   = tp;
         param.Size         = MONEY.CalculateLotSize(param);
         
         if(param.Size > 0)
         {
            LOG.INFO("Placement SELL STOP @ " + DoubleToString(entry,_Digits) + 
                     " SL:" + DoubleToString(sl,_Digits) + " TP:" + DoubleToString(tp,_Digits), __FUNCTION__);
            BROKER.SendOrder(m_StrategyName, param);
            orderSent = true;
         }
      }
   }

   // --- ACHAT ---
   if(tryBuy && m_AsiaHigh > 0)
   {
      entry = m_AsiaHigh + bufferPrice;
      sl    = GetSLPrice(false, entry);
      tp    = GetTPPrice(false, entry, sl);
      
      if(sl > entry && tp > entry && sl > 0)
      {
         STRUCT_STRATEGY param;
         ZeroMemory(param);
         param.No_detection = m_Datas.GetNewDetection();
         param.Trend        = eT_Bull;
         param.Entry        = entry;
         param.StopLoss     = sl;
         param.TakeProfit   = tp;
         param.Size         = MONEY.CalculateLotSize(param);
         
         if(param.Size > 0)
         {
            LOG.INFO("Placement BUY STOP @ " + DoubleToString(entry,_Digits) + 
                     " SL:" + DoubleToString(sl,_Digits) + " TP:" + DoubleToString(tp,_Digits), __FUNCTION__);
            BROKER.SendOrder(m_StrategyName, param);
            orderSent = true;
         }
      }
   }
   
   if(orderSent) m_OrdersPlaced = true;
}

//+------------------------------------------------------------------+
//| Calcul dynamique du SL                                           |
//+------------------------------------------------------------------+
double CStrategy::GetSLPrice(bool isSell, double entry)
{
   double range = m_AsiaHigh - m_AsiaLow;
   if(range <= 0) return 0;
   
   if(Inp_SL_Mode == eSL_Mid)
   {
      double mid = (m_AsiaHigh + m_AsiaLow) / 2.0;
      // Pour une vente, le SL doit être au dessus. Si le mid est sous l'entry, on prend le mid.
      // Sinon, on sécurise minimum au dessus.
      return (isSell) ? MathMax(mid, entry + _Point) : MathMin(mid, entry - _Point);
   }
   else // Opposite
   {
      return (isSell) ? m_AsiaHigh : m_AsiaLow;
   }
}

//+------------------------------------------------------------------+
//| Calcul dynamique du TP                                           |
//+------------------------------------------------------------------+
double CStrategy::GetTPPrice(bool isSell, double entry, double sl)
{
   double risk = MathAbs(entry - sl);
   double reward = risk * Inp_RR_Target;
   
   return (isSell) ? (entry - reward) : (entry + reward);
}

//+------------------------------------------------------------------+
//| Gestion des positions (BE)                                       |
//+------------------------------------------------------------------+
void CStrategy::ManageOpenPositions()
{
   if(!Inp_Use_BE) return;

   for(int i = PositionsTotal()-1; i >= 0; i--)
   {
      ulong ticket = PositionGetTicket(i);
      if(PositionGetString(POSITION_SYMBOL) != Symbol()) continue;
      if(PositionGetInteger(POSITION_MAGIC) != (K_Magic + I_Robot_ID)) continue;
      
      double slCurrent = PositionGetDouble(POSITION_SL);
      double entry     = PositionGetDouble(POSITION_PRICE_OPEN);
      long   type      = PositionGetInteger(POSITION_TYPE);
      
      // Récupérer le risque initial (approximatif si pas stocké précisément, ici on recalcule)
      // Idéalement, il faudrait stocker le SL initial dans m_MfeTrack ou Datas.
      // Pour simplifier, on estime le risque initial comme la distance Entry-SL original (si SL n'a pas bougé)
      // Ou on utilise le MFE tracké.
      
      int idx = FindMFEIdx(ticket);
      if(idx < 0) continue;
      
      double initialRisk = m_MfeTrack[idx].initial_risk;
      if(initialRisk <= 0) continue;
      
      double currentProfitPoints = 0;
      double priceCurrent = (type == POSITION_TYPE_BUY) ? SymbolInfoDouble(Symbol(), SYMBOL_BID) : SymbolInfoDouble(Symbol(), SYMBOL_ASK);
      
      if(type == POSITION_TYPE_BUY)
         currentProfitPoints = (priceCurrent - entry) / _Point;
      else
         currentProfitPoints = (entry - priceCurrent) / _Point;
         
      double currentR = currentProfitPoints / (initialRisk / _Point);
      
      // Trigger BE
      if(currentR >= Inp_BE_Trigger_R)
      {
         double newSL = 0;
         if(type == POSITION_TYPE_BUY)
         {
            // SL doit être >= Entry + buffer
            newSL = entry + (2 * _Point); 
            if(newSL > slCurrent)
            {
               // Modifier SL
               MqlTradeRequest req = {}; MqlTradeResult res = {};
               req.action = TRADE_ACTION_SLTP;
               req.position = ticket;
               req.sl = newSL;
               req.tp = PositionGetDouble(POSITION_TP);
               if(OrderSend(req, res))
                  LOG.INFO("BreakEven appliqué (Buy) @" + DoubleToString(newSL,_Digits), __FUNCTION__);
            }
         }
         else // Sell
         {
            newSL = entry - (2 * _Point);
            if((slCurrent == 0 || newSL < slCurrent))
            {
               MqlTradeRequest req = {}; MqlTradeResult res = {};
               req.action = TRADE_ACTION_SLTP;
               req.position = ticket;
               req.sl = newSL;
               req.tp = PositionGetDouble(POSITION_TP);
               if(OrderSend(req, res))
                  LOG.INFO("BreakEven appliqué (Sell) @" + DoubleToString(newSL,_Digits), __FUNCTION__);
            }
         }
      }
   }
}

//+------------------------------------------------------------------+
//| TimeStop : Coupe si duration > X ET MFE_historique < Y           |
//+------------------------------------------------------------------+
void CStrategy::CheckTimeStop()
{
   if(!Inp_TimeStop_Enabled) return;
   
   for(int i = PositionsTotal()-1; i >= 0; i--)
   {
      ulong t = PositionGetTicket(i);
      if(PositionGetString(POSITION_SYMBOL) != Symbol()) continue;
      if(PositionGetInteger(POSITION_MAGIC) != (K_Magic + I_Robot_ID)) continue;
      
      int idx = FindMFEIdx(t);
      if(idx < 0) continue;
      
      // Critère 1 : durée > seuil
      int dur = (int)(TimeCurrent() - m_MfeTrack[idx].open_time) / 60;
      if(dur <= (int)Inp_TimeCut_Min) continue;
      
      double risk = m_MfeTrack[idx].initial_risk;
      if(risk <= 0) continue;
      
      // Critère 2 : MFE historique < seuil (jamais montré de momentum)
      double r_max_so_far = m_MfeTrack[idx].mfe / risk;
      if(r_max_so_far >= Inp_MFE_Cut_R) continue;
      
      // Critère 3 : trade ACTUELLEMENT négatif
      if(!PositionSelectByTicket(t)) continue;
      double cur      = PositionGetDouble(POSITION_PRICE_CURRENT);
      double entry    = m_MfeTrack[idx].entry;
      long   pos_type = PositionGetInteger(POSITION_TYPE);
      double current_excursion = (pos_type == POSITION_TYPE_BUY) 
                                  ? (cur - entry) 
                                  : (entry - cur);
      
      if(current_excursion >= 0) continue;  // Trade positif ou à l'entrée → on ne coupe pas
      
      // Les 3 critères sont réunis → sortie au marché
      MqlTradeRequest req = {}; 
      MqlTradeResult  res = {};
      req.action   = TRADE_ACTION_DEAL;
      req.position = t;
      req.symbol   = Symbol();
      req.volume   = PositionGetDouble(POSITION_VOLUME);
      req.price    = (pos_type == POSITION_TYPE_BUY) 
                     ? SymbolInfoDouble(Symbol(), SYMBOL_BID) 
                     : SymbolInfoDouble(Symbol(), SYMBOL_ASK);
      req.type     = (pos_type == POSITION_TYPE_BUY) 
                     ? ORDER_TYPE_SELL : ORDER_TYPE_BUY;
      req.magic    = K_Magic + I_Robot_ID;
      req.deviation = 20;
      
      if(OrderSend(req, res) && 
         (res.retcode == TRADE_RETCODE_DONE || res.retcode == TRADE_RETCODE_PLACED))
      {
         LOG.INFO("⏱ Time-stop | #" + IntegerToString(t) +
                  " | dur=" + IntegerToString(dur) + "min" +
                  " | mfe_R=" + DoubleToString(r_max_so_far, 3) +
                  " | cur_R=" + DoubleToString(current_excursion/risk, 3) +
                  " | sortie=" + DoubleToString(res.price, _Digits), 
                  __FUNCTION__);
      }
   }
}

//+------------------------------------------------------------------+
//| Tracking MFE (Maximum Favorable Excursion)                       |
//+------------------------------------------------------------------+
void CStrategy::TrackMFE()
{
   for(int i = PositionsTotal()-1; i >= 0; i--)
   {
      ulong ticket = PositionGetTicket(i);
      if(PositionGetString(POSITION_SYMBOL) != Symbol()) continue;
      if(PositionGetInteger(POSITION_MAGIC) != (K_Magic + I_Robot_ID)) continue;
      
      int idx = FindMFEIdx(ticket);
      if(idx < 0)
      {
         // Nouvelle position, on l'ajoute
         int size = ArraySize(m_MfeTrack);
         ArrayResize(m_MfeTrack, size+1);
         idx = size;
         m_MfeTrack[idx].ticket      = ticket;
         m_MfeTrack[idx].open_time   = TimeCurrent();
         m_MfeTrack[idx].entry       = PositionGetDouble(POSITION_PRICE_OPEN);
         m_MfeTrack[idx].initial_risk = MathAbs(PositionGetDouble(POSITION_PRICE_OPEN) - PositionGetDouble(POSITION_SL));
         m_MfeTrack[idx].mfe         = 0;
      }
      
      // Mise à jour MFE
      double currentPrice = (PositionGetInteger(POSITION_TYPE) == POSITION_TYPE_BUY) 
                            ? SymbolInfoDouble(Symbol(), SYMBOL_BID) 
                            : SymbolInfoDouble(Symbol(), SYMBOL_ASK);
                            
      double excursion = 0;
      if(PositionGetInteger(POSITION_TYPE) == POSITION_TYPE_BUY)
         excursion = currentPrice - m_MfeTrack[idx].entry;
      else
         excursion = m_MfeTrack[idx].entry - currentPrice;
         
      if(excursion > m_MfeTrack[idx].mfe)
         m_MfeTrack[idx].mfe = excursion;
   }
   
   // Nettoyage des positions fermées dans le tableau MFE
   for(int i = ArraySize(m_MfeTrack)-1; i >= 0; i--)
   {
      if(!PositionSelectByTicket(m_MfeTrack[i].ticket))
      {
         ArraySwap(m_MfeTrack, i, ArraySize(m_MfeTrack)-1);
         ArrayResize(m_MfeTrack, ArraySize(m_MfeTrack)-1);
      }
   }
}

int CStrategy::FindMFEIdx(ulong ticket)
{
   for(int i=0; i<ArraySize(m_MfeTrack); i++)
      if(m_MfeTrack[i].ticket == ticket) return i;
   return -1;
}

//+------------------------------------------------------------------+
//| Filtres Jours/Mois                                               |
//+------------------------------------------------------------------+
bool CStrategy::IsSessionDay()
{
   MqlDateTime dt; TimeToStruct(TimeCurrent(), dt);
   int dayOfWeek = dt.day_of_week; // 0=DIM, 1=LUN...
   
   int count = ArraySize(Inp_DayOff);
   for(int i=0; i<count; i++)
      if(dayOfWeek == Inp_DayOff[i]) return false;
      
   return true;
}

bool CStrategy::IsSessionMonth()
{
   MqlDateTime dt; TimeToStruct(TimeCurrent(), dt);
   int month = dt.mon; // 1=JAN...
   
   int count = ArraySize(Inp_MonthOff);
   for(int i=0; i<count; i++)
      if(month == Inp_MonthOff[i]) return false;
      
   return true;
}
