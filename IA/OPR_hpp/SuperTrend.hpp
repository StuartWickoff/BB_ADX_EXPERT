//+------------------------------------------------------------------+
//|                                                   SuperTrend.mq5  |
//|                                 Copyright 2024, Votre Nom         |
//|                                            https://www.mql5.com   |
//+------------------------------------------------------------------+
#property copyright "Copyright 2024, Votre Nom"
#property link      "https://www.mql5.com"
#property version   "1.00"
#property indicator_chart_window
#property indicator_buffers 3
#property indicator_plots   1

//--- plot SuperTrend
#property indicator_label1  "SuperTrend"
#property indicator_type1   DRAW_COLOR_LINE
#property indicator_color1  clrLime,clrRed
#property indicator_style1  STYLE_SOLID
#property indicator_width1  2

//--- ParamÃ¨tres input
input int      InpPeriod     = 10;     // PÃ©riode ATR
input double   InpMultiplier = 3.0;    // Multiplicateur

//--- Buffers indicateur
double         SuperTrendBuffer[];     // Ligne SuperTrend
double         ColorBuffer[];          // Couleur (0=vert/hausse, 1=rouge/baisse)
double         DirectionBuffer[];      // Direction (1=hausse, -1=baisse)

//--- Handle ATR
int            m_atr_handle;

//+------------------------------------------------------------------+
//| Custom indicator initialization function                         |
//+------------------------------------------------------------------+
int OnInit()
{
    //--- Indicateur buffers
    SetIndexBuffer(0, SuperTrendBuffer, INDICATOR_DATA);
    SetIndexBuffer(1, ColorBuffer, INDICATOR_COLOR_INDEX);
    SetIndexBuffer(2, DirectionBuffer, INDICATOR_CALCULATIONS);
    
    //--- Initialisation ATR
    m_atr_handle = iATR(NULL, 0, InpPeriod);
    if(m_atr_handle == INVALID_HANDLE)
    {
        Print("Erreur crÃ©ation handle ATR");
        return(INIT_FAILED);
    }
    
    //--- Nom de l'indicateur
    IndicatorSetString(INDICATOR_SHORTNAME, "SuperTrend(" + 
                       IntegerToString(InpPeriod) + "," + 
                       DoubleToString(InpMultiplier, 1) + ")");
    
    //--- PrÃ©cision d'affichage
    IndicatorSetInteger(INDICATOR_DIGITS, _Digits);
    
    return(INIT_SUCCEEDED);
}

//+------------------------------------------------------------------+
//| Custom indicator iteration function                              |
//+------------------------------------------------------------------+
int OnCalculate(const int rates_total,
                const int prev_calculated,
                const datetime &time[],
                const double &open[],
                const double &high[],
                const double &low[],
                const double &close[],
                const long &tick_volume[],
                const long &volume[],
                const int &spread[])
{
    //--- VÃ©rification du nombre de barres
    if(rates_total < InpPeriod)
        return(0);
    
    //--- DÃ©terminer la position de dÃ©part
    int start;
    if(prev_calculated == 0)
        start = InpPeriod;
    else
        start = prev_calculated - 1;
    
    //--- Copier les valeurs ATR
    double atr[];
    ArraySetAsSeries(atr, true);
    ArraySetAsSeries(high, true);
    ArraySetAsSeries(low, true);
    ArraySetAsSeries(close, true);
    ArraySetAsSeries(SuperTrendBuffer, true);
    ArraySetAsSeries(ColorBuffer, true);
    ArraySetAsSeries(DirectionBuffer, true);
    
    int copied = CopyBuffer(m_atr_handle, 0, 0, rates_total, atr);
    if(copied <= 0)
        return(0);
    
    //--- Calcul SuperTrend
    for(int i = start; i < rates_total && !IsStopped(); i++)
    {
        int pos = rates_total - 1 - i;
        
        //--- Calcul des bandes de base
        double hl2 = (high[pos] + low[pos]) / 2.0;
        double upperBand = hl2 + (InpMultiplier * atr[pos]);
        double lowerBand = hl2 - (InpMultiplier * atr[pos]);
        
        //--- Variables statiques pour mÃ©moriser l'Ã©tat prÃ©cÃ©dent
        static double prevUpperBand = 0;
        static double prevLowerBand = 0;
        static double prevSuperTrend = 0;
        static double prevDirection = 1;
        
        //--- Initialisation premiÃ¨re barre
        if(pos == rates_total - InpPeriod - 1)
        {
            prevUpperBand = upperBand;
            prevLowerBand = lowerBand;
            prevSuperTrend = lowerBand;
            prevDirection = 1;
        }
        
        //--- Calcul bandes finales
        double finalUpperBand = upperBand;
        double finalLowerBand = lowerBand;
        
        if(upperBand < prevUpperBand || close[pos + 1] > prevUpperBand)
            finalUpperBand = upperBand;
        else
            finalUpperBand = prevUpperBand;
        
        if(lowerBand > prevLowerBand || close[pos + 1] < prevLowerBand)
            finalLowerBand = lowerBand;
        else
            finalLowerBand = prevLowerBand;
        
        //--- DÃ©termination de la tendance
        double supertrend = 0;
        double direction = prevDirection;
        
        if(prevDirection == 1) // Tendance haussiÃ¨re
        {
            if(close[pos] <= finalLowerBand)
            {
                supertrend = finalUpperBand;
                direction = -1;
            }
            else
            {
                supertrend = finalLowerBand;
                direction = 1;
            }
        }
        else // Tendance baissiÃ¨re
        {
            if(close[pos] >= finalUpperBand)
            {
                supertrend = finalLowerBand;
                direction = 1;
            }
            else
            {
                supertrend = finalUpperBand;
                direction = -1;
            }
        }
        
        //--- Remplissage des buffers
        SuperTrendBuffer[pos] = supertrend;
        DirectionBuffer[pos] = direction;
        ColorBuffer[pos] = (direction == 1) ? 0 : 1; // 0=vert, 1=rouge
        
        //--- MÃ©morisation pour la prochaine itÃ©ration
        prevUpperBand = finalUpperBand;
        prevLowerBand = finalLowerBand;
        prevSuperTrend = supertrend;
        prevDirection = direction;
    }
    
    //--- Retourner la valeur de prev_calculated pour la prochaine call
    return(rates_total);
}
//+------------------------------------------------------------------+




