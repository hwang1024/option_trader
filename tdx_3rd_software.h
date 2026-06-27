#if !defined(TDX_3RD_SOFTWARE_H)
#define TDX_3RD_SOFTWARE_H


#define TDX_IS_AVAILABLE    (0)                             // tdx dll is available
#define POSITION_ADJ_EN     (1)                             // adjust the position enable
#define ORDER_FILE_SZ_KB    8
#define ZYGJ_XY_ACCOUNT     1                               // 中银国际信用帐户外挂


// start position of stock number
#if (ZYGJ_XY_ACCOUNT == 1)
    // stock number to sell or buy
    #define RECT_TOP_STKNUM     tdx_menu[7].y
    #define RECT_LFT_STKNUM     tdx_menu[7].x

    // price
    #define RECT_TOP_PRICE      (RECT_TOP_STKNUM+39)
    #define RECT_LFT_PRICE      (RECT_LFT_STKNUM)

    // quantity be able to sell or buy
    #define RECT_TOP_QUANT0     (RECT_TOP_STKNUM+59)
    #define RECT_LFT_QUANT0     (RECT_LFT_STKNUM-2)             /* -2 is necessary, able to buy or sell */

    // quantity to sell or buy
    #define RECT_TOP_QUANT      (RECT_TOP_STKNUM+80)
    #define RECT_LFT_QUANT      (RECT_LFT_STKNUM)

    // position of sell2-3 price area
    #define RECT_TOP_BSLST      (RECT_TOP_PRICE-30)
    #define RECT_LFT_BSLST      (RECT_LFT_STKNUM+205)           /* dot . */

    // buy/sell indicator
    #define RECT_TOP_BUYSEL     (RECT_TOP_STKNUM)               /* 码的石头旁低一 */
    #define RECT_LFT_BUYSEL     (RECT_LFT_STKNUM-23)

    // click at blank area to make sure previous menu is open
    #define open_menu_1_2()     do{                                             \
        locate_trade_menu();                                                    \
        mouse_event (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );   \
        Sleep(100);                                                             \
        locate_trade_blank_area();                                              \
        mouse_event(MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );    \
        Sleep(100);                                                             \
        locate_rongzi_menu();                                                   \
        mouse_event (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );   \
        Sleep(100);                                                             \
        locate_trade_blank_area();                                              \
        mouse_event(MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );    \
        Sleep(100);                                                             \
        }while(0)
#else
#define RECT_TOP_STKNUM     (stk_num_p.y)                   /*781*///top of the number, just same high as the number
#define RECT_LFT_STKNUM     (stk_num_p.x)                   //290 for new version, start column / none-blank column
// start position of price
#define RECT_TOP_PRICE      (RECT_TOP_STKNUM+39)            //+39 =820
#define RECT_LFT_PRICE      (RECT_LFT_STKNUM)
// start position of quantity to sell or buy
#define RECT_TOP_QUANT0     (RECT_TOP_STKNUM+58)
#define RECT_LFT_QUANT0     (RECT_LFT_STKNUM-2)             // -2 is necessary, able to buy or sell
// start position of quantity
#define RECT_TOP_QUANT      (RECT_TOP_STKNUM+78)            // 859
#define RECT_LFT_QUANT      (RECT_LFT_STKNUM)
// position of sell2-3 price area
#define RECT_TOP_BSLST      (RECT_TOP_PRICE+4)              /*824*/ // sell 3 high with dot
#define RECT_LFT_BSLST      (RECT_LFT_STKNUM+181)           /*471*/ //dot .

// position of buy/sell flag
#define RECT_TOP_BUYSEL     (RECT_TOP_STKNUM)
#define RECT_LFT_BUYSEL     (RECT_LFT_STKNUM-23)
#endif



typedef struct
{
    int x;
    int y;
}menu_position_T;

extern menu_position_T tdx_menu[20];

void locate_account_XY              (void);
void locate_trade_menu              (void);
void locate_rongzi_menu             (void);
void locate_trade_blank_area        (void);
void locate_trade_sell              (int sell );
void locate_stock_blank_area        (void);
void locate_stock_1stRow            (void);

LONG get_x_coordinate_stockcode     (void);
LONG get_y_coordinate_stockcode     (void);
LONG get_x_coordinate_buyprice      (void);
LONG get_y_coordinate_buyprice      (void);
LONG get_x_coordinate_quantityleft  (void);
LONG get_y_coordinate_quantityleft  (void);
LONG get_x_coordinate_buyquantity   (void);
LONG get_y_coordinate_buyquantity   (void);

LONG get_x_coordinate_stock_share   (void);
LONG get_y_coordinate_stock_share   (void);
LONG get_x_coordinate_buyprice1     (void);
LONG get_y_coordinate_buyprice1     (void);
LONG get_x_coordinate_stone         (void);
LONG get_y_coordinate_stone         (void);
LONG get_x_coordinate_buyprice1dot  (void);
LONG get_y_coordinate_buyprice1dot  (void);

#endif // !defined(TDX_3RD_SOFTWARE_H)
