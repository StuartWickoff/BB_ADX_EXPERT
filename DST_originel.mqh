#property once
//+------------------------------------------------------------------+
//|                                                                  |
//| DST.mqh                                                          |
//| Gestion dynamique des fuseaux horaires, DST et config actifs     |
//|                                                                  |
//| Contexte :                                                       |
//|  - Trader basé au Togo (GMT+0, pas de DST)                       |
//|  - Serveur 5ers : suit le DST américain (GMT+3 été / GMT+2 hiver)|
//|  - Les heures des stratégies sont données en heure de Paris      |
//|                                                                  |
//| Types exportés :                                                 |
//|  ENUM_MARKET          : type de marché (US / DAX / Nikkei)       |
//|  ENUM_SYMBOL_KEY      : clé de l'actif tradé                     |
//|  STRUCT_SYMBOL_CONFIG : configuration complète d'un actif        |
//|                                                                  |
//| Fonctions exportées :                                            |
//|  IsUSSummer()         → bool                                     |
//|  GetServerOffset()    → int                                      |
//|  IsEuropeanSummer()   → bool                                     |
//|  GetOprHours(...)     → void                                     |
//|  GetSymbolConfig(...) → STRUCT_SYMBOL_CONFIG                     |
//|                                                                  |
//| Sources des paramètres :                                         |
//|  - risk_reward, apply_be, breakeven_r : backtest 20 ans          |
//|  - offset_points, buffer_be           : TODO via optimisation    |
//|                                                                  |
//+------------------------------------------------------------------+

//+------------------------------------------------------------------+
//| ENUM_MARKET                                                      |
//| Type de marché — détermine la logique DST à appliquer            |
//+------------------------------------------------------------------+
enum ENUM_MARKET
{
    eM_US     = 0,   // Marchés US (NYSE/NASDAQ)
    eM_EU     = 1,   // Marchés EURO (DAX/EU50)
    eM_Nikkei = 2,   // Nikkei (TSE Tokyo)
};

//+------------------------------------------------------------------+
//| ENUM_SYMBOL_KEY                                                  |
//| Clé de l'actif — détermine toute la configuration en interne     |
//+------------------------------------------------------------------+
enum ENUM_SYMBOL_KEY
{
    eSK_NASDAQ    = 0,   // NAS100USD — Nasdaq 100
    eSK_DOW_JONES = 1,   // US30USD   — Dow Jones
    eSK_GOLD      = 2,   // XAUUSD    — Or
    eSK_OIL       = 3,   // WTICOUSD  — Pétrole WTI
    eSK_USDCAD    = 4,   // USDCAD    — Dollar canadien
    eSK_BITCOIN   = 5,   // BTCUSD    — Bitcoin
    eSK_DAX       = 6,   // DE30EUR   — DAX allemand
    eSK_NIKKEI    = 7,   // JP225USD  — Nikkei japonais
    eSK_EU50      = 8,   // EU50      — EuroStoxx
    eSK_SPX       = 9,   // SP500     — SP-500
};

//+------------------------------------------------------------------+
//| STRUCT_SYMBOL_CONFIG                                             |
//| Configuration complète d'un actif                                |
//+------------------------------------------------------------------+
struct STRUCT_SYMBOL_CONFIG
{
    // Marché et DST
    //--------------
    ENUM_MARKET market;

    // Paramètres de stratégie OPR (source : backtest 20 ans)
    //--------------------------------------------------------
    double      risk_reward;      // Ratio Risk/Reward (colonne TP)
    double      offset_points;    // Buffer anti fausse cassure — TODO optimisation
    bool        apply_be;         // Activer le BreakEven ?
    double      breakeven_r;      // Ratio R pour déclencher le BE (colonne BE)
    double      buffer_be;        // Buffer BE en points — TODO optimisation

    // Filtres de session
    //--------------------
    // Conventions :
    //  excluded_months : numéro du mois (1=jan ... 12=dec)
    //  excluded_days   : 0=dim, 1=lun, 2=mar, 3=mer, 4=jeu, 5=ven, 6=sam
    //--------------------
    int         excluded_months[4];
    int         nb_excl_months;
    int         excluded_days[4];
    int         nb_excl_days;
};

//+------------------------------------------------------------------+
//| IsUSSummer                                                       |
//| Détermine si les USA sont actuellement en heure d'été (EDT)      |
//|                                                                  |
//| Règles US :                                                      |
//|  - Passage à l'heure d'été  : 2e dimanche de MARS      02h UTC   |
//|  - Retour à l'heure d'hiver : 1er dimanche de NOVEMBRE 02h UTC   |
//|                                                                  |
//| ⚠️  En backtesting TimeGMT() = TimeCurrent() (heure serveur)     |
//|     StringToTime() retourne aussi du temps serveur               |
//|     → les deux sont cohérents, la comparaison reste valide       |
//|     → pour les mois sans ambiguïté (avril→octobre) aucune        |
//|        comparaison d'heure n'est faite : retour immédiat         |
//|                                                                  |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  TRUE  = USA en heure d'été (EDT) → serveur 5ers GMT+3           |
//|  FALSE = USA en heure d'hiver (EST) → serveur 5ers GMT+2         |
//+------------------------------------------------------------------+
bool IsUSSummer(void)
{
    datetime    l_NowGMT = TimeGMT();
    MqlDateTime l_Dt;
    TimeToStruct(l_NowGMT, l_Dt);

    int l_Year  = l_Dt.year;
    int l_Month = l_Dt.mon;

    // Mois sans ambiguïté
    //---------------------
    if (l_Month > 3 && l_Month < 11) return(true);   // Avril→Octobre : toujours été US
    if (l_Month < 3 || l_Month > 11) return(false);  // Décembre→Février : toujours hiver US

    // Mars : 2e dimanche à 02h00 UTC
    //--------------------------------
    if (l_Month == 3)
    {
        datetime l_FirstDay = StringToTime(IntegerToString(l_Year) + ".03.01 00:00");
        MqlDateTime l_First;
        TimeToStruct(l_FirstDay, l_First);

        int      l_DaysToFirstSun = (l_First.day_of_week == 0) ? 0 : (7 - l_First.day_of_week);
        datetime l_SecondSun      = l_FirstDay + (datetime)((l_DaysToFirstSun + 7) * 86400);
        datetime l_Switch         = l_SecondSun + 2 * 3600;

        return(l_NowGMT >= l_Switch);
    }

    // Novembre : 1er dimanche à 02h00 UTC
    //--------------------------------------
    datetime l_FirstDay = StringToTime(IntegerToString(l_Year) + ".11.01 00:00");
    MqlDateTime l_First;
    TimeToStruct(l_FirstDay, l_First);

    int      l_DaysToFirstSun = (l_First.day_of_week == 0) ? 0 : (7 - l_First.day_of_week);
    datetime l_FirstSun       = l_FirstDay + (datetime)(l_DaysToFirstSun * 86400);
    datetime l_Switch         = l_FirstSun + 2 * 3600;

    return(l_NowGMT < l_Switch);
}

//+------------------------------------------------------------------+
//| GetServerOffset                                                  |
//| Calcule l'offset du serveur 5ers par rapport à GMT               |
//| Le serveur suit le DST américain → GMT+3 (été US) / GMT+2 hiver  |
//|                                                                  |
//| ⚠️  Bug backtesting MT5 :                                         |
//|     TimeGMT() retourne TimeCurrent() (heure serveur)             |
//|     → TimeCurrent() - TimeGMT() = 0 → clampé à 2 toute l'année   |
//|     → Nikkei cherche 02h00 au lieu de 03h00 en été               |
//|     Fix : en MQL_TESTER on bypass via IsUSSummer()               |
//|                                                                  |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  2 = hiver US (novembre → mars)                                  |
//|  3 = été US (mars → novembre)                                    |
//+------------------------------------------------------------------+
int GetServerOffset(void)
{
    // BACKTEST : TimeGMT() non fiable → calcul algorithmique
    //--------------------------------------------------------
    if (MQLInfoInteger(MQL_TESTER))
    {
        return(IsUSSummer() ? 3 : 2);
    }

    // LIVE : calcul direct heure serveur vs GMT
    //------------------------------------------
    int l_DiffSeconds = (int)(TimeCurrent() - TimeGMT());
    int l_Offset      = (int)MathRound((double)l_DiffSeconds / 3600.0);

    // Clamp : 5ers ne peut être qu'à GMT+2 ou GMT+3
    //------------------------------------------------
    if (l_Offset < 2) return(2);
    if (l_Offset > 3) return(3);

    return(l_Offset);
}

//+------------------------------------------------------------------+
//| GetLastSundayOfMonth                                             |
//| Calcule la datetime du dernier dimanche d'un mois/année donné    |
//| INPUT:                                                           |
//|  i_year  : année (ex: 2025)                                      |
//|  i_month : mois (1-12)                                           |
//| OUTPUT:                                                          |
//|  datetime du dernier dimanche à 00:00:00 UTC                     |
//+------------------------------------------------------------------+
datetime GetLastSundayOfMonth(int i_year, int i_month)
{
    int l_NextMonth = i_month + 1;
    int l_NextYear  = i_year;
    if (l_NextMonth > 12) { l_NextMonth = 1; l_NextYear++; }

    datetime l_FirstNextMonth = StringToTime(IntegerToString(l_NextYear) + "." +
                                             StringFormat("%02d", l_NextMonth) + ".01 00:00");
    datetime l_LastDay = l_FirstNextMonth - 86400;

    MqlDateTime l_Dt;
    TimeToStruct(l_LastDay, l_Dt);
    return(l_LastDay - (datetime)(l_Dt.day_of_week * 86400));
}

//+------------------------------------------------------------------+
//| IsEuropeanSummer                                                 |
//| Détermine si l'Europe est actuellement en heure d'été (CEST)     |
//|                                                                  |
//| Règles EU :                                                      |
//|  - Passage à l'heure d'été  : dernier dimanche de MARS    01hUTC |
//|  - Retour à l'heure d'hiver : dernier dimanche d'OCTOBRE  01hUTC |
//|                                                                  |
//| INPUT:                                                           |
//|  None                                                            |
//| OUTPUT:                                                          |
//|  TRUE  = Europe en heure d'été (CEST = UTC+2)                    |
//|  FALSE = Europe en heure d'hiver (CET = UTC+1)                   |
//+------------------------------------------------------------------+
bool IsEuropeanSummer(void)
{
    datetime    l_NowGMT = TimeGMT();
    MqlDateTime l_Dt;
    TimeToStruct(l_NowGMT, l_Dt);

    int l_Year  = l_Dt.year;
    int l_Month = l_Dt.mon;

    if (l_Month > 3 && l_Month < 10) return(true);
    if (l_Month > 10 || l_Month < 3) return(false);

    if (l_Month == 3)
    {
        datetime l_Switch = GetLastSundayOfMonth(l_Year, 3) + 3600;
        return(l_NowGMT >= l_Switch);
    }

    datetime l_Switch = GetLastSundayOfMonth(l_Year, 10) + 3600;
    return(l_NowGMT < l_Switch);
}

//+------------------------------------------------------------------+
//| GetOprHours                                                      |
//| Retourne les heures de session OPR en heure serveur MT5 (5ers)   |
//| INPUT:                                                           |
//|  i_market      : type de marché (ENUM_MARKET)                    |
//|  o_start_h/m   : heure/minute début bougie OPR (M15)             |
//|  o_session_h/m : heure/minute début de session (prise de pos)    |
//|  o_end_h/m     : heure/minute fin de session                     |
//|  o_close_h/m   : heure/minute clôture forcée                     |
//+------------------------------------------------------------------+
void GetOprHours(const ENUM_MARKET i_market,
                 int &o_start_h,   int &o_start_m,
                 int &o_session_h, int &o_session_m,
                 int &o_end_h,     int &o_end_m,
                 int &o_close_h,   int &o_close_m)
{
    int  l_Offset   = GetServerOffset();
    bool l_EuSummer = IsEuropeanSummer();

    switch(i_market)
    {
        //============================================================
        // eM_US : NYSE/NASDAQ
        // 5ers et NYSE suivent le même DST US → compensation parfaite
        // → Heure MT5 FIXE = 16h30/16h45 toute l'année
        //============================================================
        case eM_US:
            o_start_h   = 16;  o_start_m   = 30;  // Bougie M15 NYSE open
            o_session_h = 16;  o_session_m = 45;  // Prise de position +15min
            o_end_h     = 18;  o_end_m     = 30;  // Fin de session
            o_close_h   = 22;  o_close_m   =  0;  // Clôture forcée
            break;

        //============================================================
        // eM_EU : Session européenne, session PDF = 09h15–11h30 Paris
        //
        // Cas normaux → MT5 = 10h00/10h15
        //   US hiver + EU hiver : 09h00 CET  = 08h00 GMT + 2 = 10h00 ✅
        //   US été   + EU été   : 09h00 CEST = 07h00 GMT + 3 = 10h00 ✅
        //
        // Cas transitoires (~3 semaines/an) → MT5 = 11h00/11h15
        //   US été + EU hiver   : 09h00 CET  = 08h00 GMT + 3 = 11h00 ⚠️
        //   (période B : 2e dim. mars → dernier dim. mars)
        //   (période D : dernier dim. oct. → 1er dim. nov.)
        //============================================================
        case eM_EU:
        {
            bool l_Transitoire = (l_Offset == 3 && !l_EuSummer);
            if (l_Transitoire)
            {
                o_start_h   = 11;  o_start_m   =  0;  // Bougie M15 Xetra open
                o_session_h = 11;  o_session_m = 15;  // Prise de position +15min
                o_end_h     = 13;  o_end_m     = 30;  // Fin de session (11h30 Paris)
                o_close_h   = 20;  o_close_m   =  0;  // Clôture forcée
            }
            else
            {
                o_start_h   = 10;  o_start_m   =  0;  // Bougie M15 Xetra open
                o_session_h = 10;  o_session_m = 15;  // Prise de position +15min
                o_end_h     = 12;  o_end_m     = 30;  // Fin de session (11h30 Paris)
                o_close_h   = 20;  o_close_m   =  0;  // Clôture forcée
            }
            break;
        }

        //============================================================
        // eM_Nikkei : TSE Tokyo = 00h00 UTC fixe (pas de DST Japon)
        // Seul le DST US (5ers) compte :
        //   US été  : offset=3 → MT5 = 03h00
        //   US hiver: offset=2 → MT5 = 02h00
        //============================================================
        case eM_Nikkei:
            o_start_h   = l_Offset;      o_start_m   =  0;  // 03h00 ou 02h00 MT5
            o_session_h = l_Offset;      o_session_m = 15;  // 03h15 ou 02h15 MT5
            o_end_h     = l_Offset + 2;  o_end_m     = 30;  // 05h30 ou 04h30 MT5
            o_close_h   = l_Offset + 3;  o_close_m   =  0;  // Clôture forcée
            break;
    }
}

//+------------------------------------------------------------------+
//| GetSymbolConfig                                                  |
//| Retourne la configuration complète d'un actif                    |
//|                                                                  |
//| Sources :                                                        |
//|  ✅ risk_reward, apply_be, breakeven_r : backtest 20 ans          |
//|  ⚠️  offset_points, buffer_be          : TODO via optimisation   |
//|                                                                  |
//| Conventions excluded_days :                                      |
//|  0=dim, 1=lun, 2=mar, 3=mer, 4=jeu, 5=ven, 6=sam                 |
//|                                                                  |
//| INPUT:                                                           |
//|  i_key : clé de l'actif (ENUM_SYMBOL_KEY)                        |
//| OUTPUT:                                                          |
//|  STRUCT_SYMBOL_CONFIG remplie                                    |
//+------------------------------------------------------------------+
STRUCT_SYMBOL_CONFIG GetSymbolConfig(const ENUM_SYMBOL_KEY i_key)
{
    STRUCT_SYMBOL_CONFIG l_Config;
    ZeroMemory(l_Config);

    switch(i_key)
    {
        //------------------------------------------------------------
        // NASDAQ — NAS100USD
        // ✅ TP=3.5R | BE à 2R | Exclu : avril
        //------------------------------------------------------------
        case eSK_NASDAQ:
            l_Config.market             = eM_US;
            l_Config.risk_reward        = 3.5;
            l_Config.offset_points      = 1.0;        // TODO : optimisation
            l_Config.apply_be           = true;
            l_Config.breakeven_r        = 2.0;
            l_Config.buffer_be          = 2.0;        // TODO : optimisation
            l_Config.nb_excl_months     = 0;
     //     l_Config.excluded_months    = 0;          // Avril l_Config.excluded_months[0] = 4;
            l_Config.nb_excl_days       = 0;
            break;

        //------------------------------------------------------------
        // DOW JONES — US30USD
        // ✅ TP=2R | Pas de BE | Tous les mois
        //------------------------------------------------------------
        case eSK_DOW_JONES:
            l_Config.market             = eM_US;
            l_Config.risk_reward        = 2.0;
            l_Config.offset_points      = 1.0;        // TODO : optimisation
            l_Config.apply_be           = true;
            l_Config.breakeven_r        = 0.0;        // Non applicable
            l_Config.buffer_be          = 0.0;        // Non applicable
            l_Config.nb_excl_months     = 0;
            l_Config.nb_excl_days       = 0;
            break;

        //------------------------------------------------------------
        // OR — XAUUSD
        // ✅ TP=4R | BE à 1R | Exclu : mars, octobre
        //------------------------------------------------------------
        case eSK_GOLD:
            l_Config.market             = eM_US;
            l_Config.risk_reward        = 4.0;
            l_Config.offset_points      = 0.01;       // TODO : optimisation
            l_Config.apply_be           = true;
            l_Config.breakeven_r        = 1.0;
            l_Config.buffer_be          = 2.0;        // TODO : optimisation
            l_Config.nb_excl_months     = 2;    // l_Config.nb_excl_months     = 2;
      //    l_Config.excluded_months    = 0;          // Mars l_Config.excluded_months[0] = 3;
     //     l_Config.excluded_months    = 0;         // Octobre l_Config.excluded_months[1] = 10;
            l_Config.nb_excl_days       = 0;
            break;

        //------------------------------------------------------------
        // PÉTROLE WTI — WTICOUSD
        // ✅ TP=3.5R | BE à 1R | Tous les mois
        //------------------------------------------------------------
        case eSK_OIL:
            l_Config.market             = eM_US;
            l_Config.risk_reward        = 3.5;
            l_Config.offset_points      = 0.01;       // TODO : optimisation
            l_Config.apply_be           = true;
            l_Config.breakeven_r        = 1.0;
            l_Config.buffer_be          = 2.0;        // TODO : optimisation
            l_Config.nb_excl_months     = 0;
            l_Config.nb_excl_days       = 0;
            break;

        //------------------------------------------------------------
        // DOLLAR CANADIEN — USDCAD
        // ✅ TP=3R | Pas de BE | Tous les mois
        //------------------------------------------------------------
        case eSK_USDCAD:
            l_Config.market             = eM_US;
            l_Config.risk_reward        = 3.0;
            l_Config.offset_points      = 0.00001;    // TODO : optimisation
            l_Config.apply_be           = true;
            l_Config.breakeven_r        = 0.0;        // Non applicable
            l_Config.buffer_be          = 0.0;        // Non applicable
            l_Config.nb_excl_months     = 0;
            l_Config.nb_excl_days       = 0;
            break;

        //------------------------------------------------------------
        // BITCOIN — BTCUSD
        // ✅ TP=3.5R | Pas de BE | Tous les mois
        //------------------------------------------------------------
        case eSK_BITCOIN:
            l_Config.market             = eM_US;
            l_Config.risk_reward        = 3.5;
            l_Config.offset_points      = 10.0;       // TODO : optimisation
            l_Config.apply_be           = true;
            l_Config.breakeven_r        = 0.0;        // Non applicable
            l_Config.buffer_be          = 0.0;        // Non applicable
            l_Config.nb_excl_months     = 0;
            l_Config.nb_excl_days       = 0;
            break;

        //------------------------------------------------------------
        // DAX — DE30EUR
        // ✅ TP=5R | BE à 2R | Exclu : vendredi
        // Jours actifs : lundi, mardi, mercredi, jeudi uniquement
        //------------------------------------------------------------
        case eSK_DAX:
            l_Config.market             = eM_EU;
            l_Config.risk_reward        = 5.0;
            l_Config.offset_points      = 1.0;        // TODO : optimisation
            l_Config.apply_be           = true;
            l_Config.breakeven_r        = 2.0;
            l_Config.buffer_be          = 2.0;        // TODO : optimisation
            l_Config.nb_excl_months     = 0;
            l_Config.nb_excl_days       = 0;          // (1)
 //         l_Config.excluded_days      = 0;          // Vendredi (5)
            break;

        //------------------------------------------------------------
        // NIKKEI — JP225USD
        // ✅ TP=4R | BE à 2R | Tous les mois
        //------------------------------------------------------------
        case eSK_NIKKEI:
            l_Config.market             = eM_Nikkei;
            l_Config.risk_reward        = 4.0;
            l_Config.offset_points      = 1.0;        // TODO : optimisation
            l_Config.apply_be           = true;
            l_Config.breakeven_r        = 2.0;
            l_Config.buffer_be          = 2.0;        // TODO : optimisation
            l_Config.nb_excl_months     = 0;
            l_Config.nb_excl_days       = 0;
            break;
        //------------------------------------------------------------
        // EU50 — EuroStoxx 50
        // Même session que DAX → eM_EU
        //------------------------------------------------------------
        case eSK_EU50:
            l_Config.market             = eM_EU;
            l_Config.risk_reward        = 1.5;        // K_TP_Override prime
            l_Config.offset_points      = 1.0;        // TODO : optimisation
            l_Config.apply_be           = true;
            l_Config.breakeven_r        = 1.0;        // K_BE_Override prime
            l_Config.buffer_be          = 2.0;        // TODO : optimisation
            l_Config.nb_excl_months     = 0;
            l_Config.nb_excl_days       = 0;
     //     l_Config.excluded_days      = 0;          // Vendredi l_Config.excluded_days[0]   = 5;
            break;

        //------------------------------------------------------------
        // SP500 — S&P 500
        // Même session que NAS100 → eM_US
        //------------------------------------------------------------
        case eSK_SPX:
            l_Config.market             = eM_US;
            l_Config.risk_reward        = 1.5;        // K_TP_Override prime
            l_Config.offset_points      = 1.0;        // TODO : optimisation
            l_Config.apply_be           = true;
            l_Config.breakeven_r        = 1.0;        // K_BE_Override prime
            l_Config.buffer_be          = 2.0;        // TODO : optimisation
            l_Config.nb_excl_months     = 0;
            l_Config.nb_excl_days       = 0;
            break;
    }

    return(l_Config);
}