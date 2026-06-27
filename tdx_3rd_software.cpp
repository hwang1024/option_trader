// tdx_3rd_software.h :
//
#include	"stdafx.h"
#include    <windows.h>
#include    "tdx_3rd_software.h"


menu_position_T tdx_menu[20]=
{
	 {40,1025}			/* 0	信用										*/
	,{60,777}           /* 1	担保品										*/
    ,{60,858}           /* 2	融资										*/
    ,{150,800}          /* 3	信用买入右面空白区域						*/
	,{80,800}           /* 4	信用买入									*/
	,{80,820}           /* 5	信用卖出									*/
	,{1000,960}         /* 6	股票持仓空白区域							*/
	,{262,815}          /* 7	510900, 5 左上角顶点像素点儿坐标(6列*8行)	*/
	,{632,821}          /* 8	持仓股票第一行第一个数字左上角顶点儿坐标	*/
	,{442,887}          /* 9	买一价格起始坐标，按1234.567 最大八位扫描，1开始位坐标		*/
	,{239,815}          /* a	买卖（红蓝）标志判断当前是否匹配，防止买卖操作反向，证券代码的码字：石头旁，一横的角坐标往下一个单位（y轴-1，x-0, 6*8)				*/
	,{467,894}          /* b    买一价格小数点位置 .      */
};

void locate_account_XY              (void)          {   SetCursorPos(tdx_menu[0].x, tdx_menu[0].y);     }                   /* 交易页面，选择信用账户				*/
void locate_trade_menu              (void)          {   SetCursorPos(tdx_menu[1].x, tdx_menu[1].y);     }                   /* 担保品，点击后展开信用买入/卖出界面	*/
void locate_rongzi_menu             (void)          {   SetCursorPos(tdx_menu[2].x, tdx_menu[2].y);     }
void locate_trade_blank_area        (void)          {   SetCursorPos(tdx_menu[3].x, tdx_menu[3].y);     }
void locate_trade_sell              (int sell )     {   SetCursorPos( (sell == 0) ? tdx_menu[4].x:tdx_menu[5].x,
                                                                     (sell == 0) ? tdx_menu[4].y:tdx_menu[5].y );   }      /* 定位至信用卖出/买入					*/
void locate_stock_blank_area        (void)          {   SetCursorPos(tdx_menu[6].x, tdx_menu[6].y);     }
void locate_stock_1stRow            (void)          {   SetCursorPos(tdx_menu[8].x, tdx_menu[8].y);     }

LONG get_x_coordinate_stockcode     (void)          {   return ( (LONG)tdx_menu[7].x );         }
LONG get_y_coordinate_stockcode     (void)          {   return ( (LONG)tdx_menu[7].y );         }
LONG get_x_coordinate_buyprice      (void)          {   return ( (LONG)tdx_menu[7].x );         }
LONG get_y_coordinate_buyprice      (void)          {   return ( (LONG)tdx_menu[7].y+39);       }
LONG get_x_coordinate_quantityleft  (void)          {   return ( (LONG)tdx_menu[7].x-2 );       }
LONG get_y_coordinate_quantityleft  (void)          {   return ( (LONG)tdx_menu[7].y+59 );      }
LONG get_x_coordinate_buyquantity   (void)          {   return ( (LONG)tdx_menu[7].x );         }
LONG get_y_coordinate_buyquantity   (void)          {   return ( (LONG)tdx_menu[7].y+80 );      }

LONG get_x_coordinate_stock_share   (void)          {   return ( (LONG)tdx_menu[8].x );         }
LONG get_y_coordinate_stock_share   (void)          {   return ( (LONG)tdx_menu[8].y );         }
LONG get_x_coordinate_buyprice1     (void)          {   return ( (LONG)tdx_menu[9].x );         }
LONG get_y_coordinate_buyprice1     (void)          {   return ( (LONG)tdx_menu[9].y );         }
LONG get_x_coordinate_stone         (void)          {   return ( (LONG)tdx_menu[10].x );        }
LONG get_y_coordinate_stone         (void)          {   return ( (LONG)tdx_menu[10].y );        }
LONG get_x_coordinate_buyprice1dot  (void)          {   return ( (LONG)tdx_menu[9].x + 4*6+1 ); }
LONG get_y_coordinate_buyprice1dot  (void)          {   return ( (LONG)tdx_menu[9].y + 8-1);    }
