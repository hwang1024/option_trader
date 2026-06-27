// tdx_trade.cpp : Defines the entry point for the console application.
//
#include	"stdafx.h"
#include	<iostream>
#include	<afxinet.h>
#include	"wingdi.h"
#include	<process.h>
#include	<windows.h>
#include	<stdio.h>
//#include	"sapi.h"										// 导入语音头文件
//#include	"sphelper.h"									// 导入语音识别头文件
//#include	"math.h"

#include    "tdx_3rd_software.h"

//#pragma comment(lib,"sapi.lib")
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"gdi32.lib")

using namespace	std;

#ifndef _WINDEF_
typedef unsigned long       DWORD;
#endif

// (SAFETY_PASS_CODE1*2+SAFETY_PASS_CODE2+ ...SAFETY_PASS_CODE6)
#define	ORDER_MASK_CODE		0xA55A0000
#define	SAFETY_PASS_CODE	(0xA5A55A5A)
#define	SAFETY_PASS_CODE0	(0xA5000000)
#define	SAFETY_PASS_CODE1	(0xA5000000>>1)
#define	SAFETY_PASS_CODE2	(0x00A50000)
#define	SAFETY_PASS_CODE3	(0x00005000)
#define	SAFETY_PASS_CODE4	(0x00000A00)
#define	SAFETY_PASS_CODE5	(0x00000050)
#define	SAFETY_PASS_CODE6	(0x0000000A)

#define	STK_NAME_CH			strStockObject[1]				/* name in Chinese */
#define	Price_Now			strStockObject[3]
#define	Price_Sell1			strStockObject[19]
#define	Price_Buy1			strStockObject[9]
#define	NUM_Hedge_Buf		10
#define	F_Threshold_Val		(0.0024f)						/* not mul by 100    */
#define	F_Threshold_Pulse	(0.4f)							/* multiplied by 100 */
#define	F_Sell				1
#define	F_Buy				0
#define	F_BS_unknown		0xF0							/* unknow value */
#define RGB555_MASK_RED		0x7C00
#define RGB555_MASK_GREEN	0x03E0
#define RGB555_MASK_BLUE	0x001F
#define FLAG_MANUAL_ORDER	0xA5A55A5A




typedef struct
{
	unsigned short	code;
	unsigned char	len0;
	unsigned char	len1;

}id_code_T;

typedef struct
{
	char	IP				[20];
	short	Port;
	char	Version			[20];
	short	YybID;
	char	AccountNo		[20];
	char	TradeAccount	[20];
	char	JyPassword		[20];
	char	TxPassword		[20];

}account_data_T;

typedef struct
{
	char		strategyNo	[16];
	char		stkCode		[16];
	int			sell_b;										// sell of stock B: 1
	int			net_buy_cnt;								// net buy count all the time
	BYTE		max_to_buy_cnt[2];							// buyable count today
	BYTE		max_to_sel_cnt[2];							// sellable count today
	int			trade_cnt_dir;								// trade count with same direction (start from 1)
	SYSTEMTIME	st;											// 最近一次成交时间: hh+mm
	unsigned int checksum;									// checksum by adding all the bytes up
	DWORD		price_manualA;								// 手动下单 A价格
	DWORD		price_manualB;								// 手动下单 B价格
	DWORD		flag_manualAB;								// 手动下单 标志 (0xA5A55A5A) FLAG_MANUAL_ORDER

}stkHedge_record_T;

typedef struct
{
	char		stkCode		[16];							// stock code, not used now
	DWORD		hilow_15F	[2];							// HI + low
	DWORD		priceNow;									// current price
	float		f_position;									// position, hi-low, and price now,, how much high upon low value in % (hi-low)
	float		up_15F;										// price up % in 15 minutes
	float		up_5F;										// price up % in 5 minutes
	float		up_3F;										// price up % in 3 minutes
	float		up_1F;										// price up % in 1 minutes
	float		up_15s_3;									// price up % in 15 second
	float		up_15s_2;									// price up % in 15 second
	float		up_15s_1;									// price up % in 15 second  (latest one)
	DWORD		priceStopGrid;								// set stop price for grid trade (stop price to sell or to buy)

	int			reserved[4];								// reserved for further usage

}stkMovingStatus_T;

typedef struct
{
	char		softwareVer[10];
	int			user_changed;								// 系统默认设置 (未更改过)
	int			font;										// 字体大小: 标准，大，超大( 1-2-3)
	COORD		disp_sz;									// 屏幕像素大小
	COORD		trWd;										// 交易窗口 左上角坐标
	COORD		buysell;									// 股票买卖标记栏 左上角坐标
	POINT		stkcode;									// 股票代码栏 左上角坐标
	COORD		price;										// 股票价格栏 左上角坐标
	COORD		quantity;									// 股票数量栏 左上角坐标
	int			setting_grid;								// grid trade enable
	int			setting_hedge;								// hedge trade enable
	int			setting_preOder;							// pre Order function enable
	int			setting_chkOder1;							// check trade window => to confirm an order
	int			setting_chkOder2;							// check stock code/price/quantity/B&S enable
	int			test_an_order;								// enable to send an order for testing purpose ( also under some other conditions )
	char		hedge_no_wait;								// setting on hedge trade without any delay or drawback
	char		hedge_optimze_step_sz;						// setting on hedge trade with small step size, default: none
	char		hedge_optimze_quantity;						// setting on hedge trade with quantity optimization
	char		WeChatCommEnable;							// send message to WeChat
	char		timer_wechat;								// by miniute
	char		reserved1[95];								// 保留 1
	unsigned int checksum;
	SYSTEMTIME	st;											// 最近设置时间记录
	char		reserved2[100];								// 保留 2

}sysConfig_T;

typedef struct
{
	char		stkcode[10];								// stock digital number
	int			quantity_left;								// quantity in totall
	int			quantity_usable;							// quantity can sell
	float		price_base;									// 当前持仓成本价
	int			f_sell_buy;									// flag of sell or buy last time
	int			net_buy_cnt;								// net buy counter in total
	int			quantity_buy;								// quantity buy last time
	int			quantity_sell;								// quantity sell last time
	float		price_b;									// buy price last time
	float		price_s;									// sell price last time
	SYSTEMTIME	st;											// timestamp of last trade
	unsigned int checksum;									// checksum for verification
	char		reserved1[40];								// 保留

}stockPackage_T;


stockPackage_T		stock_storage[20];						// 股票持仓数据
int					hedge_display_buffer[11];
int					hedge_display_No=0;
int					hedge_display_index=0;
int					hedge_display_tmr1=0;
int					trade_refresh_tmr=0;
char 				safetyArea1[1024];						// safety area use
// mirror of order.bin file, (syschrized on upload, save, clear...)
char				stkOrder_data_arry1[20][80];
char 				safetyArea2[1024];						// safety area use
stkHedge_record_T	stkHedge_record1[NUM_Hedge_Buf];
sysConfig_T			gSysConfig;								// 系统设置配置参数
HWND				ghWnd				=0;					// 第三方委托下单程序句柄
WORD				trade_count			=0;
id_code_T			idcode;
unsigned char		code_decode5[10];
unsigned char		code_decode;
WORD				f_test_mode			=0;					// test mode enable
char				test_param[20];							// param of test mode
WORD				cnt_dn_trm_hedge	=0;					//
WORD				cnt_dn_trm_WeChat	=600;				// 10 mins , communication timer
WORD				timestamp_delay_sec	=30;				// 任意两个下单最小间隔时间, 15/30秒, 1分钟, 2分钟, 5分钟
DWORD				timer1_count_down	=0;					// count down timer 1, 1->0 trigger an action
DWORD				tmrVoice_count_down	=0;					// count down timer voice, 1->0 trigger an action
DWORD				F_isXML				=0;
DWORD				f_exit_programm		=0;					// 订单自动运行使能开关
HANDLE				hMutex				=NULL;				// 互斥量
HANDLE				ghConsoleOut		=NULL;
HANDLE				ghConsoleOutBuf		=NULL;
WORD				f_keyDn				=0;					// 回车按键按下标志
unsigned char		f_update_screen		=1;					// 显示更新请求
int					f_trade_inprogress	=0;					// 交易时间段标志位
WORD				index_order			=0;					// 当前订单数量
DWORD				f_order_enable		=0;					// 订单自动运行使能开关
DWORD				f_safety_mode		=0;					// safety mode activate word
account_data_T		account_data;							// 用户信息
int					gClientID			=-1;				// 交易返回客户句柄
char				gddm				[2][11];			// 沪深股东代码 + \n
char 				safetyArea3[1024];						// safety area use
															//"0: 编号,1:代码, 2:委托量, 3:基础价, 4:差价, 5:/6:价上下限, 7:策略号, 8: 上次成交价, 9: checksum \0"
char				stkOrder_data_arry	[20][80];			// 字符串数组，存放订单
char 				safetyArea4[1024];						// safety area use
															// 0: 股票名称,1:今开盘, 2: 昨收盘, 3: 当前价, 4: 今最高, 5: 今最低, 6: 卖一价, 7: 卖一量, 8: 买一价, 9:买一量 10:股票代码
char				stkPrice_data_arry	[21][150];			// 字符串数组，存放当前股票价格信息
char 				safetyArea5[1024];						// safety area use
stkHedge_record_T	stkHedge_record2[NUM_Hedge_Buf];
char				Result				[1024*1024];		// 存放交易结果
char				Result_new			[1024*1024];		// 交易结果, 保留
char				buf_filedirectory	[1024*2];			// 存放文件路径字符串, 可以用作临时变量
char				serial_NoHDisk		[64];				// 存放硬盘序列号
char				gTempStr			[512];				// 全局临时变量
WCHAR				wsz					[512];				// 全局临时变量
char				voiceStr			[512];				// 全局临时变量
char 				safetyArea6[1024];						// safety area use
stkHedge_record_T	stkHedge_record		[NUM_Hedge_Buf];	// record for stock hedge trade
char 				safetyArea7[1024];						// safety area use
DWORD				stkPrice_raw_x1000	[22][20*15];		// 5*60*15, 1 data acqusitions in 3 seconds within ~15 minutes.
DWORD				stkPrice_data_15s	[22][4*15];			// 15 second for 1 data
DWORD				stkPrice_data_60s	[22][1*15];			// 60 second for 1 data
DWORD				stkPrice_data_5F	[22][15/5];			// 5 minutes for 1 data
WORD				stkPrice_raw_cnt	=0;					// counter of stkPrice_raw_x1000
WORD				stkPrice_15s_cnt	=0;
WORD				stkPrice_60s_cnt	=0;
WORD				stkPrice_5F_cnt		=0;
float				stkPrice_up_spd_x15s[22][4*15];			// rise up speed, 		% up in 15 seconds
float				stkPrice_up_acc_x15s[22][4*15];			// rise up acceleration % up in 15 seconds.
float				stkPrice_up_spd_x1F	[22][15];			// rise up speed 		% up in 1 minute
float				stkPrice_up_acc_x1F	[22][15];			// rise up acceleration % up in 1 minute
float				stkPrice_up_spd_x5F	[22][3];			// rise up speed 		% up in 15 minute
stkMovingStatus_T	stkMovingStatus		[22];				// status calc from 15 min data.
int					stkMovingState		[22];				// state machine for hedge trade
float				stkHedge_priceDelta	[20];				// price diff in %
int					stkHedge_tmrDn		[20];				// count down timer
int					stkHedge_80threstmrDn[20];				// 80% threshold value count down timer
int					f_price_raw_updated	=0;					// flag on stkPrice_raw_x1000 data update.
SYSTEMTIME			timestamp_trade;
SYSTEMTIME			timestamp_data_aqusition;
															// storage of serial number of hard-disk.
const char			HDisk_Number		[][30]	={"6VEYECAX","WD-WX41A1001642","W3N1AQQV","FF730776050800028870","CVKI317300ZZ080AGN"};
WORD				gbitval[21][16];
WORD				g_tmrPreOrder=0;
DWORD				g_tst_version_tmrDn=0;
char 				safetyArea8[1024*2];					// safety area use
// mirror of order.bin file, (syschrized on upload, save, clear...)
char				stkOrder_data_arry2[20][80];
char				errlist[100][64];						// err log list
int					errCnt=0;
POINT				stk_num_p;
extern char 		safetyArea9[1024];						// safety area use, at end of the file



#define	OO	0x7fff
#define	XX	0x0000
const WORD number_0_Bm[6*8]=
{
	OO,XX,XX,XX,OO,OO,
	XX,OO,OO,OO,XX,OO,
	XX,OO,OO,OO,XX,OO,
	XX,OO,OO,OO,XX,OO,
	XX,OO,OO,OO,XX,OO,
	XX,OO,OO,OO,XX,OO,
	XX,OO,OO,OO,XX,OO,
	OO,XX,XX,XX,OO,OO
};
const WORD number_1_Bm[6*8]=
{
	OO,XX,XX,XX,OO,OO,
	OO,OO,XX,OO,OO,OO,
	OO,OO,XX,OO,OO,OO,
	OO,OO,XX,OO,OO,OO,
	OO,OO,XX,OO,OO,OO,
	OO,OO,XX,OO,OO,OO,
	OO,XX,XX,OO,OO,OO,
	OO,OO,XX,OO,OO,OO
};
const WORD number_2_Bm[6*8]=
{
	XX,XX,XX,XX,XX,OO,
	XX,OO,OO,OO,OO,OO,
	OO,XX,OO,OO,OO,OO,
	OO,OO,XX,OO,OO,OO,
	OO,OO,OO,XX,OO,OO,
	XX,OO,OO,OO,XX,OO,
	XX,OO,OO,OO,XX,OO,
	OO,XX,XX,XX,OO,OO
};

const WORD number_3_Bm[6*8]=
{
	OO,XX,XX,XX,OO,OO,
	XX,OO,OO,OO,XX,OO,
	OO,OO,OO,OO,XX,OO,
	OO,OO,OO,OO,XX,OO,
	OO,OO,XX,XX,OO,OO,
	OO,OO,OO,OO,XX,OO,
	XX,OO,OO,OO,XX,OO,
	OO,XX,XX,XX,OO,OO
};
const WORD number_4_Bm[6*8]=
{
	OO,OO,XX,XX,XX,OO,
	OO,OO,OO,XX,OO,OO,
	XX,XX,XX,XX,XX,OO,
	XX,OO,OO,XX,OO,OO,
	OO,XX,OO,XX,OO,OO,
	OO,OO,XX,XX,OO,OO,
	OO,OO,XX,XX,OO,OO,
	OO,OO,OO,XX,OO,OO
};
const WORD number_5_Bm[6*8]=
{
	OO,XX,XX,XX,OO,OO,
	XX,OO,OO,OO,XX,OO,
	OO,OO,OO,OO,XX,OO,
	XX,OO,OO,OO,XX,OO,
	XX,XX,XX,XX,OO,OO,
	XX,OO,OO,OO,OO,OO,
	XX,OO,OO,OO,OO,OO,
	XX,XX,XX,XX,XX,OO
};
const WORD number_6_Bm[6*8]=
{
	OO,XX,XX,XX,OO,OO,
	XX,OO,OO,OO,XX,OO,
	XX,OO,OO,OO,XX,OO,
	XX,XX,OO,OO,XX,OO,
	XX,OO,XX,XX,OO,OO,
	XX,OO,OO,OO,OO,OO,
	OO,XX,OO,OO,XX,OO,
	OO,OO,XX,XX,OO,OO
};
const WORD number_7_Bm[6*8]=
{
	OO,OO,XX,OO,OO,OO,
	OO,OO,XX,OO,OO,OO,
	OO,OO,XX,OO,OO,OO,
	OO,OO,XX,OO,OO,OO,
	OO,OO,OO,XX,OO,OO,
	OO,OO,OO,XX,OO,OO,
	OO,OO,OO,OO,XX,OO,
	OO,XX,XX,XX,XX,OO
};
const WORD number_8_Bm[6*8]=
{
	OO,XX,XX,XX,OO,OO,
	XX,OO,OO,OO,XX,OO,
	XX,OO,OO,OO,XX,OO,
	XX,OO,OO,OO,XX,OO,
	OO,XX,XX,XX,OO,OO,
	XX,OO,OO,OO,XX,OO,
	XX,OO,OO,OO,XX,OO,
	OO,XX,XX,XX,OO,OO
};
const WORD number_9_Bm[6*8]=
{
	OO,XX,XX,OO,OO,OO,
	XX,OO,OO,XX,OO,OO,
	OO,OO,OO,OO,XX,OO,
	OO,XX,XX,OO,XX,OO,
	XX,OO,OO,XX,XX,OO,
	XX,OO,OO,OO,XX,OO,
	XX,OO,OO,OO,XX,OO,
	OO,XX,XX,XX,OO,OO
};
const WORD number_dot_Bm[6*8]=
{
	OO,XX,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO
};
const WORD number_minus_Bm[6*8]=
{
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	XX,XX,XX,XX,XX,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO
};
const WORD number_blank_Bm[6*8]=
{
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO,
	OO,OO,OO,OO,OO,OO
};
#define		N_numberS	13
const WORD * const	ptr_num[N_numberS]={number_0_Bm,number_1_Bm,number_2_Bm,number_3_Bm,number_4_Bm,number_5_Bm,number_6_Bm,number_7_Bm,number_8_Bm,number_9_Bm,number_dot_Bm,number_minus_Bm,number_blank_Bm};
const char			softwareVersion[]="Ver2.00, Copyright(c) by fy123";


//开发文档
//
// 1.交易API均是Trade.dll文件的导出函数，包括以下函数：
//基本版的9个函数：
// void  OpenTdx();//打开通达信
// void  CloseTdx();//关闭通达信
//  int  Logon(char* IP, short Port, char* Version, short YybID, char* AccountNo,char* TradeAccount, char* JyPassword,   char* TxPassword, char* ErrInfo);//登录帐号
// void  Logoff(int ClientID);//注销
// void  QueryData(int ClientID, int Category, char* Result, char* ErrInfo);//查询各类交易数据
// void  SendOrder(int ClientID, int Category ,int PriceType,  char* Gddm,  char* Zqdm , float Price, int Quantity,  char* Result, char* ErrInfo);//下单
// void  CancelOrder(int ClientID, char* ExchangeID, char* hth, char* Result, char* ErrInfo);//撤单
// void  GetQuote(int ClientID, char* Zqdm, char* Result, char* ErrInfo);//获取五档报价
// void  Repay(int ClientID, char* Amount, char* Result, char* ErrInfo);//融资融券账户直接还款


//普通批量版新增的5个函数：(有些券商对批量操作进行了限速，最大批量操作数目请咨询券商)
// void  QueryHistoryData(int ClientID, int Category, char* StartDate, char* EndDate, char* Result, char* ErrInfo);//查询各类历史数据
// void  QueryDatas(int ClientID, int Category[], int Count, char* Result[], char* ErrInfo[]);//单账户批量查询各类交易数据
// void  SendOrders(int ClientID, int Category[] , int PriceType[], char* Gddm[],  char* Zqdm[] , float Price[], int Quantity[],  int Count, char* Result[], char* ErrInfo[]);//单账户批量下单
// void  CancelOrders(int ClientID, char* ExchangeID[], char* hth[], int Count, char* Result[], char* ErrInfo[]);//单账户批量撤单
// void  GetQuotes(int ClientID, char* Zqdm[], int Count, char* Result[], char* ErrInfo[]);//单账户批量获取五档报价


///交易接口执行后，如果失败，则字符串ErrInfo保存了出错信息中文说明；
///如果成功，则字符串Result保存了结果数据,形式为表格数据，行数据之间通过\n字符分割，列数据之间通过\t分隔。
///Result是\n，\t分隔的中文字符串，比如查询股东代码时返回的结果字符串就是

///"股东代码\t股东名称\t帐号类别\t保留信息\n
///0000064567\t\t0\t\nA000064567\t\t1\t\n
///2000064567\t\t2\t\nB000064567\t\t3\t"

///查得此数据之后，通过分割字符串， 可以恢复为几行几列的表格形式的数据


// 2.API使用流程为: 应用程序先调用OpenTdx打开通达信实例，一个实例下可以同时登录多个交易账户，每个交易账户称之为ClientID.
//通过调用Logon获得ClientID，然后可以调用其他API函数向各个ClientID进行查询或下单; 应用程序退出时应调用Logoff注销ClientID, 最后调用CloseTdx关闭通达信实例.
//OpenTdx和CloseTdx在整个应用程序中只能被调用一次.API带有断线自动重连功能，应用程序只需根据API函数返回的出错信息进行适当错误处理即可。


//3. 各个函数功能说明

/// <summary>
/// 打开通达信实例
/// </summary>
///void   OpenTdx();
typedef void(__stdcall* OpenTdxDelegate)();


/// <summary>
/// 关闭通达信实例
/// </summary>
///void   CloseTdx();
typedef void(__stdcall* CloseTdxDelegate)();


/// <summary>
/// 交易账户登录
/// </summary>
/// <param name="IP">券商交易服务器IP</param>
/// <param name="Port">券商交易服务器端口</param>
/// <param name="Version">设置通达信客户端的版本号</param>
/// <param name="YybID">营业部代码，请到网址 http://www.chaoguwaigua.com/downloads/qszl.htm 查询</param>
/// <param name="AccountNo">完整的登录账号，券商一般使用资金帐户或客户号</param>
/// <param name="TradeAccount">交易账号，一般与登录帐号相同. 请登录券商通达信软件，查询股东列表，股东列表内的资金帐号就是交易帐号, 具体查询方法请见网站“热点问答”栏目</param>
/// <param name="JyPassword">交易密码</param>
/// <param name="TxPassword">通讯密码</param>
/// <param name="ErrInfo">此API执行返回后，如果出错，保存了错误信息说明。一般要分配256字节的空间。没出错时为空字符串。</param>
/// <returns>客户端ID，失败时返回-1</returns>
///  int  Logon(char* IP, short Port, char* Version,short YybID,  char* AccountNo,char* TradeAccount, char* JyPassword,   char* TxPassword, char* ErrInfo);
typedef int(__stdcall* LogonDelegate)( char* IP, short Port, char* Version,short YybID,  char* AccountNo, char* TradeAccount, char* JyPassword, char* TxPassword, char* ErrInfo);

/// <summary>
/// 交易账户注销
/// </summary>
/// <param name="ClientID">客户端ID</param>
/// void  Logoff(int ClientID);
typedef void(__stdcall* LogoffDelegate)(int ClientID);

/// <summary>
/// 查询各种交易数据
/// </summary>
/// <param name="ClientID">客户端ID</param>
/// <param name="Category">表示查询信息的种类，0资金  1股份   2当日委托  3当日成交     4可撤单   5股东代码  6融资余额   7融券余额  8可融证券</param>
/// <param name="Result">此API执行返回后，Result内保存了返回的查询数据, 形式为表格数据，行数据之间通过\n字符分割，列数据之间通过\t分隔。一般要分配1024*1024字节的空间。出错时为空字符串。</param>
/// <param name="ErrInfo">同Logon函数的ErrInfo说明</param>
/// void  QueryData(int ClientID, int Category, char* Result, char* ErrInfo);
typedef void(__stdcall* QueryDataDelegate)(int ClientID, int Category, char* Result, char* ErrInfo);


/// <summary>
/// 属于普通批量版功能,查询各种历史数据
/// </summary>
/// <param name="ClientID">客户端ID</param>
/// <param name="Category">表示查询信息的种类，0历史委托  1历史成交   2交割单</param>
/// <param name="StartDate">表示开始日期，格式为yyyyMMdd,比如2014年3月1日为  20140301
/// <param name="EndDate">表示结束日期，格式为yyyyMMdd,比如2014年3月1日为  20140301
/// <param name="Result">同上</param>
/// <param name="ErrInfo">同上</param>
/// void  QueryHistoryData(int ClientID, int Category, char* StartDate, char* EndDate, char* Result, char* ErrInfo);
typedef void(__stdcall* QueryHistoryDataDelegate)(int ClientID, int Category, char* StartDate, char* EndDate, char* Result, char* ErrInfo);

/// <summary>
/// 属于普通批量版功能,批量查询各种交易数据,用数组传入每个委托的参数，数组第i个元素表示第i个查询的相应参数
/// </summary>
/// <param name="ClientID">客户端ID</param>
/// <param name="Category">信息的种类的数组, 第i个元素表示第i个查询的信息种类，0资金  1股份   2当日委托  3当日成交     4可撤单   5股东代码  6融资余额   7融券余额  8可融证券</param>
/// <param name="Count">查询的个数，即数组的长度</param>
/// <param name="Result">返回数据的数组, 第i个元素表示第i个委托的返回信息. 此API执行返回后，Result[i]含义同上。</param>
/// <param name="ErrInfo">错误信息的数组，第i个元素表示第i个委托的错误信息. 此API执行返回后，ErrInfo[i]含义同上。</param>
/// void  QueryDatas(int ClientID, int Category[], int Count, char* Result[], char* ErrInfo[]);
typedef void(__stdcall* QueryDatasDelegate)(int ClientID, int Category[], int Count, char* Result[], char* ErrInfo[]);


/// <summary>
/// 下委托交易证券
/// </summary>
/// <param name="ClientID">客户端ID</param>
/// <param name="Category">表示委托的种类，0买入 1卖出  2融资买入  3融券卖出   4买券还券   5卖券还款  6现券还券</param>
/// <param name="PriceType">表示报价方式 0上海限价委托 深圳限价委托 1(市价委托)深圳对方最优价格  2(市价委托)深圳本方最优价格  3(市价委托)深圳即时成交剩余撤销  4(市价委托)上海五档即成剩撤 深圳五档即成剩撤 5(市价委托)深圳全额成交或撤销 6(市价委托)上海五档即成转限价
/// <param name="Gddm">股东代码, 交易上海股票填上海的股东代码；交易深圳的股票填入深圳的股东代码</param>
/// <param name="Zqdm">证券代码</param>
/// <param name="Price">委托价格</param>
/// <param name="Quantity">委托数量</param>
/// <param name="Result">同上,其中含有委托编号数据</param>
/// <param name="ErrInfo">同上</param>
/// void  SendOrder(int ClientID, int Category ,int PriceType,  char* Gddm,  char* Zqdm , float Price, int Quantity,  char* Result, char* ErrInfo);
typedef void(__stdcall* SendOrderDelegate)(int ClientID, int Category, int PriceType, char* Gddm, char* Zqdm, float Price, int Quantity, char* Result, char* ErrInfo);


/// <summary>
/// 属于普通批量版功能,批量下委托交易证券，用数组传入每个委托的参数，数组第i个元素表示第i个委托的相应参数
/// </summary>
/// <param name="ClientID">客户端ID</param>
/// <param name="Category">委托种类的数组，第i个元素表示第i个委托的种类，0买入 1卖出  2融资买入  3融券卖出   4买券还券   5卖券还款  6现券还券</param>
/// <param name="PriceType">表示报价方式的数组,  第i个元素表示第i个委托的报价方式, 0上海限价委托 深圳限价委托 1(市价委托)深圳对方最优价格  2(市价委托)深圳本方最优价格  3(市价委托)深圳即时成交剩余撤销  4(市价委托)上海五档即成剩撤 深圳五档即成剩撤 5(市价委托)深圳全额成交或撤销 6(市价委托)上海五档即成转限价
/// <param name="Gddm">股东代码数组，第i个元素表示第i个委托的股东代码，交易上海股票填上海的股东代码；交易深圳的股票填入深圳的股东代码</param>
/// <param name="Zqdm">证券代码数组，第i个元素表示第i个委托的证券代码</param>
/// <param name="Price">委托价格数组，第i个元素表示第i个委托的委托价格</param>
/// <param name="Quantity">委托数量数组，第i个元素表示第i个委托的委托数量</param>
/// <param name="Count">委托的个数，即数组的长度</param>
/// <param name="Result">同上</param>
/// <param name="ErrInfo">同上</param>
/// void  SendOrders(int ClientID, int Category[] , int PriceType[], char* Gddm[],  char* Zqdm[] , float Price[], int Quantity[],  int Count, char* Result[], char* ErrInfo[]);
typedef void(__stdcall* SendOrdersDelegate)(int ClientID, int Category[], int PriceType[], char* Gddm[], char* Zqdm[], float Price[], int Quantity[], int Count, char* Result[], char* ErrInfo[]);


/// <summary>
/// 撤委托
/// </summary>
/// <param name="ClientID">客户端ID</param>
/// <param name="ExchangeID">交易所ID， 上海1，深圳0(招商证券普通账户深圳是2)</param>
/// <param name="hth">表示要撤的目标委托的编号</param>
/// <param name="Result">同上</param>
/// <param name="ErrInfo">同上</param>
/// void  CancelOrder(int ClientID, char* ExchangeID, char* hth, char* Result, char* ErrInfo);
typedef void(__stdcall* CancelOrderDelegate)(int ClientID, char* ExchangeID, char* hth, char* Result, char* ErrInfo);


/// <summary>
/// 属于普通批量版功能,批量撤委托, 用数组传入每个委托的参数，数组第i个元素表示第i个撤委托的相应参数
/// </summary>
/// <param name="ClientID">客户端ID</param>
// <param name="ExchangeID">交易所ID， 上海1，深圳0(招商证券普通账户深圳是2)</param>
/// <param name="hth">表示要撤的目标委托的编号</param>
/// <param name="Count">撤委托的个数，即数组的长度</param>
/// <param name="Result">同上</param>
/// <param name="ErrInfo">同上</param>
/// void  CancelOrders(int ClientID, char* ExchangeID[], char* hth[], int Count, char* Result[], char* ErrInfo[]);
typedef void(__stdcall* CancelOrdersDelegate)(int ClientID, char* ExchangeID[], char* hth[], int Count, char* Result[], char* ErrInfo[]);


/// <summary>
/// 获取证券的实时五档行情
/// </summary>
/// <param name="ClientID">客户端ID</param>
/// <param name="Zqdm">证券代码</param>
/// <param name="Result">同上</param>
/// <param name="ErrInfo">同上</param>
/// void  GetQuote(int ClientID, char* Zqdm, char* Result, char* ErrInfo);
typedef void(__stdcall* GetQuoteDelegate)(int ClientID, char* Zqdm, char* Result, char* ErrInfo);


/// <summary>
/// 属于普通批量版功能,批量获取证券的实时五档行情
/// </summary>
/// <param name="ClientID">客户端ID</param>
/// <param name="Zqdm">证券代码</param>
/// <param name="Result">同上</param>
/// <param name="ErrInfo">同上</param>
/// void  GetQuotes(int ClientID, char* Zqdm[], int Count, char* Result[], char* ErrInfo[]);
typedef void(__stdcall* GetQuotesDelegate)(int ClientID, char* Zqdm[], int Count, char* Result[], char* ErrInfo[]);


/// <summary>
/// 融资融券直接还款
/// </summary>
/// <param name="ClientID">客户端ID</param>
/// <param name="Amount">还款金额</param>
/// <param name="Result">同上</param>
/// <param name="ErrInfo">同上</param>
/// void  Repay(int ClientID, char* Amount, char* Result, char* ErrInfo);
typedef void(__stdcall* RepayDelegate)(int ClientID, char* Amount, char* Result, char* ErrInfo);


// function declaration
BOOL			SetConsoleColor					(WORD wAttributes);
void			init_display_double_buffer		(void);
void			proc_display_double_buffer		(void);
void			clrscr							(void);
void			gotoxy							(int x,int y);
void			us_Delay						(ULONG ulMicroSeconds);
HBITMAP			ScreenCapture					(LPSTR filename,WORD bitCount,LPRECT lpRect);
BOOL			CaptureLolToDesktop 			(void);
unsigned char	getRow1stOnesLen				(WORD *ptr);
unsigned char	getRow1stZerosLen				(WORD *ptr);
unsigned char	getCol1stZerosLen				(WORD *ptr, unsigned char col);
//
BOOL 			key_send_function 				(BYTE vkey, int delay);
BOOL 			key_send_string 				(char *ptr, int delay);
char 			IsTradeOrderReady				(int bs1, char* stkcode1, DWORD price1, int quantity1);
BOOL			IsSellPriceNowait				(DWORD price);
BOOL			IsOrderOKtoBS					(int quantity1);
BOOL			sendTradePreOrder				(int bs1, char* stkcode1, int bs2, char* stkcode2, int n);
int				sendTradeAnOrder				(int bs1, char* stkcode1, DWORD price1, int quantity1, int bs2, char* stkcode2, DWORD price2, int quantity2, int n);
void			writeDLL_file					(char *gpdm);
char			*getFileAndDirctory				(char *p);
BOOL			getAccountData					(int next);
BOOL			saveAccountNo					(void);
BOOL			_1saveOrderlist					(void);
BOOL			_1uploadOrderlist				(void);
char* 			readElementOrder_tsk_1			(char *str, char *ret, WORD num);
char* 			readElementOrder				(char *str, char *ret, WORD num);
void			_2stock_disp_handler			(void);
void			getHDiskSN						(void);
BOOL			HDiskSNVerifyOK					(void);
void 			_0stock_data_update				(char *stkcode);
void			stock_bs_voice_play				(int bs, const char *stkcode, int qua, const char *price);
void			_2stock_data_process			(int start);
void			stock_moving_status_analyze		(void);
int				_0stock_hedge_strategy			(int orderID, char *strategyNo_a);
void			stock_quanAndPrice_strategy		(char *strategyNo, int Category, int *pQuantity, char *stkcode, float percent);
DWORD 			char_to_dword_multi_1000		(char *ptr);
char* 			dword_to_string_devideBy_1000	(DWORD dw);
float			char_to_float					(char *ptr);
void			_2main_hmi_handler				(void);
void			string_to_MultiByte				(WCHAR *dest, char *str);
void			_tsk_stock_data_update			(PVOID param);
void			_tsk_keyIn						(PVOID param);
void			_tsk_voice_player				(PVOID param);
BOOL			DBG_test_interface				(void);
void			display_order_list				(void);
BOOL			saveErrLoglist					(char *str);
BOOL			send_WeChat_message				(char *pstr);
BOOL			send_WeChat_bs_message			(int bs, const char *stkcode, int qua, DWORD dwprice, int flag);
HWND			GetWndHwnd						(char *strExeName);
int				Read_ini_position 				(void);
BOOL			account_stock_info_update		(BOOL startup);


SendOrderDelegate	gSendOrder		=NULL;
SendOrdersDelegate	gSendOrders		=NULL;
QueryDataDelegate	gQueryData		=NULL;
CancelOrderDelegate	gCancelOrder	=NULL;

float fabsf(float f)
{
	float f1=f;

	if (f < 0.0f)
	{
		f1	= -f;
	}

	return f1;
}

//把截图的文件保存到 "D:\"
BOOL CaptureLolToDesktop(void)
{
	LPSTR			filename1;
	RECT			rect;
	FILE			*fp=NULL;
	char			buff[]	= "abcde";
	unsigned char	count	= 50;				// 50 : run one time


	while (count++ <= 50)
	{
		us_Delay(1000*3000);

		rect.top	= 580;
		rect.bottom = 601;
		rect.left	= 937;
		rect.right	= rect.left+16;
		filename1	= "d:\\1.bmp";
		ScreenCapture(filename1,16, &rect);
		buff[0]=code_decode;
		code_decode5[0]	= code_decode;

		rect.left	+= 15;
		rect.right	= rect.left+16;
		filename1	= "d:\\2.bmp";
		ScreenCapture(filename1,16, &rect);
		buff[1]		= code_decode;
		code_decode5[1]	= code_decode;

		rect.left	+= 15;
		rect.right	= rect.left+16;
		filename1	= "d:\\3.bmp";
		ScreenCapture(filename1,16, &rect);
		buff[2]		= code_decode;
		code_decode5[2]	= code_decode;

		rect.left	+= 15;
		rect.right	= rect.left+16;
		filename1	= "d:\\4.bmp";
		ScreenCapture(filename1,16, &rect);
		buff[3]		= code_decode;
		code_decode5[3]	= code_decode;

		rect.left	+= 15;
		rect.right	= rect.left+16;
		filename1	= "d:\\5.bmp";
		ScreenCapture(filename1,16, &rect);
		buff[4]		= code_decode;
		code_decode5[4]	= code_decode;
		code_decode5[5]	= 0;

		cout << "验证码:\n"<<buff <<endl;
		cout << "\n";
		us_Delay(1000*2000);
	}

	if (fp = fopen(getFileAndDirctory("verifyCode.txt"), "w+"))
	{
		fwrite(buff,1,5,fp);
		fclose(fp);
	}
	else
		cout << "打开文件失败";

	fp	= NULL;
	return TRUE;
}

//屏幕截图功能
HBITMAP ScreenCapture(LPSTR filename,WORD bitCount,LPRECT lpRect)
{
	HBITMAP hBitmap;
	HDC hScreenDC		= CreateDCA("DISPLAY",NULL,NULL,NULL);	//通过指定DISPLAY来获取一个显示设备上下文环境
	HDC hmemDC			= CreateCompatibleDC(hScreenDC);		//该函数创建一个与指定设备兼容的内存设备上下文环境（DC）
	int ScreenWidth		= GetDeviceCaps(hScreenDC,HORZRES);		//获取指定设备的性能参数（此处获取屏幕宽度）
	int ScreenHeight	= GetDeviceCaps(hScreenDC,VERTRES);		//获取指定设备的性能参数（此处获取屏幕高度）
	HBITMAP hOldBM;
	PVOID	lpData=NULL;										//内存分配成功返回的指向所分配内存块的首地址指针
	int		startX;												//截图x位置
	int		startY;												//截图y位置
	int		width;												//截图宽度
	int		height;												//截图高度
	long	BitmapSize;
	DWORD	BitsOffset;
	DWORD	ImageSize;
	DWORD	FileSize;
	BITMAPINFOHEADER bmInfo;									//BITMAPINFOHEADER结构所包含的成员表明了图像的尺寸、原始设备的颜色格式、以及数据压缩方案
	BITMAPFILEHEADER bmFileHeader;
	HANDLE	bmFile,hpal,holdpal	= NULL;;
	DWORD	dwWritten;
	WORD	*ptr=NULL;
	unsigned char i;
	unsigned char j;
	unsigned char startrow	= 0xff;
	unsigned char endrow	= 0xff;
	unsigned char startcol	= 0xff;
	unsigned char endcol	= 0;
	WORD	bitval[21][16];


	if(lpRect == NULL)
	{
		startX	= startY	= 0;
		width	= ScreenWidth;
		height	= ScreenHeight;
	}
	else
	{
		startX	= lpRect->left;startX-=3;
		startY	= lpRect->top;
		width	= lpRect->right-lpRect->left;
		height	= lpRect->bottom-lpRect->top;
	}

	hBitmap	= CreateCompatibleBitmap(hScreenDC,width,height);					//创建一张长width，宽height的画布，用于后面绘制图形
	hOldBM	= (HBITMAP)SelectObject(hmemDC,hBitmap);							//该函数选择一对象到指定的设备上下文环境中，该新对象替换先前的相同类型的对象。
	BitBlt(hmemDC,0,0,width,height,hScreenDC,startX,startY,SRCCOPY);			//该函数对指定的源设备环境区域中的像素进行位块（bit_block）转换，以传送到目标设备环境。
	hBitmap	= (HBITMAP)SelectObject(hmemDC,hOldBM);
	if(filename == NULL)
	{
		DeleteDC(hScreenDC);
		DeleteDC(hmemDC);
		return hBitmap;
	}
	BitmapSize	= ((((width*32)+32)/32)*4)*height;
	if (BitmapSize < sizeof(gbitval))	BitmapSize	= sizeof(gbitval);
	lpData		= HeapAlloc(GetProcessHeap(),HEAP_NO_SERIALIZE,BitmapSize);		//用来在指定的堆上分配内存，并且分配后的内存不可移动(HEAP_NO_SERIALIZE 不使用连续存取)
	ZeroMemory(lpData,BitmapSize);
	ZeroMemory(&bmInfo,sizeof(BITMAPINFOHEADER));
	bmInfo.biSize			= sizeof(BITMAPINFOHEADER); 						//位图信息结构长度 ,必须为40
	bmInfo.biWidth			= width;											//图像宽度 单位是像素
	bmInfo.biHeight			= height;											//图像高度 单位是像素
	bmInfo.biPlanes			= 1;												//必须为1
	bmInfo.biBitCount		= bitCount;											//设置图像的位数。比如8位，16位，32位位数越高分辨率越高///////16位BMP文件：RGB555－xRRRRRGGGGGBBBBB，RGB565－RRRRRGGGGGGBBBBB，蓝色在低地址
	bmInfo.biCompression	= BI_RGB;											//位图是否压缩 BI_RGB为不压缩,,,XRGB555
	ZeroMemory(&bmFileHeader, sizeof(BITMAPFILEHEADER));
	BitsOffset				= sizeof(BITMAPFILEHEADER)+bmInfo.biSize;
	ImageSize				= ((((bmInfo.biWidth*bmInfo.biBitCount)+31)/32)*4)*bmInfo.biHeight;
	FileSize				= BitsOffset+ImageSize;
	bmFileHeader.bfType		= 0x4d42;											//'B'+('M'<<8);
	bmFileHeader.bfSize		= FileSize;
	bmFileHeader.bfOffBits	= BitsOffset;
	hpal					= GetStockObject(DEFAULT_PALETTE);
	if (hpal)
	{
		holdpal = SelectPalette(hmemDC, (HPALETTE)hpal, false);
		RealizePalette(hmemDC);
	}
	GetDIBits(hmemDC,hBitmap,0,bmInfo.biHeight,lpData,(BITMAPINFO *)&bmInfo,DIB_RGB_COLORS);
	//////////////// 行情窗口数据识别 ////////////////
#if 1
	if (strcmp(filename, "d:\\1.bmp") != 0	&&									// not for the verification code (1-5.bmp)
		strcmp(filename, "d:\\2.bmp") != 0	&&
		strcmp(filename, "d:\\3.bmp") != 0	&&
		strcmp(filename, "d:\\4.bmp") != 0	&&
		strcmp(filename, "d:\\5.bmp") != 0
		/*&& strcmp(filename, "d:\\tradeStkcode6.bmp") != 0*/		)
	{
		memcpy		(gbitval,lpData,sizeof(gbitval));
		HeapFree	(GetProcessHeap(),HEAP_NO_SERIALIZE,lpData);
		ReleaseDC	(0,hScreenDC);
		DeleteDC	(hmemDC);
		return	hBitmap;
	}
#endif

	if (holdpal)
	{
		SelectPalette(hmemDC, (HPALETTE)holdpal, true);
		RealizePalette(hmemDC);
	}

	bmFile=CreateFileA(filename, GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
	if(bmFile==INVALID_HANDLE_VALUE)
	{
		MessageBoxA(NULL,"Create File Error!","提示",MB_OK | MB_ICONWARNING);
	}
	else
	{
		WriteFile(bmFile,&bmFileHeader,sizeof(BITMAPFILEHEADER),&dwWritten,NULL);
		WriteFile(bmFile,&bmInfo,sizeof(BITMAPINFOHEADER),&dwWritten,NULL);
		WriteFile(bmFile,lpData,ImageSize,&dwWritten,NULL);
		CloseHandle(bmFile);
	}

	//
	//memcpy		(gbitval,lpData,sizeof(gbitval));
	//return  hBitmap;
	//

	//////////////// 验证码数据识别 ////////////////
	memcpy(bitval, lpData,sizeof(bitval));
	ptr	= (WORD *)lpData;
	for (i=0;i < 21; i++)
	{
		for (j = 0; j < 16; j++)
		{
			bitval[i][j]= *ptr;
			if ((startrow == 0xff) && (*ptr!=0x7fff))	startrow 	= i;
			if ((startcol > j) && (*ptr!=0x7fff))		startcol 	= j;
			if ((endcol < j) && (*ptr!=0x7fff))			endcol 		= j;
			ptr++;
		}

		if ((bitval[i][0] == 0x7fff)	&&
			(bitval[i][1] == 0x7fff)	&&
			(bitval[i][2] == 0x7fff)	&&
			(bitval[i][3] == 0x7fff)	&&
			(bitval[i][4] == 0x7fff)	&&
			(bitval[i][5] == 0x7fff)	&&
			(bitval[i][6] == 0x7fff)	&&
			(bitval[i][7] == 0x7fff)	&&
			(bitval[i][8] == 0x7fff)	&&
			(bitval[i][9] == 0x7fff)	&&
			(bitval[i][10] == 0x7fff)	&&
			(bitval[i][11] == 0x7fff)	&&
			(bitval[i][12] == 0x7fff)	&&
			(bitval[i][13] == 0x7fff)	&&
			(bitval[i][14] == 0x7fff)	&&
			(bitval[i][15] == 0x7fff)	&&
			(startrow != 0xff)			&&
			(endrow == 0xff)
		)
			endrow	= (i - 1);
	}

	////////////////// 点阵特征识别，扫描0->9  /////////////////////
	// check if it is "7"
	code_decode	= 0xff;
	ptr			= (unsigned short *)&bitval[0][0];
	if (getRow1stOnesLen(&ptr[endrow*16]) >= 7 || getRow1stOnesLen(&ptr[endrow*16-16]) >= 7)		//必要条件 1
	{
		if ((getRow1stOnesLen(&ptr[startrow*16])<=4) && (getRow1stOnesLen(&ptr[startrow*16+16])<=4) && getRow1stZerosLen(&ptr[endrow*16-48]) == 0)
			code_decode = 7;
	}

	if (code_decode == 0xff)	// check if it is "1"
	{
		getRow1stOnesLen(&ptr[endrow*16]);
		if (idcode.len1 <= 5)
		{
			for (i = startrow; i <= endrow; i++)
			{
				if (getRow1stZerosLen(&ptr[i*16]))
					break;
			}

			if (idcode.len0 == 0)
				code_decode = 1;
		}
	}

	if (code_decode == 0xff)	// check if it is "4"
	{
		if ((bitval[startrow][startcol]		== 0x7fff)	&&
			(bitval[startrow][startcol+1]	== 0x7fff)	&&
			(bitval[startrow][startcol+2]	== 0x7fff)	&&
			(bitval[startrow+1][startcol]	== 0x7fff)	&&
			(bitval[startrow+1][startcol+1] == 0x7fff)	&&
			(bitval[startrow+1][startcol+2] == 0x7fff)	&&

			(bitval[endrow][startcol]		== 0x7fff)	&&
			(bitval[endrow-1][startcol]		== 0x7fff)	&&
			(bitval[endrow-2][startcol]		== 0x7fff)	&&
			(bitval[endrow][startcol+1]		== 0x7fff)	&&
			(bitval[endrow-1][startcol+1]	== 0x7fff)	&&
			(bitval[endrow-2][startcol+1]	== 0x7fff)
		)
			code_decode = 4;
	}

	if (code_decode == 0xff)	// check if it is "0"
	{
		if ((bitval[(startrow+endrow)/2+3][(startcol+endcol)/2]		== 0x7fff)	&&
			(bitval[(startrow+endrow)/2+2][(startcol+endcol)/2]		== 0x7fff)	&&
			(bitval[(startrow+endrow)/2+1][(startcol+endcol)/2]		== 0x7fff)	&&
			(bitval[(startrow+endrow)/2+0][(startcol+endcol)/2]		== 0x7fff)	&&
			(bitval[(startrow+endrow)/2-1][(startcol+endcol)/2]		== 0x7fff)	&&
			(bitval[(startrow+endrow)/2-2][(startcol+endcol)/2]		== 0x7fff)	&&
			(bitval[(startrow+endrow)/2-3][(startcol+endcol)/2]		== 0x7fff)
		)
			code_decode = 0;
		else if
			((bitval[(startrow+endrow)/2+3][(startcol+endcol)/2+1]	== 0x7fff)	&&
			(bitval[(startrow+endrow)/2+2][(startcol+endcol)/2+1]	== 0x7fff)	&&
			(bitval[(startrow+endrow)/2+1][(startcol+endcol)/2+1]	== 0x7fff)	&&
			(bitval[(startrow+endrow)/2+0][(startcol+endcol)/2+1]	== 0x7fff)	&&
			(bitval[(startrow+endrow)/2-1][(startcol+endcol)/2+1]	== 0x7fff)	&&
			(bitval[(startrow+endrow)/2-2][(startcol+endcol)/2+1]	== 0x7fff)	&&
			(bitval[(startrow+endrow)/2-3][(startcol+endcol)/2+1]	== 0x7fff)
		)
			code_decode = 0;
	}

	// check if it is "2"
	if (code_decode == 0xff && getRow1stZerosLen(&ptr[startrow*16+48]) == 0 && getRow1stZerosLen(&ptr[startrow*16+64]) == 0 && getRow1stZerosLen(&ptr[endrow*16-96]) == 0)
	{
		if ((bitval[startrow+1][endcol+0]	== 0x7fff)	&&
			(bitval[startrow+1][endcol-1]	== 0x7fff)	&&
			(bitval[startrow+2][endcol+0]	== 0x7fff)	&&
			(bitval[startrow+2][endcol-1]	== 0x7fff)
		)
			code_decode = 2;
		else if
			((bitval[startrow+2][endcol+0]	== 0x7fff)	&&
			(bitval[startrow+2][endcol-1]	== 0x7fff)	&&
			(bitval[startrow+3][endcol+0]	== 0x7fff)	&&
			(bitval[startrow+3][endcol-1]	== 0x7fff)
		)
			code_decode = 2;
		else if
			((bitval[startrow+3][endcol+0]	== 0x7fff)	&&
			(bitval[startrow+3][endcol-1]	== 0x7fff)	&&
			(bitval[startrow+3][endcol+0]	== 0x7fff)	&&
			(bitval[startrow+3][endcol-1]	== 0x7fff)
		)
			code_decode = 2;
		else if ((getRow1stOnesLen(&ptr[startrow*16])>=7)	&&
				(getRow1stOnesLen(&ptr[endrow*16])<=7)		&&
				(getRow1stOnesLen(&ptr[endrow*16-48])<5)	&&			// NOT 3
				(getRow1stOnesLen(&ptr[endrow*16-64])<5)	&&
				(getRow1stOnesLen(&ptr[endrow*16-80])<5)	&&
				(getRow1stOnesLen(&ptr[endrow*16-96])<5)
		)
			code_decode = 2;
	}

	ptr = (unsigned short *)&bitval[0][0];
	if (code_decode == 0xff)	// check if it is "3"
	{
		if (getRow1stOnesLen(&ptr[endrow*16]) <= 7	&&
			//(bitval[endrow][startcol+1]	== 0x7fff)	&&
			(getRow1stZerosLen(&ptr[endrow*16-16]) != 0	|| getRow1stZerosLen(&ptr[endrow*16-32]) != 0 || getRow1stZerosLen(&ptr[startrow*16+16]) != 0 || getRow1stZerosLen(&ptr[startrow*16+32]) != 0)&&											//NOT 5
			(getCol1stZerosLen(ptr,startcol) >= 4	|| getCol1stZerosLen(ptr,startcol+1)>=4 || getCol1stZerosLen(ptr,startcol+2) >= 4)
		)
		{
			if (getCol1stZerosLen(ptr,endcol) > 0 || getCol1stZerosLen(ptr,endcol-1) > 0)	// NOT 9
				code_decode = 3;
		}
	}

	if (code_decode == 0xff)	// check if it is "5"
	{
		if ((getRow1stOnesLen(&ptr[endrow*16]) >= 7 || getRow1stOnesLen(&ptr[endrow*16-16]) >= 7)	&&
			getRow1stZerosLen(&ptr[endrow*16-16]) == 0	&&
			getRow1stZerosLen(&ptr[endrow*16-32]) == 0	&&
			getRow1stZerosLen(&ptr[endrow*16-48]) == 0
		)
			code_decode = 5;
	}

	if (code_decode == 0xff)	// check if it is "6"
	{
		if (getRow1stZerosLen(&ptr[endrow*16-32]) == 0	||
			getRow1stZerosLen(&ptr[endrow*16-48]) == 0	||
			getRow1stZerosLen(&ptr[endrow*16-64]) == 0
		)
			code_decode = 6;
	}

	if (code_decode == 0xff)	// check if it is "9"
	{
		if (getRow1stZerosLen(&ptr[startrow*16+48]) == 0)
			code_decode = 9;
	}

	if (code_decode == 0xff)	// check if it is "8"
	{
		if (getRow1stZerosLen(&ptr[startrow*16+16]) != 0	||
			getRow1stZerosLen(&ptr[startrow*16+32]) != 0	||
			getRow1stZerosLen(&ptr[startrow*16+48]) != 0
		)
			code_decode = 8;
	}

	if (code_decode == 0xff)	code_decode = 9;			//error
	code_decode += 48;

	HeapFree	(GetProcessHeap(),HEAP_NO_SERIALIZE,lpData);
	ReleaseDC	(0,hScreenDC);
	DeleteDC	(hmemDC);
	return 	hBitmap;
}

unsigned char getRow1stOnesLen(WORD *ptr)
{
	unsigned char j;

	idcode.code		= 0;
	idcode.len0		= 0;
	idcode.len1		= 0;
	for (j = 0; j < 16; j++)
	{
		idcode.code	<<= 1;
		if (ptr[j] != 0x7fff)
		{
			idcode.code	|= 1;
			idcode.len1 += 1;
		}
		else if (idcode.code != 0)	break;
	}

	return idcode.len1;
}

unsigned char getRow1stZerosLen(WORD *ptr)
{
	unsigned char j;

	// check count of "0" of data, eg: 111100001111
	idcode.code		= 0;
	idcode.len0		= 0;
	idcode.len1		= 0;
	for (j = 0; j < 16; j++)
	{
		idcode.code	<<= 1;
		if (ptr[j] != 0x7fff)
		{
			idcode.code	|= 1;
			idcode.len1 += 1;
			if (idcode.len0 > 0)	return idcode.len0;
		}
		else if (idcode.code != 0)	idcode.len0	+= 1;
	}

	idcode.len0	= 0;
	return idcode.len0;
}

unsigned char getCol1stZerosLen(WORD *ptr, unsigned char col)
{
	unsigned char j;

	// check count of "0" of data, eg: 111100001111
	idcode.code		= 0;
	idcode.len0		= 0;
	idcode.len1		= 0;
	for (j = 0; j < 21; j++)
	{
		idcode.code	<<= 1;
		if (ptr[j*16+col] != 0x7fff)
		{
			idcode.code	|= 1;
			idcode.len1 += 1;
			if (idcode.len0 > 0)	return idcode.len0;
		}
		else if (idcode.code != 0)	idcode.len0	+= 1;
	}

	idcode.len0	= 0;
	return idcode.len0;
}

BOOL getAccountData (int next)
{
	WORD	n1;
	WORD	n2;
	FILE	*fp=NULL;
	char	str[80];

	if (fp = fopen(getFileAndDirctory("account.txt"), "r"))
	{
		memset(str, 0, 80);
		fread(str, 1, 80, fp);

		account_data.Port	= 0;
		account_data.YybID	= 0;
		n1	= 0;
		n2	= 0;
		while(str[n1] != ',' && str[n1] != ';')
			account_data.IP[n2++] = str[n1++];									// IP
		account_data.IP[n2]	= 0;
		n1++;

		while(str[n1] != ',' && str[n1] != ';')
			account_data.Port = account_data.Port*10 + (str[n1++]-0x30);		// Port
		n1++;

		n2	= 0;
		while(str[n1] != ',' && str[n1] != ';')
			account_data.Version[n2++] = str[n1++];								// Version
		account_data.Version[n2]	= 0;
		n1++;

		while(str[n1] != ',' && str[n1] != ';')
			account_data.YybID = account_data.YybID*10 + (str[n1++]-0x30);		// YybID
		n1++;

		n2	= 0;
		while(str[n1] != ',' && str[n1] != ';')
			account_data.AccountNo[n2++] = str[n1++];							// AccountNo
		account_data.AccountNo[n2]	= 0;
		n1++;

		n2	= 0;
		while(str[n1] != ',' && str[n1] != ';')
			account_data.TradeAccount[n2++] = str[n1++];						// TradeAccount
		account_data.TradeAccount[n2]	= 0;
		n1++;

		n2	= 0;
		while(str[n1] != ',' && str[n1] != ';')
			account_data.JyPassword[n2++] = str[n1++];							// JyPassword
		account_data.JyPassword[n2]	= 0;
		n1++;

		n2	= 0;
		while(str[n1] != ',' && str[n1] != ';')
			account_data.TxPassword[n2++] = str[n1++];							// TxPassword
		account_data.TxPassword[n2]	= 0;

		fclose(fp);
		fp	= NULL;
		return TRUE;
	}

	cout << "找不到账户信息, account.txt";
	cout << getFileAndDirctory("account.txt");
	fp	= NULL;
	return FALSE;
}

BOOL saveAccountNo (void)
{
	WORD	n1;
	WORD	n2;
	FILE	*fp=NULL;
	char	str[80];


	if (fp = fopen(getFileAndDirctory("account.txt"), "rb"))
	{
		memset(str, 0, 80);
		fread(str, 1, 80, fp);
		fclose(fp);

		fp = fopen(getFileAndDirctory("account.txt"), "wb");

		account_data.Port	= 0;
		account_data.YybID	= 0;
		n1	= 0;
		n2	= 0;
		while(str[n1] != ',' && str[n1] != ';')
			account_data.IP[n2++] = str[n1++];									// IP
		account_data.IP[n2]	= 0;
		n1++;

		while(str[n1] != ',' && str[n1] != ';')
			account_data.Port = account_data.Port*10 + (str[n1++]-0x30);		// Port
		n1++;

		n2	= 0;
		while(str[n1] != ',' && str[n1] != ';')
			account_data.Version[n2++] = str[n1++];								// Version
		account_data.Version[n2]	= 0;
		n1++;

		while(str[n1] != ',' && str[n1] != ';')
			account_data.YybID = account_data.YybID*10 + (str[n1++]-0x30);		// YybID
		n1++;

		n2	= 0;
		while(account_data.AccountNo[n2] != 0)
			str[n1++]	= account_data.AccountNo[n2++];							// save AccountNo
		str[n1++]	= ',';

		n2	= 0;
		while(account_data.TradeAccount[n2] != 0)
			str[n1++]	= account_data.TradeAccount[n2++];						// save AccountXX
		str[n1++]	= ',';
		str[n1++]	= ',';
		str[n1++]	= ',';
		str[n1++]	= ';';

		fwrite(str,1,80,fp);
		fclose(fp);
		fp	= NULL;
		return TRUE;
	}

	cout << "找不到账户配置文件, account.txt";
	cout << getFileAndDirctory("account.txt");
	fp	= NULL;
	return FALSE;
}

BOOL IsStkCodeFilledOK(char* stkcode1)
{
	WORD	*ptr=NULL;
	LPSTR	filename1;
	RECT	rect;
	int		i;
	int		j;

	if (gSysConfig.stkcode.x == 0)	return FALSE;
	if (stkcode1 == NULL)			return TRUE;

	for (i = 0; i < 6; i++)
	{
		DWORD	dw_sum=0;
		WORD	val_filter;
		BYTE	ch;

		/*-- capture stock number and save as a bmp file --*/
		rect.top	= get_y_coordinate_stockcode();
		rect.bottom = rect.top+8;
		rect.left	= get_x_coordinate_stockcode() + i*6;
		rect.right	= rect.left+6;
		filename1	= "d:\\tradeStkcode6.bmp";
		ScreenCapture(filename1,16, &rect);
		/*-- software filtering mechanism --*/
		ptr	= &gbitval[0][0];
		for (j = 0; j < (sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++)
			dw_sum	+= (DWORD)(*ptr++);
		val_filter	= (WORD)(dw_sum/(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])));
		ptr	= &gbitval[0][0];
		for (j=0; j<(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++,ptr++)
		{
			if (*ptr < val_filter)	*ptr	= 0x0000;
			else					*ptr	= 0x7fff;
		}
		/*-- check a digital number of stock code --*/
		ch	= (BYTE)stkcode1[i] - (BYTE)'0';
		if (memcmp(gbitval, ptr_num[ch], sizeof(number_0_Bm)) != 0)					// not equal
		{
			ptr	= &gbitval[0][0];
			for (j=0; j<(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++,ptr++)	// reverse and compare again
			{
				if (*ptr == 0x0000)	*ptr	= 0x7fff;
				else				*ptr	= 0x0000;
			}
			if (memcmp(gbitval, ptr_num[ch], sizeof(number_0_Bm)) != 0)				// not equal again, fail!
				return FALSE;
		}
	}

	return TRUE;
}

// to check if enough stock to sell or enough cash to buy (check high-8 digits)
BOOL IsOrderOKtoBS(int quantity1)
{
	WORD	*ptr=NULL;
	LPSTR	filename1;
	RECT	rect;
	int		i;
	int		j;
	int		k=0;
	int		quantity0=0;


	if (gSysConfig.stkcode.x == 0)	return TRUE;									// no check on quantiy number to sell or buy

	for (i = 0; i < 8; i++)
	{
		DWORD	dw_sum;
		WORD	val_filter;
		BYTE	ch;

		/*-- capture stock number and save as a bmp file --*/
		rect.top	= get_y_coordinate_quantityleft();
		rect.bottom = rect.top+8;
		rect.left	= get_x_coordinate_quantityleft() + i*6;
		rect.right	= rect.left+6;
		filename1	= "d:\\tradeStkcode8.bmp";
		ScreenCapture(filename1, 16, &rect);

		/*-- software filtering mechanism --*/
		dw_sum	= 0;
		ptr		= &gbitval[0][0];
		for (j = 0; j < (sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++)
			dw_sum	+= (DWORD)(*ptr++);
		val_filter	= (WORD)(dw_sum/(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])));
		ptr	= &gbitval[0][0];
		for (j=0; j<(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++,ptr++)
		{
			if (*ptr < val_filter)	*ptr	= 0x0000;
			else					*ptr	= 0x7fff;
		}

		/*-- check a digital number of quantity --*/
		for (j = 0, ch= 0xff; j < 10; j++)
		{
			if (memcmp(gbitval, ptr_num[j], sizeof(number_0_Bm)) == 0)				// number identified
			{	ch	= j;	break;	}
		}

		if (ch != 0xff)		quantity0	= quantity0*10 + ch;
		else
		{
			if (i > 0)		break;
			else		{	Sleep (1000); i=-1;	k++;}								// wait while ready to bs
			if (k > 5)		break;
		}
	}

	if (quantity0 < quantity1)	return FALSE;
	return TRUE;
}



BOOL IsSellPriceNowait(DWORD price)
{
	WORD	*ptr=NULL;
	LPSTR	filename1=NULL;
	DWORD	priL=0;						// left number of .
	DWORD	priR=0;						// number after .
	DWORD	pri=0;
	int		f_dot=0;
	RECT	rect;
	int		i;
	int		j;
	WORD	wd_data;

	if (gSysConfig.stkcode.x == 0)	return TRUE;


	for (i = 0; i < 8; i++)													// max 8 float number: 1234.678
	{
		BYTE	ch;

		/*-- capture stock number and save as a bmp file --*/
		rect.top	= get_y_coordinate_buyprice1();                         // top of buy price 1
		rect.bottom = rect.top+8;
		rect.left	= get_x_coordinate_buyprice1() + i*6;
		rect.right	= rect.left+6;
		filename1	= "d:\\tradePriceR.bmp";
		ScreenCapture(filename1,16, &rect);

		/*-- software filtering mechanism --*/
		ptr		= &gbitval[0][0];
		if (i == 0)	wd_data	= gbitval[0][0];
		for (j = 0; j < (sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++,ptr++)
		{
			if (*ptr == wd_data)	*ptr	= 0x7fff;						// blank: 0x77de,
			else					*ptr	= 0x0000;
		}
		for (j = 0, ch= 0xff; j < (N_numberS-2); j++)						// 0123456789.
		{
			if (memcmp(gbitval, ptr_num[j], sizeof(number_0_Bm)) == 0)		// number identified
			{	ch	= j;	break;	}
		}
		if (ch == 0xff)
		{
			ptr	= &gbitval[0][0];
			for (j = 0; j < (sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++,ptr++)
			{
				if (*ptr == 0x0000)		*ptr	= 0x7fff;					// blank: 0x77de,
				else					*ptr	= 0x0000;
			}
			for (j = 0, ch= 0xff; j < (N_numberS-2); j++)
			{
				if (memcmp(gbitval, ptr_num[j], sizeof(number_0_Bm)) == 0)
				{	ch	= j;	break;	}
			}
		}

		if 		(ch == 10)		f_dot	= 100;
		else if (ch != 0xff)
		{
			if (f_dot == 0)		priL	= priL*10 + ch;
			else
			{
				priR	= priR + ch*f_dot;
				f_dot	= f_dot/10;
				f_dot	= (f_dot > 0 ? f_dot : 1);
			}
		}
		else if (f_dot != 0)
		{
			pri		= priL*1000 + priR;
			break;
		}
	}
	if (price > pri)	return FALSE;

	return TRUE;
}

// F1/F2 检查买卖盘口数据是否已经完成行情更新, 待更新后才能 执行下单按钮 S/B
char IsTradeOrderReady(int bs1, char* stkcode1, DWORD price1, int quantity1)
{
	char    retval=0;
	WORD	count=0;
	WORD	*ptr=NULL;
	char	*pch=NULL;
	LPSTR	filename1=NULL;
	RECT	rect;
	int		i;
	int		j;


	if (gSysConfig.stkcode.x != 0)
	{
		// step 1: check buy/sell flag
		/*-- capture "码" and save as a bmp file to check color --*/
		rect.top	= get_y_coordinate_stone();
		rect.bottom = rect.top+8;
		rect.left	= get_x_coordinate_stone();
		rect.right	= rect.left+6;
		filename1	= "d:\\tradeBS.bmp";
		ScreenCapture(filename1,16, &rect);
		retval		= 1;
		count		= 0;
		ptr			= &gbitval[0][0];
		for (i=0; i < (sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); i++)
		{
			WORD	wPixel,r,g,b;

			wPixel	= *(ptr+i);
			r		= ((wPixel & RGB555_MASK_RED)   >> 10);
			g		= ((wPixel & RGB555_MASK_GREEN) >> 5);
			b		= ( wPixel & RGB555_MASK_BLUE);
			if (((bs1 == 0) && (r > 29 && g < 5 && b < 5))	||					// buy	(red)
				((bs1 == 1) && (b > 29 && g < 5 && r < 5)))						// sell	(blue)
			{
				if (++count > 5) {	retval	= 0; break;	}
			}
		}
		if (retval == 1)
			return retval;


		// step 2: check stock code
		retval      = 2;
		if (IsStkCodeFilledOK(stkcode1) == FALSE)
			return retval;

		// step 3: check price
		retval      = 3;
		pch	= dword_to_string_devideBy_1000(price1);
		for (i = 0; i < 8; i++)													// max 8 float number: 1234.678
		{
			DWORD	dw_sum=0;
			WORD	val_filter;
			BYTE	ch;

			/*-- capture stock number and save as a bmp file --*/
			if (pch[i] == 0)	break;											// end of price string
			rect.top	= get_y_coordinate_buyprice();
			rect.bottom = rect.top+8;
			rect.left	= get_x_coordinate_buyprice() + i*6;
			rect.right	= rect.left+6;
			filename1	= "d:\\tradePriceR.bmp";
			ScreenCapture(filename1,16, &rect);
			/*-- software filtering mechanism --*/
			ptr	= &gbitval[0][0];
			for (j = 0; j < (sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++)
				dw_sum	+= (DWORD)(*ptr++);
			val_filter	= (WORD)(dw_sum/(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])));
			ptr	= &gbitval[0][0];
			for (j = 0; j < (sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++,ptr++)
			{
				if (*ptr < val_filter)	*ptr	= 0x0000;
				else					*ptr	= 0x7fff;
			}
			/*-- check a digital number of stock code --*/
			ch	= (BYTE)pch[i] - (BYTE)'0';
			ch	= (ch > 10 ? 10 : ch);											// 10 for the '.'
			if (memcmp(gbitval, ptr_num[ch], sizeof(number_0_Bm)) != 0)			// not equal
				return retval;
		}

		// step 4: check quantity
		retval      = 4;
		pch	= dword_to_string_devideBy_1000((DWORD)quantity1*1000);				// note that it shall be end of '.' other than '\0'
		for (i = 0; i < 8; i++)													// max 8 number: 99999900
		{
			DWORD	dw_sum=0;
			WORD	val_filter;
			BYTE	ch;

			/*-- capture quantity number and save as a bmp file --*/
			if (pch[i] == '.' || pch[i] == 0)	break;							// end of price string

			rect.top	= get_y_coordinate_buyquantity();
			rect.bottom = rect.top+8;
			rect.left	= get_x_coordinate_buyquantity() + i*6;
			rect.right	= rect.left+6;
			filename1	= "d:\\tradeQuan0.bmp";
			ScreenCapture(filename1,16, &rect);
			/*-- software filtering mechanism --*/
			ptr	= &gbitval[0][0];
			for (j = 0; j < (sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++)
				dw_sum	+= (DWORD)(*ptr++);
			val_filter	= (WORD)(dw_sum/(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])));
			ptr	= &gbitval[0][0];
			for (j = 0; j < (sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++,ptr++)
			{
				if (*ptr < val_filter)	*ptr	= 0x0000;
				else					*ptr	= 0x7fff;
			}
			/*-- check a digital number of stock code --*/
			ch	= (BYTE)pch[i] - (BYTE)'0';
			ch	= (ch > 9 ? 9 : ch);											// 0-9, quantity to sell/buy
			if (memcmp(gbitval, ptr_num[ch], sizeof(number_0_Bm)) != 0)			// not equal
				return retval;
		}
	}


	// step 5: 检查行情窗口, 是否已经更新, 准备就绪   ( 判断基准：以小数点儿为左上顶点开始16*21像素区域有数值显示）
	if (gSysConfig.stkcode.x != 0)		{	rect.top 	= get_y_coordinate_buyprice1dot(); 	rect.left 	= get_x_coordinate_buyprice1dot();	}
	else								{	rect.top 	= 824;				                rect.left 	= 471;	}
	                                        rect.bottom = rect.top + 21;	                rect.right	= rect.left	+ 16;
	filename1	= "d:\\tradeWd.bmp";
	ScreenCapture(filename1,16, &rect);
	count		= 0;
	retval		= 5;
	ptr			= &gbitval[0][0];											// start addr of data buffer for one digital stock number
	for (i = 0; i < (sizeof(gbitval)/sizeof(WORD)-1); i++)
	{
		if (*(ptr+i) != *(ptr+i+1))											// 像素数据值不同
		{
			if (++count > 5)												// find at least 5 points data valid, 不考虑涨停卖一没有价格显示, 唯一例外
			{
				retval	= 0;
				break;
			}
		}
	}
	//if (retval == FALSE)
	//	return FALSE;

	return retval;
}

// send only stock code to activate the 3rd part trade software
BOOL sendTradePreOrder (int bs1, char* stkcode1, int bs2, char* stkcode2, int n)
{
#if (TDX_IS_AVAILABLE == 1)
	return TRUE;
#endif

	if (stkcode1 == NULL  || (n != 1 && n != 2))	return FALSE;									// not a correct string
	if (bs1 < 0 || bs1 > 1 || bs2 < 0 || bs2 > 1)	return FALSE;									// not a correct cmd
	if (g_tmrPreOrder > 0)							return TRUE;
	g_tmrPreOrder	= 15;
	ShowWindow (ghWnd, SW_SHOWNORMAL);
	if (!SetForegroundWindow (ghWnd))	return FALSE;												// 下单交易软件窗口激活失败
#if (ZYGJ_XY_ACCOUNT == 1)
	open_menu_1_2(); // bs1, 1:sell
	Sleep(100);
	locate_trade_sell(bs1^1);
	mouse_event (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );

	Sleep(100);
	locate_trade_sell(bs1);
	mouse_event (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );

	Sleep(100);
	key_send_string		(stkcode1, 40);

	if (n == 2)
	{
		Sleep (60);
		locate_trade_sell(bs2);
		mouse_event (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );
		Sleep(100);
		key_send_string		(stkcode2, 40);										// NULL pointer is handled by driver
	}
#else
	locate_stock_blank_area();
	if (bs1 == 0)		{	key_send_function 	(VK_F2, 50); key_send_function 	(VK_F1, 50); }
	else				{	key_send_function 	(VK_F1, 50); key_send_function 	(VK_F2, 50); }
							key_send_string		(stkcode1, 40);
	if (n == 2)
	{
							Sleep (60);
		if (bs2 == 0)	{	key_send_function 	(VK_F2, 50); key_send_function 	(VK_F1, 50); }
		else			{	key_send_function 	(VK_F1, 50); key_send_function 	(VK_F2, 50); }
							key_send_string		(stkcode2, 40);										// NULL pointer is handled by driver
	}
#endif
	return TRUE;
}

// 1-2 orders to trade
// return value: 0, OK; 1, fail on order 1; 2, fail on order 2, 0xff, param is not ok
// 如果股票代码不变, 在不重新输入股票代码的情况下, 委托软件的响应速度可以达到最快 (省去重新访问服务器数据时间, 此时间段内不响应用户命令)
int _sendTradeAnOrder (int bs1, char* stkcode1, DWORD price1, int quantity1, int bs2, char* stkcode2, DWORD price2, int quantity2, int n);
int sendTradeAnOrder (int bs1, char* stkcode1, DWORD price1, int quantity1, int bs2, char* stkcode2, DWORD price2, int quantity2, int n)
{
	int retval=1;
#if (TDX_IS_AVAILABLE == 1)
	return 0;
#endif

	if (n == 1)
			retval	= _sendTradeAnOrder(bs1, stkcode1, price1, quantity1, bs2, stkcode2, price2, quantity2, 1);
	else if (n == 2)
	{
		if (bs1 == 1 && bs2 == 0)			// sell has the priority
			retval	= _sendTradeAnOrder(bs1, stkcode1, price1, quantity1, bs2, stkcode2, price2, quantity2, 2);
		else if (bs1 == 0 && bs2 == 1)
			retval	= _sendTradeAnOrder(bs2, stkcode2, price2, quantity2, bs1, stkcode1, price1, quantity1, 2);
	}

	if (retval == 0 || retval == 2)
		trade_refresh_tmr	= 8;			// to refresh trade software in x seconds if any trade reached
	return retval;
}
int _sendTradeAnOrder (int bs1, char* stkcode1, DWORD price1, int quantity1, int bs2, char* stkcode2, DWORD price2, int quantity2, int n)
{
    int     error_code;
	int		delay;
	int		i;
	int		j;
	int		f_code_ok;
	char	strQua[20];
	char	*ptr=NULL;

	if (n != 1  && n != 2)				return 0x1;													// only "1-2" is allowed
	if (bs1 < 0 || bs1 > 1)				return 0x1;													// not a correct cmd
	if (stkcode1 == NULL)				return 0x1;													// not a correct cmd
	if (price1 == 0 || quantity1 < 1)	return 0x1;													// not a correct cmd

	if (g_tst_version_tmrDn > 0)	{ quantity1 = 0; quantity2 = 0; }								// 测试版下单量 0

	//////////////////////// stock A ////////////////////////
	ShowWindow (ghWnd, SW_SHOWNORMAL);
	ptr	= dword_to_string_devideBy_1000((DWORD)quantity1*1000);
	for (j=0; j<10; j++)
	{
		if (*ptr == '.' || *ptr == 0)	break;
		strQua[j]	= *ptr++;
	}
	strQua[j]	= 0;
	delay		= 20;
	if (!SetForegroundWindow (ghWnd))
	{
		saveErrLoglist("下单交易软件窗口激活失败");
		return 0x1;																					// 下单交易软件窗口激活失败
	}

	locate_stock_blank_area();
#if (ZYGJ_XY_ACCOUNT == 1)
	open_menu_1_2();
#endif
	for (i=0; i<3; i++)
	{
	#if (ZYGJ_XY_ACCOUNT == 1)
	    locate_trade_sell(bs1^1);
		mouse_event (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );
		Sleep(100);
		locate_trade_sell(bs1);
		mouse_event (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );
		Sleep(100);
	#else
		if (bs1 == 0)				{	key_send_function 	(VK_F2, (delay+20)); key_send_function 	(VK_F1, (delay+80)); }
		else						{	key_send_function 	(VK_F1, (delay+20)); key_send_function 	(VK_F2, (delay+80)); }
	#endif
															f_code_ok	= FALSE;
		if (IsStkCodeFilledOK(stkcode1))					f_code_ok	= TRUE;						// 如果股票代码已经填写好就下一步
		else						{	key_send_string		(stkcode1, delay);	Sleep(40);	}
										key_send_function	(VK_TAB, 20);
										key_send_string		(dword_to_string_devideBy_1000(price1),	delay);
										key_send_function	(VK_TAB, 20);
										key_send_string		(strQua, delay);
		//if (IsTradeOrderReady(bs1, (f_code_ok == TRUE ? NULL : stkcode1), price1, quantity1))	break;
		error_code  = IsTradeOrderReady(bs1, (f_code_ok == TRUE ? NULL : stkcode1), price1, quantity1);
		if (error_code == 0) break;

		ShowWindow 			(ghWnd, SW_SHOWNORMAL);
		SetForegroundWindow (ghWnd);
		delay	+= 20;
	}
	if (i >= 3)
	{
		saveErrLoglist("下单交易3次尝试失败,买卖均未下单");
		strQua[0]   = error_code + '0';
		strQua[1]   = (f_code_ok ? '1' : '0');
		strQua[2]   = 0;
		saveErrLoglist(strQua);

		return 0x1;
	}


	if ((f_order_enable == 0xA55A00a5) && IsOrderOKtoBS(quantity1) == FALSE)						// 仅在实盘时检测
	{
		if (bs1 == 1)	saveErrLoglist("卖出数量不足!");
		else			saveErrLoglist("买入现金不足!");
		return 0x1;
	}

	if (f_order_enable == 0xA55A00a5)
	{
		if (bs1 == 1 && n == 2 && (!IsSellPriceNowait(price1)))
		{
			saveErrLoglist("卖出价格大于买一价");
			return 0x1;
		}
		if 		(bs1 == 0)				key_send_string		("B", delay+20);
		else if (bs1 == 1)				key_send_string		("S", delay+20);
	}
	if (n == 1)							return 0;
/////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////


	//////////////////////// stock B ////////////////////////
	if(bs2 < 0 || bs2 > 1)				return 0x2;													// not a correct cmd
	if (stkcode2 == NULL)				return 0x2;													// not a correct cmd
	if (price2 == 0 || quantity2 < 1)	return 0x2;													// not a correct cmd
	Sleep (1000);																					// delay for sell action complete, and then buy action in case of lack of cash!
	//key_send_function	(VK_TAB, 400);																// 如果后面 不手动输入股票代码，则需要等待较长时间，便于委托软件响应命令
	//key_send_function	(VK_F5, 400);																// refresh sell result and update of cash value ( this will take some time to get response from server)
	ptr	= dword_to_string_devideBy_1000((DWORD)quantity2*1000);
	for (j=0; j<10; j++)
	{
		if (*ptr == '.' || *ptr == 0)	break;
		strQua[j]	= *ptr++;
	}
	strQua[j]	= 0;
	delay		= 20;
	ShowWindow (ghWnd, SW_SHOWNORMAL);
	if (!SetForegroundWindow (ghWnd))	return 0x2;													// 下单交易软件窗口激活失败
	locate_stock_blank_area();

	for (i=0; i<3; i++)
	{
	#if (ZYGJ_XY_ACCOUNT == 1)
	    locate_trade_sell(bs2^1);
		mouse_event (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );
		Sleep(100);
		locate_trade_sell(bs2);
		mouse_event (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );
		Sleep(100);
	#else
		if (bs2 == 0)					key_send_function	(VK_F1, (delay+80));
		else							key_send_function	(VK_F2, (delay+80));					// delay enough time, and then capture the stock number =>
	#endif
															f_code_ok	= FALSE;
		if (IsStkCodeFilledOK(stkcode2))					f_code_ok	= TRUE;						// capture the stock number, 如果股票代码已经填写好就下一步
		else						{
										key_send_string		(stkcode2, delay);	Sleep(40);	}
										key_send_function	(VK_TAB, 20);
										key_send_string		(dword_to_string_devideBy_1000(price2),	delay);
										key_send_function	(VK_TAB, 20);
										key_send_string		(strQua, delay);
		if (IsTradeOrderReady(bs2, (f_code_ok == TRUE ? NULL : stkcode2), price2, quantity2) == 0)	break;
		//if (IsTradeOrderReady(bs2, (f_code_ok == TRUE ? NULL : stkcode2), price2, quantity2))   break;
		ShowWindow 			(ghWnd, SW_SHOWNORMAL);
		SetForegroundWindow (ghWnd);
		delay	+= 20;
	#if (ZYGJ_XY_ACCOUNT == 0)
		if (bs2 == 1)					key_send_function	(VK_F1, (delay+20));
		else							key_send_function	(VK_F2, (delay+20));
	#endif
	}
	if (i >= 3)
	{
		saveErrLoglist("买入下单交易3次尝试失败");
		return 0x2;
	}
	Sleep (400);


	for (i=0; i<3; i++)																				// 等待前面的卖出成交后再买入
	{
		if (IsOrderOKtoBS(quantity2) == TRUE)	{	break;	}										// 测试或实盘均检测
		if (f_order_enable == 0xA55A00a5)
			key_send_function	(VK_F5, 1000);
	}
	if (i >= 3 && (f_order_enable == 0xA55A00a5))
	{
		saveErrLoglist("买入现金不足!");															// 后面一个为买入, 上层已经做了顺序调整
		return 0x2;
	}

	if (f_order_enable == 0xA55A00a5)
	{
		if 		(bs2 == 0)				key_send_string		("B", delay+20);						// +20 is enough, 250 for cycle test!... delay more time between next order (actually never happens)
		else if (bs2 == 1)				key_send_string		("S", delay+20);
	}
	return 0;
}

// 读取 字符串str中 以“，”分隔的元素，序号num从0开始
char* readElementOrder_tsk_1 (char *str, char *ret, WORD num)
{
	WORD	count=0;
	WORD	len=0;
	char	*ptr=NULL;

	ret[0]	= 0;							// 字符串结束
	ptr		= str;
	len		= strlen(str);
	if (len == 0 || len > 150)	return ptr;

	for (WORD i = 0; i < len; i++)
	{
		if (str[i] == ',')
		{
			count++;
			if (count > num)	break;
			ptr	= &str[i+1];
		}

		if (str[i] == 0)
			return ptr;						// not ok
	}

	memcpy(ret, ptr, (&str[i]-ptr));
	ret[(&str[i]-ptr)]	= 0;				// 字符串结束

	return ptr;
}

// 读取 字符串str中 以“，”分隔的元素，序号num从0开始
char* readElementOrder (char *str, char *ret, WORD num)
{
	WORD	count=0;
	WORD	len=0;
	char	*ptr=NULL;

	ret[0]	= 0;							// 字符串结束
	ptr		= str;
	len		= strlen(str);
	if (len == 0 || len > 150)	return ptr;

	for (WORD i = 0; i < len; i++)
	{
		if (str[i] == ',')
		{
			count++;
			if (count > num)	break;
			ptr	= &str[i+1];
		}

		if (str[i] == 0)
			return ptr;						// not ok
	}

	memcpy(ret, ptr, (&str[i]-ptr));
	ret[(&str[i]-ptr)]	= 0;				// 字符串结束

	return ptr;
}

/*  Clear data unsed , clr to 0 of checksum and make the checksum pass simply.
	If any order(NOT hedge records) is totally cleared incidently,
	BUT this has no further impact if we ignor this order,
	user will notice this change from display UI.
*/
void _1clearOrderData (WORD orderID)
{
	char	strategyNo[20];
	int		index;
	int		j=0;

	readElementOrder_tsk_1(stkOrder_data_arry[orderID], strategyNo, 7);														// 策略号
	if (strategyNo[0] == 'v' && strategyNo[1] == 't')
	{
		for (index = 0; index < (sizeof(stkHedge_record)/sizeof(stkHedge_record[0])); index++)
		{
			if (strcmp(stkHedge_record[index].strategyNo, strategyNo) == 0)
			{
				//memset(&stkHedge_record[index].strategyNo[0], 0, sizeof(stkHedge_record[0]));								// clear hedge history
				for (j=index+1; j<(sizeof(stkHedge_record)/sizeof(stkHedge_record[0])); j++)								// find blank area or out of data area
				{
					if (stkHedge_record[j].strategyNo[0] != 'v' || stkHedge_record[j].strategyNo[1] != 't' || (stkHedge_record[j].st.wMonth == 0))	// not saved in file
						break;
				}
				memcpy(&stkHedge_record [index].strategyNo[0], &stkHedge_record [index+1].strategyNo[0], sizeof(stkHedge_record [0])*(j-1-index));
				memcpy(&stkHedge_record1[index].strategyNo[0], &stkHedge_record1[index+1].strategyNo[0], sizeof(stkHedge_record1[0])*(j-1-index));
				memcpy(&stkHedge_record2[index].strategyNo[0], &stkHedge_record2[index+1].strategyNo[0], sizeof(stkHedge_record2[0])*(j-1-index));
				j--;
				for (; j<(sizeof(stkHedge_record)/sizeof(stkHedge_record[0])); j++)
				{
					memset(&stkHedge_record [j].strategyNo[0], 0, sizeof(stkHedge_record [0]));								// clear temp data which are not stored in file
					memset(&stkHedge_record1[j].strategyNo[0], 0, sizeof(stkHedge_record1[0]));
					memset(&stkHedge_record2[j].strategyNo[0], 0, sizeof(stkHedge_record2[0]));
				}
				memset(hedge_display_buffer, 0, sizeof(hedge_display_buffer));
				hedge_display_No	= 0;
				hedge_display_index	= 0;
			}
		}
	}

	memcpy(stkOrder_data_arry [orderID], stkOrder_data_arry [orderID+1], (19-orderID)*sizeof(stkOrder_data_arry [0]));		// move 1 data forward and clr not used
	memcpy(stkOrder_data_arry1[orderID], stkOrder_data_arry1[orderID+1], (19-orderID)*sizeof(stkOrder_data_arry1[0]));
	memcpy(stkOrder_data_arry2[orderID], stkOrder_data_arry2[orderID+1], (19-orderID)*sizeof(stkOrder_data_arry2[0]));
	index_order--;
	memset(stkOrder_data_arry [index_order], 0, (20-index_order)*sizeof(stkOrder_data_arry [0]));							// clear data unsed, checksum is clear too
	memset(stkOrder_data_arry1[index_order], 0, (20-index_order)*sizeof(stkOrder_data_arry1[0]));							// clear data unsed
	memset(stkOrder_data_arry2[index_order], 0, (20-index_order)*sizeof(stkOrder_data_arry2[0]));							// !0xff, clear last one
	for (int i = orderID; i < index_order; i++)
	{
		stkOrder_data_arry [i][0]	= (i/10) + '0';
		stkOrder_data_arry [i][1]	= (i%10) + '0';
		stkOrder_data_arry1[i][0]	= (i/10) + '0';
		stkOrder_data_arry1[i][1]	= (i%10) + '0';
		stkOrder_data_arry2[i][0]	= 0xff - (unsigned char)stkOrder_data_arry1[i][0];
		stkOrder_data_arry2[i][1]	= 0xff - (unsigned char)stkOrder_data_arry1[i][1];
	}

	memset(stkPrice_raw_x1000	[orderID], 	0, sizeof(stkPrice_raw_x1000	[0]));											// clr other related run-time variables
	memset(stkPrice_data_15s	[orderID], 	0, sizeof(stkPrice_data_15s		[0]));
	memset(stkPrice_data_60s	[orderID], 	0, sizeof(stkPrice_data_60s		[0]));
	memset(stkPrice_data_5F		[orderID], 	0, sizeof(stkPrice_data_5F		[0]));
	memset(stkPrice_up_spd_x15s	[orderID], 	0, sizeof(stkPrice_up_spd_x15s	[0]));
	memset(stkPrice_up_acc_x15s	[orderID], 	0, sizeof(stkPrice_up_acc_x15s	[0]));
	memset(stkPrice_up_spd_x1F	[orderID], 	0, sizeof(stkPrice_up_spd_x1F	[0]));
	memset(stkPrice_up_acc_x1F	[orderID], 	0, sizeof(stkPrice_up_acc_x1F	[0]));
	memset(stkPrice_up_spd_x5F	[orderID], 	0, sizeof(stkPrice_up_spd_x5F	[0]));
	memset(&stkMovingStatus		[orderID], 	0, sizeof(stkMovingStatus		[0]));
	memset(&stkMovingState		[orderID], 	0, sizeof(stkMovingState		[0]));
	stkHedge_priceDelta			[orderID]	= 0;
	stkHedge_tmrDn				[orderID]	= 0;
}

BOOL saveErrLoglist (char *str)
{
	FILE		*fp=NULL;
	SYSTEMTIME  st;


	if (errCnt >= 100)		return FALSE;
	if (strlen(str)>= 64)	return FALSE;


	strcpy(&errlist[errCnt][0], str);
	int len		= strlen(errlist[errCnt]);
	GetLocalTime(&st);
	errlist[errCnt][len++]	= st.wHour/10 	+'0';
	errlist[errCnt][len++]	= st.wHour%10 	+'0';
	errlist[errCnt][len++]	= ':';
	errlist[errCnt][len++]	= st.wMinute/10 +'0';
	errlist[errCnt][len++]	= st.wMinute%10 +'0';
	errlist[errCnt][len++]	= ':';
	errlist[errCnt][len++]	= st.wSecond/10 +'0';
	errlist[errCnt][len++]	= st.wSecond%10 +'0';
	errlist[errCnt][len++]	= 13;
	errlist[errCnt][len++]	= 10;
	errlist[errCnt][len++]	= 0;
	errCnt++;

	if (fp = fopen(getFileAndDirctory("log.txt"), "wb"))
	{
		fwrite(errlist, 1, sizeof(errlist), fp);
		fclose(fp);
		fp	= NULL;
		return TRUE;
	}

	fp	= NULL;
	return FALSE;
}

BOOL _1saveOrderlist (void)
{
	BOOL	result		= TRUE;
	FILE	*fp			= NULL;
	int		cnt_retry	= 0;
	int		cnt_wrLoop	= 0;
	char 	backup_buf[1024*(ORDER_FILE_SZ_KB)];

	////////////////step1: read orignal data from file before writting..  //////////////
	for (cnt_retry = 0; cnt_retry < 3; cnt_retry++)
	{
		if (fp = fopen(getFileAndDirctory("order.bin"), "rb"))
		{
			memset(backup_buf, 0, sizeof(backup_buf));
			fread (backup_buf, 1, sizeof(backup_buf), fp);
			fclose(fp);
			break;
		}
		Sleep(100);
	}
	fp	= NULL;
	if (cnt_retry >= 3)
		return FALSE;


	////step2.1: update write buffer, with order data checksum OK or data with Zeros.
	for (int i = 0; i < sizeof(stkOrder_data_arry)/sizeof(stkOrder_data_arry[0]); i++)
	{
		unsigned char	checksum;
		int				len;
		int				offset;
		unsigned char	*ptr;

		checksum	= 0;
		offset		= i*sizeof(stkOrder_data_arry[0]);
		ptr			= (unsigned char *)&stkOrder_data_arry[i][0];
		len			= strlen(stkOrder_data_arry[i]);
		if (len == 0 || stkOrder_data_arry[i][len-2] != ',')											// check if blank first, and then if checksum is Zero
			len	+= 1;																					// checksum is 0
		len			= (len > sizeof(stkOrder_data_arry[0]) ? sizeof(stkOrder_data_arry[0]) : len);		// limit the range
		for (int k = 2; k < len-1; k++)	checksum	+= (unsigned char)stkOrder_data_arry[i][k];			// 除了序号以外的设定数据校验码, last byte for checksum
		if (checksum == (unsigned char)stkOrder_data_arry[i][len-1])									// all Zeros or checksum ok, update into buffer
			memcpy(backup_buf+offset, ptr, sizeof(stkOrder_data_arry[0]));
	}

	////step2.2: update write buffer, with hedge data checksum OK or data with Zeros.
	for (i = 0; i < sizeof(stkHedge_record)/sizeof(stkHedge_record[0]); i++)
	{
		unsigned int	checksum;
		unsigned int	checksum1;
		int				offset;
		unsigned char	*ptr;

		offset		= sizeof(stkOrder_data_arry) + i*sizeof(stkHedge_record[0]);
		ptr			= (unsigned char *)&stkHedge_record[i].strategyNo[0];
		checksum	= 0;
		for (int k = 0; k < (int)((unsigned long)&stkHedge_record[0].checksum - (unsigned long)&stkHedge_record[0].strategyNo[0]); k++)
			checksum	+= (unsigned int)*(ptr+k);
		if (checksum == stkHedge_record[i].checksum)													// check on run-time data
		{
			ptr			= (unsigned char *)&stkHedge_record1[i].strategyNo[0];
			checksum1	= 0;
			for (k = 0; k < (int)((unsigned long)&stkHedge_record[0].checksum - (unsigned long)&stkHedge_record[0].strategyNo[0]); k++)
				checksum1	+= (unsigned int)*(ptr+k);
			if (checksum1 == stkHedge_record1[i].checksum && checksum == checksum1)						// check on backup data 1
				memcpy(backup_buf+offset, ptr, sizeof(stkHedge_record[0]));								// both Zeros or checksum ok , update into buffer (data coherence check)
		}
	}


	while (1)
	{
		int	f_writeOK;

		////step3.1: write to file
		f_writeOK	= 0;
		result		= TRUE;
		for (cnt_retry = 0; cnt_retry < 3; cnt_retry++)
		{
			if (fp = fopen(getFileAndDirctory("order.bin"), "wb"))
			{
				strcpy(gSysConfig.softwareVer, softwareVersion);
				GetLocalTime(&gSysConfig.st);
				memcpy(backup_buf+1024*(ORDER_FILE_SZ_KB-1), &gSysConfig, sizeof(gSysConfig));			// save the configuration data
				fwrite(backup_buf, 1, sizeof(backup_buf), fp);
				fclose(fp);
				break;
			}
			Sleep(100);
		}
		fp	= NULL;
		if (cnt_retry >= 3)
			return FALSE;


		////step3.2 read file data back, compare with buffer to comfirm correctly written
		for (cnt_retry = 0; cnt_retry < 3; cnt_retry++)
		{
			char 	temp_buf[1024*(ORDER_FILE_SZ_KB)];

			if (fp = fopen(getFileAndDirctory("order.bin"), "rb"))
			{
				memset(temp_buf, 0, sizeof(temp_buf));
				fread (temp_buf, 1, sizeof(temp_buf), fp);
				fclose(fp);
				if (memcmp(backup_buf, temp_buf, sizeof(backup_buf)) == 0)
					f_writeOK	= 1;
				break;
			}
			Sleep(100);
		}
		fp	= NULL;
		if (f_writeOK)	break;
		if (cnt_retry >= 3 || ++cnt_wrLoop >= 3)
			return FALSE;
	}


	fp	= NULL;
	return result;
}

BOOL _1uploadOrderlist (void)
{
	BOOL	result	= TRUE;
	FILE	*fp		= NULL;


	f_order_enable	= 0;
	index_order		= 0;

	if (fp = fopen(getFileAndDirctory("order.bin"), "rb"))
	{
		char		temp_buf[1024*(ORDER_FILE_SZ_KB)];
		int			k;
		SYSTEMTIME	st;


		memset(temp_buf, 0, sizeof(temp_buf));
		fread (temp_buf, 1, sizeof(temp_buf), fp);
		memcpy(stkOrder_data_arry[0], 	temp_buf, 							sizeof(stkOrder_data_arry));
		memcpy(&stkHedge_record[0], 	temp_buf+sizeof(stkOrder_data_arry),sizeof(stkHedge_record));
		memcpy(&gSysConfig, temp_buf+1024*(ORDER_FILE_SZ_KB-1), sizeof(gSysConfig));
		GetLocalTime(&st);

		for (int i = 0; i < sizeof(stkHedge_record)/sizeof(stkHedge_record[0]); i++)
		{
			unsigned int	checksum=0;
			unsigned char	*ptr;

			ptr		= (unsigned char *)&stkHedge_record[i].strategyNo[0];
			for (k = 0; k < (int)((unsigned long)&stkHedge_record[0].checksum - (unsigned long)&stkHedge_record[0].strategyNo[0]); k++)
				checksum	+= (unsigned int)*(ptr+k);
			if (checksum != stkHedge_record[i].checksum)	memset(&stkHedge_record[i].strategyNo[0], 0, sizeof(stkHedge_record[0]));
			else if (*ptr == 'v' && stkHedge_record[i].st.wDay != st.wDay)		// new day. re-calculate max trade number
			{
				stkHedge_record[i].max_to_sel_cnt[0]	= (int)(stkHedge_record[i].max_to_buy_cnt[0]) - stkHedge_record[i].net_buy_cnt;
				stkHedge_record[i].max_to_sel_cnt[1]	= (int)(stkHedge_record[i].max_to_buy_cnt[0]) + stkHedge_record[i].net_buy_cnt;
				if (stkHedge_record[i].max_to_buy_cnt[0] == 0)					// initial quantity is zero
				{
					if (stkHedge_record[i].net_buy_cnt > 0)	stkHedge_record[i].max_to_sel_cnt[0]	= 0;
					else									stkHedge_record[i].max_to_sel_cnt[0]	= 1;
				}
				checksum	= 0;												// checksum re-calculation upon sell count update
				for (k = 0; k < (int)((unsigned long)&stkHedge_record[0].checksum - (unsigned long)&stkHedge_record[0].strategyNo[0]); k++)
					checksum	+= (unsigned int)*(ptr+k);
				stkHedge_record[i].checksum		= checksum;
			}
			////////////////////
			//if (checksum != 0)
			//{
			//	checksum	= 0;
			//	ptr		= (unsigned char *)&stkHedge_record[i].strategyNo[0];
			//	for (k = 0; k < ((unsigned int)&stkHedge_record[0].checksum - (unsigned int)&stkHedge_record[0].strategyNo[0]); k++)
			//		checksum	+= (unsigned int)*(ptr+k);
			//	stkHedge_record[i].checksum		= checksum;
			//}
			////////////////////
		}

	 	for (index_order = 0; index_order < 20; index_order++)
		{
			if (stkOrder_data_arry[index_order][0] < '0'	||			// check on ID,
				stkOrder_data_arry[index_order][0] > '2'	||
				stkOrder_data_arry[index_order][1] < '0'	||
				stkOrder_data_arry[index_order][1] > '9'	||
				stkOrder_data_arry[index_order][2] != ','	||			// ',' check
				stkOrder_data_arry[index_order][3] < '0'	||			// 6 digital numbers of stock code
				stkOrder_data_arry[index_order][3] > '9'	||
				stkOrder_data_arry[index_order][4] < '0'	||
				stkOrder_data_arry[index_order][4] > '9'	||
				stkOrder_data_arry[index_order][5] < '0'	||
				stkOrder_data_arry[index_order][5] > '9'	||
				stkOrder_data_arry[index_order][6] < '0'	||
				stkOrder_data_arry[index_order][6] > '9'	||
				stkOrder_data_arry[index_order][7] < '0'	||
				stkOrder_data_arry[index_order][7] > '9'	||
				stkOrder_data_arry[index_order][8] < '0'	||
				stkOrder_data_arry[index_order][8] > '9'	||
				stkOrder_data_arry[index_order][9] != ','				// ',' check
			)
			{	stkOrder_data_arry[index_order][0]	= 0;	break;	}
			else if (stkOrder_data_arry[index_order][0] != 0)			// not a blank area
			{
				unsigned char	checksum=0;
				int				len;

				len		= strlen(stkOrder_data_arry[index_order]);
				if (stkOrder_data_arry[index_order][len-2] != ',')
					len	+= 1;										// checksum is 0
				len		= (len > sizeof(stkOrder_data_arry[0])-1 ? sizeof(stkOrder_data_arry[0])-1 : len);			// limit the range
				for (int i = 2; i < len-1; i++)	checksum	+= (unsigned char)stkOrder_data_arry[index_order][i];	// 除了序号以外的设定数据校验码
				if (checksum != (unsigned char)stkOrder_data_arry[index_order][len-1])
				{
					cout << "校验错误, 请检查订单文件: order.bin";
					result	= FALSE;
				}
			}
		}
		fclose(fp);
	}
	else
	{
		cout << "找不到订单文件, order.bin";
		cout << getFileAndDirctory("order.bin");
		result	= FALSE;
	}
	/////////////////////////
	//saveOrderlist();
	/////////////////////////
	if (result != FALSE)
	{
		memcpy(stkOrder_data_arry1, stkOrder_data_arry, sizeof(stkOrder_data_arry));		// backup data 1
		memcpy(stkHedge_record1, 	stkHedge_record, 	sizeof(stkHedge_record));
		unsigned char	*pch;
		unsigned char	*pchdest;

		pch		= (unsigned char *)stkOrder_data_arry1;
		pchdest	= (unsigned char *)stkOrder_data_arry2;
		for (int i=0; i < sizeof(stkOrder_data_arry2); i++)
			*pchdest++	= (0xff - *pch++);													// backup data 2, mirror , sum = 0xff
		pch		= (unsigned char *)stkHedge_record1;
		pchdest	= (unsigned char *)stkHedge_record2;
		for (i=0; i < sizeof(stkHedge_record1); i++)
			*pchdest++	= (0xff - *pch++);
	}

	fp	= NULL;
	return result;
}

char* dword_to_string_devideBy_1000(DWORD dw)			// no checking on the dword data As it's created internally.
{
	WORD	i=0;
	WORD	len=0;
	char	buf[20];
	DWORD	dwLow;										// low word of dw double word
	DWORD	dwHi;										// high word of dw double word


	dwHi	= (dw/1000);
	dwLow	= (dw%1000);

	// lower part with 3 digital numbers
	memset(buf,0,sizeof(buf));
	buf[0]	= (dwLow		% 10)	+ '0';
	buf[1]	= ((dwLow/10)	% 10)	+ '0';
	buf[2]	= ((dwLow/100)	% 10)	+ '0';
	buf[3]	= '.';
	i		= 4;

	// higher part
	if (dwHi == 0)
		buf[i++]	= '0';
	else
	{
		while (dwHi > 0)
		{
			buf[i++]	= (dwHi % 10) + '0';
			dwHi		= dwHi/10;
		}
	}
	buf[i++]	= 0;		// string ends.

	// reverse the low-high position.
	len		= strlen(buf);
	for (i=0; i<len; i++)
		gTempStr[i]	= buf[len-1-i];
	gTempStr[i]	= 0;

	return gTempStr;
}

DWORD char_to_dword_multi_1000(char *ptr)
{
	WORD	i;
	WORD	len;
	DWORD	num_int=0;
	DWORD	num1_int=0;


	len		= strlen(ptr);
	// '0'~'9' and '.' check, any other characters is not allowed!
	for (i = 0; i < len; i++)
		if (*(ptr+i) != '.' && (*(ptr+i) < '0' || *(ptr+i) > '9'))
			return 0;


	for (i = 0; i < len; i++)
	{
		if (*(ptr+i) == '.')
			break;
		else
			num_int	= 10 * num_int + (*(ptr+i)-'0');
	}
	num_int	= num_int*1000;

	/* 有小数点, 最多3位，多余舍弃 */
	if (i < len)
	{
		i++;		// .1
		if (*(ptr+i)>= '0' && *(ptr+i)<= '9')
			num1_int	+= 100*(*(ptr+i)-'0');
		else
			return (num_int+num1_int);

		i++;		// .12
		if (*(ptr+i)>= '0' && *(ptr+i)<= '9')
			num1_int	+= 10*(*(ptr+i)-'0');
		else
			return (num_int+num1_int);

		i++;		// .123
		if (*(ptr+i)>= '0' && *(ptr+i)<= '9')
			num1_int	+= (*(ptr+i)-'0');
		else
			return (num_int+num1_int);
	}

	return (num_int+num1_int);
}


float char_to_float(char *ptr)
{
	WORD	i;
	WORD	len;
	int		num_int=0;
	int		num1_int=0;
	int		num2_int=1;


	len		= strlen(ptr);
	// '0'~'9' and '.' check, any other characters is not allowed!
	for (i = 0; i < len; i++)
		if (*(ptr+i) != '.' && (*(ptr+i) < '0' || *(ptr+i) > '9'))
			return -1.0;


	for (i = 0; i < len; i++)
	{
		if (*ptr == '.')
		{
			i++;
			ptr++;
			break;
		}
		else if (*ptr >= '0' && *ptr <= '9')
			num_int	= 10 * num_int + ((*ptr++)-'0');
		else
			return ((float)num_int + ((float)num1_int)/num2_int);
	}
	for (; i < len; i++)
	{
		if (*ptr >= '0' && *ptr <= '9')
		{
			num1_int	= 10 * num1_int + ((*ptr++)-'0');
			num2_int	= num2_int * 10;
		}
		else
			break;
	}

	return ((float)num_int + ((float)num1_int)/num2_int);
}

#if (TDX_IS_AVAILABLE == 1)
void writeDLL_file(char *gpdm)
{
	unsigned short	a3	= 0x55E;
	unsigned short	len	=0;
	int				jj	=0;
	char			result[20];
	char			in_1357[20];


	memset(result, 0, sizeof(result));		// 字符串结尾 0 OK
	for (int i = 0; i < 20;)
	{
		in_1357[jj]	= gpdm[i];
		i	= i + 2;						// 奇数位加密
		jj++;

		if (gpdm[i] == 0)
		{
			in_1357[jj]	= 0;
			break;
		}
	}


	for (i = 0; i < jj; i++)
	{
		bool next = true;

		int a = in_1357[i];
		int b = a3 >> 0x8;
		int c = a ^ b;
		a3 = (unsigned short)(0x207F * (a3 + c) - 0x523D);

		for (int j = 65; j < 91 && next; j++)
		{
			for (int k = 90; k >= 65 && next; k--)
			{
				int temp = (1755 + c - k);
				if (temp % 26 == 0 && temp / 26 == j)
				{
					result[i*2+0]	= j;
					result[i*2+1]	= k;

					next = false;
				}
			}
		}
	}


	// 修改加密账户登录码
	char	*pread;
	size_t 	re=0;
	FILE	*pfile=NULL;

	pfile	= fopen(getFileAndDirctory("trade.dll"),"rb");		// 打开文件，返回文件操作符
	if (pfile)
	{
		fseek(pfile,0,SEEK_END);								// 将文件内部的指针指向文件末尾
		long lsize	= ftell(pfile);								// 获取文件长度，（得到文件位置指针当前位置相对于文件首的偏移字节数）
		rewind(pfile);											// 将文件内部的指针重新指向一个流的开头
		pread	= (char *) malloc(lsize*sizeof(char)+1);		// 申请内存空间，lsize*sizeof(char)是为了更严谨，16位上char占一个字符，其他机器上可能变化
																// 用malloc申请的内存是没有初始值的，如果不赋值会导致写入的时候找不到结束标志符而出现内存比实际申请值大，写入数据后面跟随乱码的情况
		memset(pread, 0, lsize*sizeof(char)+1);					// 将内存空间都赋值为‘\0’
		re	= fread(pread,1,lsize,pfile);						// 将pfile中内容读入pread指向内存中
		i	= 0;
		if (memcmp(&pread[0x1148a9+i], &result[i], 2*jj+1))				// 密码不对应，需要更新文件
		{
			for (i=0; i<2*jj+1; i++)									// +1, 包括字符串结束符, 防止尾部残留字符
			{
				pread[0x1148a9+i] = result[i];							// 缓存 修改加密账户登录码, start address for code : 0x1148a9
			}
			fclose(pfile);

			us_Delay(100000);
			pfile	= fopen(getFileAndDirctory("trade.dll"),"wb");		// 写模式二进制模式重新打开文件
			if (pfile)
			{
				fwrite(pread,1,lsize,pfile);
				fclose(pfile);
				cout<< "奇数位加密并写入文件成功！！！";
			}
			else
				cout<< "奇数位加密文件写入失败！！！";
		}
		else
			fclose(pfile);

		free(pread);													// 释放内存
		pread	= NULL;													// 指针不再使用，一定要“删除”，防止产生野指针
	}


	pfile	= NULL;
	return;
}
#endif/* #if (TDX_IS_AVAILABLE == 1) */

char * getFileAndDirctory (char *p)
{
	memset					(buf_filedirectory, 0, sizeof(buf_filedirectory));
	GetModuleFileNameA		(NULL, buf_filedirectory, sizeof(buf_filedirectory)-200);
	string	strFileName		= buf_filedirectory;
    size_t	slashIndex		= strFileName.rfind('\\');

	buf_filedirectory[slashIndex+1]	= 0;								// 删掉本程序名，只保留路径
	strcat (buf_filedirectory, p);

	return buf_filedirectory;
}

void gotoxy(int x,int y)
{
	COORD	pos;
	pos.X	= x;
	pos.Y	= y;
//	SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), pos);		// 设置控制台光标位置 标准输出的句柄
	SetConsoleCursorPosition(ghConsoleOut, pos);		// 设置控制台光标位置 标准输出的句柄
}

void us_Delay(ULONG ulMicroSeconds)
{
    LARGE_INTEGER	timeStop;
    LARGE_INTEGER	timeStart;
    LARGE_INTEGER	Freq;
    LONGLONG		ulTimeToWait;

    if (!QueryPerformanceFrequency (&Freq ))	return;
    QueryPerformanceCounter ( &timeStart );
    ulTimeToWait	= Freq.QuadPart * ulMicroSeconds / 1000 / 1000;
    timeStop		= timeStart;
    while ((timeStop.QuadPart - timeStart.QuadPart) < ulTimeToWait)
        QueryPerformanceCounter (&timeStop);
}

//一共有16种文字颜色，16种背景颜色，组合有256种。传入的值应当小于256
BOOL SetConsoleColor(WORD wAttributes)
{
	BOOL bResult = SetConsoleTextAttribute(ghConsoleOut, wAttributes);
	return bResult;
}

void clrscr(void) {
	//控制台窗口信息类型 存有缓冲区大小 当前光标位置 窗口显示大小和位置等信息
	CONSOLE_SCREEN_BUFFER_INFO	csbiInfo;
	COORD	home = {0, 0};
	DWORD	dummy;

	GetConsoleScreenBufferInfo(ghConsoleOut, &csbiInfo);													// 获取窗口信息
	FillConsoleOutputCharacter(ghConsoleOut, ' ', csbiInfo.dwSize.X * csbiInfo.dwSize.Y, home, &dummy);		// 向窗口填充字符 此处填入' ' 空格用于清屏
	csbiInfo.dwCursorPosition.X = 0;																		// 以下为窗口信息类中当前光标位置的设置
	csbiInfo.dwCursorPosition.Y = 0;
	SetConsoleCursorPosition(ghConsoleOut, csbiInfo.dwCursorPosition);										// 设置当前句柄光标位置
}

void init_display_double_buffer(void)
{
	ghConsoleOut	= GetStdHandle(STD_OUTPUT_HANDLE);		//获取默认标准显示缓冲区句柄
	ghConsoleOutBuf	= CreateConsoleScreenBuffer(			//创建新的缓冲区
		GENERIC_READ | GENERIC_WRITE,
		FILE_SHARE_READ | FILE_SHARE_WRITE,
		NULL,
		CONSOLE_TEXTMODE_BUFFER,
		NULL
	);

	//SetConsoleActiveScreenBuffer(ghConsoleOutBuf);		//设置新的缓冲区为活动显示缓冲
	CONSOLE_CURSOR_INFO cci;
	cci.bVisible	= 0;									//隐藏两个缓冲区的光标
	cci.dwSize		= 1;
	SetConsoleCursorInfo(ghConsoleOut, &cci);
	SetConsoleCursorInfo(ghConsoleOutBuf, &cci);
}

void proc_display_double_buffer(void)						//双缓冲处理显示
{
	COORD	coord={0,0};
	DWORD	bytes= 0;
	char	data[4000];

	ReadConsoleOutputCharacterA	(ghConsoleOut, 		data, sizeof(data), coord, &bytes);
	WriteConsoleOutputCharacterA(ghConsoleOutBuf,	data, sizeof(data), coord, &bytes);
}

void stock_bs_voice_play (int bs, const char *stkcode, int qua, const char *price)
{
	DWORD	Quantity = (DWORD)qua;

	if (Quantity >= 100)
	{
		WORD	len;

		voiceStr[0]	= 0;
		if (bs == 1)	strcat (voiceStr, "卖出");
		else			strcat (voiceStr, "买入");
						strcat (voiceStr, stkcode);

		if (Quantity >= 100000)		Quantity	= 90000;
		if (Quantity >= 10000)
		{
			len	= strlen(voiceStr);
			voiceStr[len]	= (Quantity/10000) + '0';
			voiceStr[len+1]	= 0;
			strcat (voiceStr, "万");
			Quantity	= (Quantity%10000);
		}

		if (Quantity >= 1000)
		{
			len	= strlen(voiceStr);
			voiceStr[len]	= (Quantity/1000) + '0';
			voiceStr[len+1]	= 0;
			strcat (voiceStr, "千");
			Quantity	= (Quantity%1000);
		}

		if (Quantity >= 100)
		{
			len	= strlen(voiceStr);
			voiceStr[len]	= (Quantity/100) + '0';
			voiceStr[len+1]	= 0;
			strcat (voiceStr, "百");
		}
		strcat (voiceStr, "股，");
		strcat (voiceStr, "委托价");
		strcat (voiceStr, price);
		strcat (voiceStr, "元");
		string_to_MultiByte(wsz, voiceStr);
		F_isXML				= 0;
		tmrVoice_count_down	= 30;
	}
}

void string_to_MultiByte (WCHAR *dest, char *str)
{
	int len,lenw;

	len			= strlen(str);
	lenw		=	MultiByteToWideChar(CP_ACP,0, str, len, NULL, 0);
					MultiByteToWideChar(CP_ACP,0, str, len, dest, lenw);
	dest[lenw]	= 0;
}

void display_order_list(void)
{
	for (int i = 0; i < index_order; i++)
	{
		if (stkOrder_data_arry[i][0] >= '0' &&
			stkOrder_data_arry[i][0] <= '9' &&
			stkOrder_data_arry[i][1] >= '0' &&
			stkOrder_data_arry[i][1] <= '9'		)
		{
			char	buf[20];
			char	buf_vtx[20];
			char	buf_dis[100];
			DWORD	dw;
			BYTE	slen;
			int	 	n=2;

			buf_vtx[1]	= 0;
			readElementOrder_tsk_1(stkOrder_data_arry[i], buf_vtx, 7);			// 策略号

			memset(buf_dis, ' ', sizeof(buf_dis));
			readElementOrder_tsk_1(stkOrder_data_arry[i], buf, 0);				// 编号
			memcpy(buf_dis, buf, 2);
			buf_dis[n++]	= ' ';

			readElementOrder_tsk_1(stkOrder_data_arry[i], buf, 1);				// 股票代码/名称
			slen	= strlen(buf);
			memcpy(buf_dis+n, buf, 6);
			n	= 9;
			for (int j=0; j<sizeof(stkPrice_data_arry)/sizeof(stkPrice_data_arry[0]); j++)
			{
				char	temp_buf[10];
				readElementOrder_tsk_1(stkPrice_data_arry[j], temp_buf, 10);	// get stock code in price arry, and then get name of stock
				if (temp_buf[0] == 0)	break;
				if (!strcmp(temp_buf, buf))
				{
					readElementOrder_tsk_1(stkPrice_data_arry[j], buf, 0);		// 股票名称
					memcpy(buf_dis+3, buf, strlen(buf));						// 50ETF 少于8个char
					n	= 11;
				}
			}
			buf_dis[n++]	= ' ';

			readElementOrder_tsk_1(stkOrder_data_arry[i], buf, 2);				// 委托数量
			dw	= char_to_dword_multi_1000(buf);
			slen	= strlen(buf);
			slen	= (slen > 7 ? 7 : slen);
			memcpy(buf_dis+n+(7-slen), buf, slen);
			n	+= 7;
			if (buf_vtx[1] == 't' && dw > 50000)	buf_dis[n++]	= 12;		// note: unsigned long 范围43亿/1000 430万资金量限制
			else									buf_dis[n++]	= ' ';

			readElementOrder_tsk_1(stkOrder_data_arry[i], buf, 3);				// 基础价
			slen	= strlen(buf);
			if (buf[slen-1] == '0' && strchr(buf,'.') != NULL)
				if (buf[slen-2] != '.')		slen -= 1;							// 末尾数字为0
			slen	= (slen > 6 ? 6 : slen);
			memcpy(buf_dis+n+(6-slen), buf, slen);
			n	+= 6;
			buf_dis[n++]	= ' ';
			buf_dis[n++]	= ' ';

			// vtx + 小数点 => 百分比显示  0.015 => 1.5%
			readElementOrder_tsk_1(stkOrder_data_arry[i], buf, 4);				// 差价
			dw	= char_to_dword_multi_1000(buf);
			if (buf_vtx[1] == 't' && dw > 0 && dw < 1000)						// 对冲套利时差价百分比显示
			{
				buf_dis[n++]	= ((dw/100) > 0 ? (dw/100 + '0') : ' ');
				dw	= (dw%100);
				buf_dis[n++]	= ((dw/10)  > 0 ? (dw/10  + '0') : '0');
				buf_dis[n++]	= '.';
				buf_dis[n++]	= (dw%10) + '0';
				buf_dis[n++]	= '%';
			}
			else if (buf_vtx[1] == 't')											// stock b
			{
				for (int j=0; j<sizeof(stkHedge_record)/sizeof(stkHedge_record[0]); j++)
				{
					if (!strcmp(stkHedge_record[j].strategyNo, buf_vtx))
					{
						if (stkHedge_record[j].net_buy_cnt >= 0)	{							buf_dis[n+3]	= (char)('0' + stkHedge_record[j].net_buy_cnt);		}
						else										{	buf_dis[n+2]	= '-';	buf_dis[n+3]	= (char)('0' + (0-stkHedge_record[j].net_buy_cnt));	}
						if 		(stkHedge_record[j].sell_b == 0)	{	buf_dis[n+4]	= 'B';	}
						else if (stkHedge_record[j].sell_b == 1)	{	buf_dis[n+4]	= 'S';	}
						n	+= 5;
						break;
					}
				}
			}
			else
			{
				slen	= strlen(buf);
				if (buf[slen-1] == '0' && strchr(buf,'.') != NULL)
					if (buf[slen-2] != '.')		slen -= 1;						// 末尾数字为0
				slen	= (slen > 5 ? 5 : slen);
				memcpy(buf_dis+n+(5-slen), buf, slen);
				n	+= 5;
			}
			buf_dis[n++]	= ' ';


			readElementOrder_tsk_1(stkOrder_data_arry[i], buf, 5);				// 价上限
			slen	= strlen(buf);
			if (buf[slen-1] == '0' && strchr(buf,'.') != NULL)
				if (buf[slen-2] != '.')		slen -= 1;							// 末尾数字为0
			slen	= (slen > 6 ? 6 : slen);
			memcpy(buf_dis+n+(6-slen), buf, slen);
			n	+= 6;
			buf_dis[n++]	= ' ';

			readElementOrder_tsk_1(stkOrder_data_arry[i], buf, 6);				// 价下限
			slen	= strlen(buf);
			if (buf[slen-1] == '0' && strchr(buf,'.') != NULL)
				if (buf[slen-2] != '.')		slen -= 1;							// 末尾数字为0
			slen	= (slen > 6 ? 6 : slen);
			memcpy(buf_dis+n+(6-slen), buf, slen);
			n	+= 6;
			buf_dis[n++]	= ' ';
			buf_dis[n++]	= ' ';

			readElementOrder_tsk_1(stkOrder_data_arry[i], buf, 7);				// 策略号
			slen	= strlen(buf);
			slen	= (slen > 3 ? 3 : slen);
			memcpy(buf_dis+n+(3-slen), buf, slen);
			n	+= 3;
			buf_dis[n++]	= ' ';

			readElementOrder_tsk_1(stkOrder_data_arry[i], buf, 8);				// 上次成交价
			slen	= strlen(buf);
			if (buf[slen-1] == '0' && strchr(buf,'.') != NULL)
				if (buf[slen-2] != '.')		slen -= 1;							// 末尾数字为0
			slen	= (slen > 6 ? 6 : slen);
			memcpy(buf_dis+n+(6-slen), buf, slen);
			n	+= 6;

			buf_dis[n]	= 0;
			cout<<buf_dis<<endl;
		}
	}
}

void _2main_hmi_handler (void)
{
	char 	m[80];
	char	datebuf[23];
	WORD	i=0;


	while (f_keyDn == 1)
	{
		CONSOLE_CURSOR_INFO cci;
		cci.bVisible	= 1;						//光标设置可见
		cci.dwSize		= 1;
		SetConsoleCursorInfo(ghConsoleOut, &cci);
		system	("cls");

		gotoxy (0,16);
		cout <<"==========================================================="<<endl;
		cout <<"登 录  账 号:    *****" <<&account_data.TradeAccount[4]<<endl;
		if (f_order_enable == 0xA55A00a5)
			cout<<"运 行  状 态                >>> 运行准备 ..."<<endl;
		else
			cout<<"运 行  状 态                >>> 暂 停 中 ..."<<endl;
			cout <<"==========================================================="<<endl;
		cout<<"  名称/代码  量/资金 初始价  差价   价格上下限   策略  成价"<<endl;
		cout<<" "<<endl;
		display_order_list();
		cout <<"==========================================================="<<endl;
		gotoxy (0,24+index_order);
		cout<<"> 退出               Enter"<<endl;
		cout<<"> 订单启动/停止开关 (R)un / (S)top"<<endl;
		cout<<"> 新建订单          (N/n)ew, 取消订单 (C/c)ancel + 0-19"<<endl;
		cout<<" "<<endl;
		cout<<"> 新建订单:(字母a~z,数字0~9,-,小数点,逗号间隔,不允许空格)"<<endl;
		cout<<"> n,股票代码,量/资金,初始价,差价,价格上限,价格下限,策略号"<<endl;
		cout<<"> n,601398,100,5.88,0.06,6.18,5.58,v1"<<endl;

		memset(m,0,80);
		gets(m);
		cout<<m<<endl;

		if (m[0] == 'R')
		{
			f_order_enable	= 0xa5;
			f_order_enable	|= ORDER_MASK_CODE;
			cout<<"订单启动已使能"<<endl;
			system	("pause");
			send_WeChat_message("AUTO TRADE ENABLED...");
		}
		else if (m[0] == 'S' && m[1] == 0)
		{
			f_order_enable	= 0;
			cout<<"订单启动已关闭"<<endl;
			system	("pause");
			send_WeChat_message("AUTO TRADE DISABLED...");
		}
		else if (m[0] == 'e' && m[1] == 'x' && m[2] == 'i' && m[3] == 't' && m[4] == 0)
		{
			f_exit_programm	= 0xa55a;
			cout<<"程序即将退出"<<endl;
			break;
		}
		else if ((m[0] == 'B' || m[0] == 'S') && m[1] == ',')						// B/S,600104,35.00,
		{
		#if (TDX_IS_AVAILABLE == 0)
			char	buf[10];
			char	buf_price[15];
			int		order_ok=1;
			int		retVal=0;

			if ((m[2] >= '0' && m[2] <= '9')	&&
				(m[3] >= '0' && m[3] <= '9')	&&
				(m[4] >= '0' && m[4] <= '9')	&&
				(m[5] >= '0' && m[5] <= '9')	&&
				(m[6] >= '0' && m[6] <= '9')	&&
				(m[7] >= '0' && m[7] <= '9')	&&
				(m[8] == ','))
			{
				cout<<"请检查下单测试结果,并手动撤单!!!"<<endl;
				memcpy(buf, &m[2], 6);
				buf[6]	= 0;

				memset(buf_price, 0, sizeof(buf_price));
				for (int i = 9; i < 20; i++)
				{
					if (m[i] == ',' || m[i] == 0)	break;
					else if ((m[i] >= '0' && m[i] <= '9') || (m[i] == '.'))
						buf_price[i-9]	= m[i];
					else
						order_ok	= 0;
				}

				f_order_enable	= 0xA55A00a5;
				if (order_ok == 1)
					retVal	= sendTradeAnOrder((m[0] == 'B' ? 0 : 1), buf, char_to_dword_multi_1000(buf_price), 600, 0,0,0,0,1);
				else
					cout<<"输入格式错误!"<<endl;
				f_order_enable	= 0;

				if (retVal != 0)
					cout<<"下单校验错误!"<<endl;
				else
					cout<<"下单完成,需要确认是否交易时间内或其它错误!"<<endl;
				system	("pause");
			}
		#endif
			f_keyDn		= 0;
		}
		else if (m[0] == 'w' && m[1] == 'x'&& m[2] == ',')									// wx,mm
		{
			if (m[4] >= '0' && m[4] <= '9')			gSysConfig.timer_wechat	= (m[3] - '0')*10 + (m[4] - '0');
			else if (m[3] >= '0' && m[3] <= '9')	gSysConfig.timer_wechat	= (m[3] - '0');
			else									gSysConfig.timer_wechat	= 0;
			cnt_dn_trm_WeChat	= gSysConfig.timer_wechat*60;

			if (gSysConfig.timer_wechat>0)	gSysConfig.WeChatCommEnable	= 1;
			else							gSysConfig.WeChatCommEnable	= 0;
			if (gSysConfig.WeChatCommEnable == 1)	cout<<"微信发送消息  开启"<<endl;
			else									cout<<"微信发送消息  关闭"<<endl;
			if (_1saveOrderlist() == TRUE)		{saveErrLoglist("微信设置成功");cout<<"设置保存成功"<<endl;}
			else								{saveErrLoglist("微信设置失败");cout<<"设置保存失败"<<endl;}
			system	("pause");
			if (gSysConfig.WeChatCommEnable == 1)	send_WeChat_message("WECHAT MESSAGES ENABLED...");
			f_keyDn		= 0;
		}
		else if (m[0] == 't' && m[1] == 'v' && m[2] == 't')						// tvt1,1.0,    1.0%
		{
			WORD	len	= strlen(m);

			if (m[4] == 'w' && m[5] == 't')										// tvt,wt1/0
			{
				if (m[6] == '0')		gSysConfig.hedge_no_wait	= 0;
				else if (m[6] == '1')	gSysConfig.hedge_no_wait	= 1;

				if (gSysConfig.hedge_no_wait == 1)	cout<<"对冲交易当前设置: 达到阈值即下单"<<endl;
				else								cout<<"对冲交易当前设置: 达到阈值后延时+回撤控制下单"<<endl;
				if (_1saveOrderlist() == TRUE)		{saveErrLoglist("对冲交易设置成功");cout<<"设置保存成功"<<endl;}
				else								{saveErrLoglist("对冲交易保存失败");cout<<"设置保存失败"<<endl;}
			}
			else if (m[4] == 'q' && m[5] == 't')								// tvt,qt1/0
			{
				if (m[6] == '0')		gSysConfig.hedge_optimze_quantity	= 0;
				else if (m[6] == '1')	gSysConfig.hedge_optimze_quantity	= 1;

				if (gSysConfig.hedge_optimze_quantity == 1)	cout<<"对冲交易当前设置: 交易量优化使能"<<endl;
				else										cout<<"对冲交易当前设置: 交易量优化取消"<<endl;
				if (_1saveOrderlist() == TRUE)		{saveErrLoglist("对冲交易设置成功");cout<<"设置保存成功"<<endl;}
				else								{saveErrLoglist("对冲交易保存失败");cout<<"设置保存失败"<<endl;}
			}
			else if (m[4] == 's' && m[5] == 's')								// tvt,ss1/0
			{
				if (m[6] == '0')		gSysConfig.hedge_optimze_step_sz	= 0;
				else if (m[6] == '1')	gSysConfig.hedge_optimze_step_sz	= 1;

				if (gSysConfig.hedge_optimze_step_sz == 1)	cout<<"对冲交易当前设置: 小区间震荡幅度优化使能"<<endl;
				else										cout<<"对冲交易当前设置: 小区间震荡幅度优化取消"<<endl;
				if (_1saveOrderlist() == TRUE)		{saveErrLoglist("对冲交易设置成功");cout<<"设置保存成功"<<endl;}
				else								{saveErrLoglist("对冲交易保存失败");cout<<"设置保存失败"<<endl;}
			}


			else
			{
				//if (m[5] != 'a' && m[5] != 'b')										// tvt1,a/b,    立即执行a/b操作
				//	f_test_mode	= 1;
				//else
					f_test_mode	= (f_test_mode == 0 ? 1 : 0);
				if ( f_test_mode==1 && len>3 && len<(sizeof(test_param)-1) )
				{
					memcpy(test_param, &m[1], len-1);
					test_param[len-1]	= ',';
					test_param[len]		= 0;
					cout<<"测试模式，下单时间无限制"<<test_param<<endl;
				}
				else
				{
					memset(test_param,0,sizeof(test_param));
					cout<<"已退出测试模式"<<endl;
				}
			}

			system	("pause");
			f_keyDn		= 0;
		}
		else if ((m[0] == 'n' || m[0] == 'N') && index_order < 20)
		{
			unsigned char	ch;
			WORD			len;
			WORD			cnt;
			char			mm[40];
			int				Quantity;
			float			PriceB;
			float			PriceGrid;
			float			PriceLmtHi;
			float			PriceLmtLow;
			char			strategyNo[6];


			cout<<"请确认输入无误后，按'Y/N + ENTER' 确认/取消 添加订单"<<endl;
			memset(mm,0,sizeof(mm));
			gets(mm);
			if (mm[0] != 'Y')
			{
				cout<<"订单添加取消"<<endl;
				system	("pause");
			}
			else
			{
				// input correction check
				cnt	= 0;
				len	= strlen(m);
				for (i = 1; i < len; i++)															// n is not take into account
				{
					if (m[i] == ',')	cnt++;
					if (cnt < 7)
					{
						if ((m[i] != ',') && (m[i] != '.') && (m[i] != '-') && (m[i] < '0' || m[i] > '9'))	break;	// input character not good, stop checking.
					}
				}
				if (cnt < 7)	memset(m,0,len);													// data not good or not enough, mark it invalid

				stkOrder_data_arry[index_order][0]	= index_order/10 + '0';							// valid number
				stkOrder_data_arry[index_order][1]	= index_order%10 + '0';							// valid number
				memcpy(&stkOrder_data_arry[index_order][2], &m[1],sizeof(stkOrder_data_arry[0])-2);	// get rid of 'n'
				stkOrder_data_arry[index_order][79]	= 0;											// force to add \0 to end of array in case m[] is too long
				len	= strlen(stkOrder_data_arry[index_order]);
				stkOrder_data_arry[index_order][len]	= ',';										// add ','
				readElementOrder_tsk_1(m, &stkOrder_data_arry[index_order][len+1], 3);				// ,and read base price 3 as last price and \0 added to tail
				len	= strlen(stkOrder_data_arry[index_order]);
				stkOrder_data_arry[index_order][len]	= ',';										// ,
				ch	= 0;
				for (i = 2; i <= len; i++)															// 除了序号以外的设定数据校验码
					ch	+= (unsigned char)stkOrder_data_arry[index_order][i];
				*((unsigned char *)&stkOrder_data_arry[index_order][len+1])	= ch;					// checksum
				stkOrder_data_arry[index_order][len+2]	= 0;										// "\0"

				//"0: 编号,1:代码, 2:委托量, 3:基础价, 4:差价, 5:/6:价上下限, 7:策略号, 8: 上次成交价, 9: checksum \0"
				// use "datebuf" as temp variable
				readElementOrder_tsk_1(stkOrder_data_arry[index_order], datebuf, 1);				// 股票代码
				if ((datebuf[0] >= '0' && datebuf[0] <= '6')	&&
					(datebuf[1] >= '0' && datebuf[1] <= '9')	&&
					(datebuf[2] >= '0' && datebuf[2] <= '9')	&&
					(datebuf[3] >= '0' && datebuf[3] <= '9')	&&
					(datebuf[4] >= '0' && datebuf[4] <= '9')	&&
					(datebuf[5] >= '0' && datebuf[5] <= '9')
				){}	else
					stkOrder_data_arry[index_order][0]	= 0;										// set input invalid

				readElementOrder_tsk_1(stkOrder_data_arry[index_order], datebuf, 2);				// 委托数量
				Quantity	= atoi(datebuf);
				readElementOrder_tsk_1(stkOrder_data_arry[index_order], datebuf, 3);				// 基础价
				PriceB		= char_to_float(datebuf);
				readElementOrder_tsk_1(stkOrder_data_arry[index_order], datebuf, 4);				// 差价
				PriceGrid	= char_to_float(datebuf);
				readElementOrder_tsk_1(stkOrder_data_arry[index_order], datebuf, 5);				// 价上限
				PriceLmtHi	= char_to_float(datebuf);
				readElementOrder_tsk_1(stkOrder_data_arry[index_order], datebuf, 6);				// 价下限
				PriceLmtLow	= char_to_float(datebuf);
				readElementOrder_tsk_1(stkOrder_data_arry[index_order], strategyNo, 7);				// 策略号

				if ((Quantity < 0 			|| Quantity > 4000000)				||					// 400w, long int range [0-429w*1000)
					(PriceB < 0 			|| PriceB > 3000)					||					// price < 3000rmb
					(PriceGrid <  0 		|| PriceGrid > 200)					||					// grid < 200, > 0
					(PriceLmtHi < 0 		|| PriceLmtLow < 0)					||
					(strategyNo[0] != 'v')
				)																					// safety data range check
					stkOrder_data_arry[index_order][0]	= 0;										// set input invalid

				if (stkOrder_data_arry[index_order][0] != 0 && stkOrder_data_arry[index_order][1] != 0)
				{
					{	// updata backup buffer 1 & 2
						unsigned char	*pch;
						unsigned char	*pchdest;

						//// 1 stock order , backup to buffer 1&2
						memcpy(stkOrder_data_arry1[index_order], stkOrder_data_arry[index_order], sizeof(stkOrder_data_arry[0]));
						pch		= (unsigned char *)&stkOrder_data_arry [index_order];
						pchdest	= (unsigned char *)&stkOrder_data_arry2[index_order];
						for (int k=0; k < sizeof(stkOrder_data_arry2[index_order]); k++)
							*pchdest++	= (0xff - *pch++);											// backup data 2, mirror , sum = 0xff
					}
					index_order++;
					if (_1saveOrderlist())	cout << "订单已成功添加"<<endl;
					else					cout << "订单添加但保存至文件失败"<<endl;
					system	("pause");
				}
				else
				{
					cout << "订单输入无效"<<endl;
					system	("pause");
				}
			}
		}
		else if ((m[0] == 'c' || m[0] == 'C') && m[1] == ',')
		{
			WORD j=0;

			for (i = 2; i < 4; i++)
			{
				if (m[i] == 0)	break;
				if (m[i] < '0' || m[i] > '9')
				{
					j	= 0xff;
					break;
				}
				else	j	= j*10 + (m[i] - '0');
			}

			if (j < 20 && j < index_order)
			{
				_1clearOrderData(j);
				if (_1saveOrderlist())	cout<<"删除订单成功！"<<endl;
				else					cout<<"删除订单,但订单文件修改失败！"<<endl;
				system	("pause");
			}
			else
			{
				cout<<"删除订单号无效！"<<endl;
				system	("pause");
			}
		}
		else	f_keyDn	= 0;

		f_update_screen	= 1;
		system	("cls");
		cci.bVisible	= 0;
		cci.dwSize		= 1;
		SetConsoleCursorInfo(ghConsoleOut, &cci);
	}
}

// called once in every 1 second
void _2stock_disp_handler(void)
{
	static	BYTE		index_disp=0;
			SYSTEMTIME	st;
			WORD		i=0;
			char		buf[20];
			char		datebuf[23];


	// 显示实时刷新数据, 最上层
	// 更新时间数据
	GetLocalTime(&st);
	datebuf[i++]	= '-';
	datebuf[i++]	= st.wMonth/10 + '0';
	datebuf[i++]	= st.wMonth%10 + '0';
	datebuf[i++]	= '-';
	datebuf[i++]	= st.wDay/10 + '0';
	datebuf[i++]	= st.wDay%10 + '0';
	datebuf[i++]	= ' ';
	datebuf[i++]	= ' ';
	datebuf[i++]	= ' ';
	datebuf[i++]	= ' ';
	datebuf[i++]	= ' ';
	datebuf[i++]	= ' ';
	datebuf[i++]	= ' ';
	datebuf[i++]	= st.wHour/10 + '0';
	datebuf[i++]	= st.wHour%10 + '0';
	datebuf[i++]	= ':';
	datebuf[i++]	= st.wMinute/10 + '0';
	datebuf[i++]	= st.wMinute%10 + '0';
	datebuf[i++]	= ':';
	datebuf[i++]	= st.wSecond/10 + '0';
	datebuf[i++]	= st.wSecond%10 + '0';
	datebuf[i++]	= 0;
	gotoxy (0,1);
	printf("%4d%s       星 期 %s     \n", st.wYear,datebuf,(st.wDayOfWeek==1? "一":(st.wDayOfWeek==2? "二":(st.wDayOfWeek==3? "三":(st.wDayOfWeek==4? "四":(st.wDayOfWeek==5? "五":(st.wDayOfWeek==6? "六":"日")))))));


	// 显示实时刷新数据, 最上层
	// 股票name,今开盘,昨收盘,当前价,今最高,今最低,卖一价,卖一量,买一价,买一量
	if (stkPrice_data_arry[index_disp][0] != 0)
	{
		i	= 3;
		readElementOrder_tsk_1(stkPrice_data_arry[index_disp], buf, 0);
		gotoxy (17,i++);
		printf("%s    \n\n", 	buf);														//printf("股票名称         ");
		i	+= 1;
		readElementOrder_tsk_1(stkPrice_data_arry[index_disp], buf, 1);
		gotoxy (17,i++);
		printf("%s    \n", 		buf);														//printf("今 开 盘         %s\n", 	buf);
		readElementOrder_tsk_1(stkPrice_data_arry[index_disp], buf, 2);
		gotoxy (17,i++);
		printf("%s    \n", 		buf);														//printf("昨 收 盘         %s\n", 	buf);
		readElementOrder_tsk_1(stkPrice_data_arry[index_disp], buf, 4);
		gotoxy (17,i++);
		printf("%s    \n", 		buf);														//printf("今 最 高         %s\n", 	buf);
		readElementOrder_tsk_1(stkPrice_data_arry[index_disp], buf, 5);
		gotoxy (17,i++);
		printf("%s    \n\n", 	buf);														//printf("今 最 低         %s\n", 	buf);
		i	+= 1;
		readElementOrder_tsk_1(stkPrice_data_arry[index_disp], buf, 3);
		gotoxy (17,i++);
		SetConsoleColor(FOREGROUND_RED | FOREGROUND_INTENSITY | BACKGROUND_BLUE);
		printf("%s    \n", 		buf);														//printf("当 前 价         %s\n", 	buf);
		SetConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
		readElementOrder_tsk_1(stkPrice_data_arry[index_disp], buf, 6);
		readElementOrder_tsk_1(stkPrice_data_arry[index_disp], datebuf, 7);
		gotoxy (17,i++);
		printf("%s        %8s    \n",buf,datebuf);											//printf("卖 一 价         %s",		buf);
		readElementOrder_tsk_1(stkPrice_data_arry[index_disp], buf, 8);
		readElementOrder_tsk_1(stkPrice_data_arry[index_disp], datebuf, 9);
		gotoxy (17,i++);
		printf("%s        %8s    \n\n",buf,datebuf);										//printf("买 一 价         %s",		buf);
	}

	// 显示下一只股票,
	if ((st.wSecond % 6) == 0)						index_disp++;
	if (stkPrice_data_arry[index_disp][0] == 0)		index_disp	= 0;


	// 更新背景请求, 最下层(2层显示)
	// 固定汉字
	if (f_update_screen)
	{
		f_update_screen	= 0;

		gotoxy (0,0);
		cout <<"==========================================================="<<endl;
		gotoxy (0,2);
		cout <<"==========================================================="<<endl;
		gotoxy (0,3);
		printf("股票名称         \n\n今 开 盘         \n昨 收 盘         \n今 最 高         \n今 最 低         \n\n");
		SetConsoleColor(FOREGROUND_RED | FOREGROUND_INTENSITY | BACKGROUND_BLUE);
		printf("当 前 价         \n");
		SetConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
		printf("卖 一 价         \n买 一 价         \n\n");

		gotoxy (0,15);
		cout <<"==========================================================="<<endl;
		if (f_order_enable == 0xA55A00a5)	cout<<"运 行  状 态                 >>>  运行中 ..."<<endl;
		else								cout<<"运 行  状 态                 >>>  暂停中 ..."<<endl;
		cout<<"登 录  账 号: *****" <<&account_data.TradeAccount[4];//<<"       "<<&softwareVersion[0]<<endl;
		gotoxy (29,17);
		cout<<&softwareVersion[0]<<endl;
		cout <<"==========================================================="<<endl;
		cout<<"订 单  管 理                 >>>  ENTER  >>>"<<endl;
		cout<<" "<<endl;
		cout<<"  名称/代码  量/资金 初始价  差价   价格上下限   策略  成价"<<endl;
		cout<<" "<<endl;
		display_order_list();
		cout <<"==========================================================="<<endl;
	}


	// 清屏, 更改背景色, 设置刷屏请求...
	if (--timer1_count_down == 0)
	{
		clrscr();
		gotoxy (0,10);
		SetConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
		cout<<"                                            "<<endl;
		gotoxy (0,14);
		SetConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
		cout<<"                                            "<<endl;
		gotoxy (0,14);

		Sleep(500);
		f_update_screen	= 1;
	}

}

/*	t_delta: 	time passed by from last deal, by minute
	cnt_netBuy: net buy counter on stock B
	sell_last:  sell or buy flag on stock B last time
	sell_new:	sell or buy flag on stock B
	This function aims to optimize on threshold value of price. At the
	same time, try to keep balance upon quantity.
*/
const float Tbl_timeRatio[][3] = {
		{0.90f,	0.99f,	0.88f},
		{0.91f,	0.99f,	0.89f},
		{0.92f,	0.99f,	0.90f},
		{0.93f,	0.99f,	0.91f},
		{0.94f,	0.99f,	0.92f},
		{0.95f,	0.99f,	0.93f}
};
const float Tbl_cntRatio[][4] = {
		{1.0f,	1.0f,	1.0f,	1.0f},			// abs(net buy counter) = 0 [last == new; last != new, abs(cnt) --; last != new, abs(cnt)++]
		{1.5f,	1.3f,	1.3f,	1.0f},			// abs(net buy counter) = 1
		{2.5f,	2.0f,	2.3f,	1.3f},			// abs(net buy counter) = 2
		{3.0f,	2.5f,	2.7f,	2.3f},			// abs(net buy counter) = 3
		{4.0f,	3.5f,	3.6f,	2.7f},			// abs(net buy counter) = 4
		{8.0f,	8.0f,	8.0f,	3.6f}			// abs(net buy counter) = 5, no operation any more
};
const float Tbl_cntQtRatio[][4] = {				// quantity ration optimization
		{1.00f,	1.00f,	1.00f,	1.00f},			// abs(net buy counter) = 0 [last == new; last != new, abs(cnt) --; last != new, abs(cnt)++]
		{1.00f,	1.00f,	1.00f,	1.00f},
		{1.00f,	1.00f,	1.00f,	1.00f},
		{1.00f,	1.00f,	1.00f,	1.00f},
		{1.00f,	1.00f,	1.00f,	1.00f},
		{1.00f,	1.00f,	1.00f,	1.00f}
};

float get_ratio_on_threshold(int t_delta, int cnt_netBuy, int cnt_dir, int sell_last, int sell_new, float f)
{
	float	f_ratio;
	int		type;
	int		cnt;
	int		f_tOptimize=0;


	/*-- calculate the basic threshold value --*/
	if 		((sell_new == sell_last) && ((cnt_netBuy>0 && sell_new==F_Buy ) || (cnt_netBuy<0 && sell_new==F_Sell)))	type	= 0;
	else if ((sell_new == sell_last) && ((cnt_netBuy>0 && sell_new==F_Sell) || (cnt_netBuy<0 && sell_new==F_Buy)))	type	= 1;
	else if 							((cnt_netBuy>0 && sell_new==F_Buy)  || (cnt_netBuy<0 && sell_new==F_Sell))	type	= 2;
	else																											type	= 3;	// counter == 0
	cnt			= (abs(cnt_netBuy) > 5 ? 5 : abs(cnt_netBuy));
	f_ratio		= Tbl_cntRatio[cnt][type];

	// 2018,11,27 prices have big difference, then ignor any optimization and just wait!
	// if price move far away means large price difference, we need to keep large threshold value to make good profit
	// while price is near the balance point, we can activate optimizations to have more trade reaches(more frequently)
	// 在平衡点附近对交易进行优化，当价格差距拉开后就需要等待价格再次收敛而不急于反向交易
	if (cnt >= 2)				// change from 3 to 2, to keep enough profit
		return f_ratio;

	// -2 to +2, advanced minor trade enables if trade direction differs
	if ((gSysConfig.hedge_optimze_step_sz == 1) && (cnt < 3) && (sell_new != sell_last)/* && f > 0.0249f*/)//2018,11,26 comment out
	{
		f_ratio		= Tbl_cntRatio[cnt][type]*0.80f;									// 0.80
		f_ratio		+= ((t_delta < 200) ? ((float)t_delta * 0.001f) : 0.20f);			// time interval take into account
		return (f_ratio < 0.5f ? 0.5f : f_ratio);
	}


	/*-- 1) optimize on time interval after previous trade --*/
	if ((cnt_netBuy ==  0 && sell_new != sell_last)						||
		(cnt_netBuy ==  1 && sell_last == F_Buy  && sell_new == F_Sell)	||
		(cnt_netBuy ==  2 && sell_last == F_Buy  && sell_new == F_Sell)	||
		(cnt_netBuy == -1 && sell_last == F_Sell && sell_new == F_Buy)	||
		(cnt_netBuy == -2 && sell_last == F_Sell && sell_new == F_Buy))
	{
		if 		(t_delta < 30)														{f_ratio	*= 0.90f;		f_tOptimize	= 2;}
		else if (t_delta < 60)														{f_ratio	*= 0.92f;		f_tOptimize	= 2;}
		else if (t_delta < 90)														{f_ratio	*= 0.95f;		f_tOptimize	= 1;}
	}

#if 0
	/*-- 1')optimize on time segment ( first half an hour + last half an hour ) --*/
	if (sell_new != sell_last && f_tOptimize == 0)
	{
		SYSTEMTIME	st;
		GetLocalTime(&st);
		if 		(st.wHour == 9  && st.wMinute > 30 && st.wMinute <= 45)				{f_ratio	*= Tbl_timeRatio[cnt][0];	f_tOptimize	= (7-cnt)/4+1;}
		//else if (st.wHour == 9  && st.wMinute > 45 && st.wMinute <= 59)				{f_ratio	*= Tbl_timeRatio[cnt][1];	f_tOptimize	= (7-cnt)/4+1;}
		else if (st.wHour == 14 && st.wMinute > 20 && st.wMinute <= 56)				{f_ratio	*= Tbl_timeRatio[cnt][2];	f_tOptimize	= (7-cnt)/4+1;}
	}
	/*-- 2)optimize if long time no trade action after previous trade --*/
	if (f_ratio > 1.5f && f_tOptimize == 0 && sell_new != sell_last)
	{
		if 		(t_delta > 60*16)													{f_ratio	*= 0.80f;		f_tOptimize	= 2;}
		else if (t_delta > 60*12)													{f_ratio	*= 0.81f;		f_tOptimize	= 2;}
		else if (t_delta > 60*10)													{f_ratio	*= 0.83f;		f_tOptimize	= 2;}
		else if (t_delta > 60* 8)													{f_ratio	*= 0.85f;		f_tOptimize	= 2;}
		else if (t_delta > 60* 7)													{f_ratio	*= 0.87f;		f_tOptimize	= 1;}
		else if (t_delta > 60* 6)													{f_ratio	*= 0.90f;		f_tOptimize	= 1;}
	}
	/*-- 3)optimize if trade up &down several times between two points --*/
	if (f_ratio > 1.0f && sell_new != sell_last)
	{
		cnt_dir		= (cnt_dir < 2 ? 2 : cnt_dir)/2 - 1;
		f_ratio		= f_ratio - (0.05f-0.01f*f_tOptimize)*cnt_dir;
		if (f_ratio < 1.1f)	f_ratio	= 1.05f;										// keep at least 0.05 times increas each time
	}
#endif/* #if 0 */// 2019,01,10, remove optimizations to make it simple as fact
	return (f_ratio < 0.5f ? 0.5f : f_ratio);
}

float get_ratio_on_quantity(int cnt_netBuy, int sell_last, int sell_new)
{
	float	f_ratio;
	int		type;
	int		cnt;


	if 		((sell_new == sell_last) && ((cnt_netBuy>0 && sell_new==F_Buy ) || (cnt_netBuy<0 && sell_new==F_Sell)))	type	= 0;
	else if ((sell_new == sell_last) && ((cnt_netBuy>0 && sell_new==F_Sell) || (cnt_netBuy<0 && sell_new==F_Buy)))	type	= 1;
	else if 							((cnt_netBuy>0 && sell_new==F_Buy)  || (cnt_netBuy<0 && sell_new==F_Sell))	type	= 2;
	else																											type	= 3;
	cnt		= (abs(cnt_netBuy) > 5 ? 5 : abs(cnt_netBuy));
	f_ratio	= 1.0f;
	if (gSysConfig.hedge_optimze_quantity == 1)		f_ratio	= Tbl_cntQtRatio[cnt][type];
	return f_ratio;
}

int get_stock_moving_stat(float f15, float f5, float f3, float f_position)
{
	if (f_position > 0.95)											return  1;
	if (f_position < 0.05)											return  -1;

	return  0;
	//////////////////////////////////////////////////////////////////////////
	if (f15 >  1.0 || f5 >  0.6 || f3 >  0.4)						return  1;
	if (f15 < -1.0 || f5 < -0.6 || f3 < -0.4)						return -1;
	if (f_position > 0.75)											return  1;
	if (f_position < 0.25)											return -1;
//	if (fabsf(f15) < 0.65 && fabsf(f5) < 0.45 && fabsf(f3) < 0.3)	return  0;
	return  0;
}

int _0stock_hedge_strategy(int orderID, char *strategyNo_a)							//strategyNo_a has passed the checksum ,,
{
	char 		strategyNo_b[16];
	char 		strategyNo_t[16];
	char 		stkcode		[2][10];
	char 		price_last	[2][10];
	char 		price_now	[2][10];
	char 		price_buy1	[2][10];
	char 		price_sell1	[2][10];
	DWORD 		price_buy1_dw	[2];
	DWORD 		price_sell1_dw	[2];
	char 		price_LmtHi		[2][10];
	char 		price_BaseChar	[2][10];
	char 		price_LmtLow	[2][10];
	DWORD 		price_LmtHi_dw	[2];
	DWORD 		price_LmtLow_dw	[2];
	char 		temp_buf	[50];
	char 		threshold	[10];
	DWORD		priceSave_dw[2];
	DWORD		priceNow_dw	[2];
	DWORD		priceLast_dw[2];
	DWORD		priceBase_dw[2];
	DWORD		qua_cash;
	int			qua_cash_n_init=0;													// 初始持仓份额数
	int			net_buy_n_init=0;													// B持仓净买入份额数
	float		delta_a;
	float		delta_b;
	float		delta_a_minus_b;
	float		delta_drawBack;
	float		f_threshold;
	int			delta_ts=10000;														// interval of time stamp between two trade actions
	int			result=0;
	int			index=0;
	int			f_tvtMode=0;
	float		f_tvtVal;
	int			j;
	SYSTEMTIME	st;
	f_safety_mode	&= 0xFFFFFFF0;


	for (index = 0; index < (sizeof(stkHedge_record)/sizeof(stkHedge_record[0])); index++)
		if (strcmp(stkHedge_record[index].strategyNo, strategyNo_a) == 0)			// step1: to find same strategy number though all the data area
			break;
	if (index >= (sizeof(stkHedge_record)/sizeof(stkHedge_record[0])))
	{
		for (index = 0; index < (sizeof(stkHedge_record)/sizeof(stkHedge_record[0])); index++)
			if (stkHedge_record[index].strategyNo[0] == 0)							// step2: to find a blank area
				break;
	}
	if (index >= (sizeof(stkHedge_record)/sizeof(stkHedge_record[0])))				// not found && record area full,
		return 0;


	GetLocalTime(&st);
	delta_ts		= (int)(st.wDayOfWeek + 0 - stkHedge_record[index].st.wDayOfWeek)*240 + (int)(st.wHour*60 + st.wMinute) - (int)(stkHedge_record[index].st.wHour*60 + stkHedge_record[index].st.wMinute);
	if (st.wDayOfWeek < stkHedge_record[index].st.wDayOfWeek)
		delta_ts	= (int)(st.wDayOfWeek + 5 - stkHedge_record[index].st.wDayOfWeek)*240 + (int)(st.wHour*60 + st.wMinute) - (int)(stkHedge_record[index].st.wHour*60 + stkHedge_record[index].st.wMinute);
	if 		(st.wHour >= 13 && stkHedge_record[index].st.wHour <  13)	delta_ts	-= 90;		// minus the 1hour30min interval
	else if (st.wHour <  13 && stkHedge_record[index].st.wHour >= 13)	delta_ts	+= 90;


	for (j=0; j<orderID; j++)														// find the previous stock to make a group with stcok B(with order id: orderID)
	{
		readElementOrder(stkOrder_data_arry[j], strategyNo_b, 7);					// 策略号
		if (strcmp(strategyNo_a, strategyNo_b) == 0)	break;						// find the other part b , a&b make a pair.
	}
	if (j >= orderID)	return 0;													// [j , orderID] : [a, b]


	// any new orderID for display ?
	for (int dis_i = 0; dis_i < 10; dis_i++)
	{	if (hedge_display_buffer[dis_i] == orderID)	break;	}
	if (dis_i >= 10)
	{
		hedge_display_buffer[hedge_display_No]	= orderID;
		if (++hedge_display_No > 10)	hedge_display_No	= 10;
	}


	///////// checksum on stock A (B is checked outside before already!) /////////
	{	unsigned char	ch=0;														// checksum,
		int				len;

		len	= strlen(stkOrder_data_arry[j]);										// checksum code not take into account
		if (stkOrder_data_arry[j][len-2] != ',')
			len	+= 1;																// checksum is 0
		for (int k = 2; k < (len-1); k++)											// checksum calc (id not take into account)
			ch	+= (unsigned char)stkOrder_data_arry[j][k];
		if (ch != (unsigned char)stkOrder_data_arry[j][len-1])						// 校验 NOT OK
			return 0;
	}


	if (f_test_mode == 1)
	{
		readElementOrder(test_param, strategyNo_t, 0);								// 策略号
		if (strcmp(strategyNo_a, strategyNo_t) == 0)
		{
			strategyNo_t[0]	= 0;
			readElementOrder(test_param, strategyNo_t, 1);							// strategyNo_t temp buffer
			f_tvtVal		= char_to_float(strategyNo_t);							// 1.5 => 1.5%, multiplied by 100
			f_tvtMode		= f_test_mode;
		}
	}


	// check how much changes on price, after last trade
	readElementOrder(stkOrder_data_arry[j], 		price_BaseChar[0],3);			// base price a
	readElementOrder(stkOrder_data_arry[orderID], 	price_BaseChar[1],3);			// base price b
	readElementOrder(stkOrder_data_arry[j], 		price_LmtHi	[0],5);				// 价格上限a
	readElementOrder(stkOrder_data_arry[orderID], 	price_LmtHi	[1],5);				// 价格上限b
	readElementOrder(stkOrder_data_arry[j], 		price_LmtLow[0],6);				// 价格下限a
	readElementOrder(stkOrder_data_arry[orderID], 	price_LmtLow[1],6);				// 价格下限b
	priceBase_dw	[0]	= char_to_dword_multi_1000(price_BaseChar	[0]);
	priceBase_dw	[1]	= char_to_dword_multi_1000(price_BaseChar	[1]);
	price_LmtHi_dw	[0]	= char_to_dword_multi_1000(price_LmtHi	[0]);
	price_LmtHi_dw	[1]	= char_to_dword_multi_1000(price_LmtHi	[1]);
	price_LmtLow_dw	[0]	= char_to_dword_multi_1000(price_LmtLow	[0]);
	price_LmtLow_dw	[1]	= char_to_dword_multi_1000(price_LmtLow	[1]);
	readElementOrder(stkOrder_data_arry[j], 		stkcode[0], 	1);				// stock code a
	readElementOrder(stkOrder_data_arry[j], 		temp_buf, 		2);				// 委托资金量 (委托量)
	qua_cash		= ((DWORD)atoi(temp_buf))*1000;
	readElementOrder(stkOrder_data_arry[orderID], 	temp_buf, 		2);				// 初始持仓份额数 b
	qua_cash_n_init	= (int)atoi(temp_buf);
	if (qua_cash_n_init > 5)	qua_cash_n_init	= 5;
	readElementOrder(stkOrder_data_arry[orderID], 	temp_buf, 		4);				// 净买入持仓份额数 b
	net_buy_n_init	= (int)atoi(temp_buf);

	if (stkHedge_record[index].strategyNo[0] == 0)									// blank area/crashed area maybe
	{
		unsigned int	checksum=0;
		int				f_restored=0;
		int				f_backupData=0;
		unsigned char	*ptr=NULL;
		unsigned char	*ptr_buf=NULL;
		unsigned char	ch;

		//////////// backup data recovery mechanism:          				////////////
		// backup data syschnized ONLY with file change (order changes,or trade happens)
		//////////// Try to recover data from two backup data 				////////////
		ptr		= (unsigned char *)&stkHedge_record[index].strategyNo[0];
		if (stkHedge_record1[index].strategyNo[0] == 'v' || (0xff - (unsigned char)'v') == *((unsigned char *)stkHedge_record2[index].strategyNo))
		{	// try to restore data if possible ( shall be OK as two backup data )
			// if time stamp is valid, then we assume there is history data
			if (stkHedge_record1[index].st.wYear == st.wYear || stkHedge_record2[index].st.wYear == st.wYear)
				f_backupData	= 1;

			memcpy(stkHedge_record[index].strategyNo, stkHedge_record1[index].strategyNo, sizeof(stkHedge_record[0]));
			checksum	= 0;
			for (int k = 0; k < (int)((unsigned long)&stkHedge_record[0].checksum - (unsigned long)&stkHedge_record[0].strategyNo[0]); k++)
				checksum	+= (unsigned int)*(ptr+k);
			if (checksum == stkHedge_record[index].checksum && stkHedge_record[index].strategyNo[0] == 'v')							// recoverd from data buffer 1
				f_restored	= 1;
			else																		// try to recover data form backup data 2
			{
				ptr_buf		= (unsigned char *)&stkHedge_record2[index].strategyNo[0];
				checksum	= 0;
				for (int k = 0; k < (int)((unsigned long)&stkHedge_record[0].checksum - (unsigned long)&stkHedge_record[0].strategyNo[0]); k++)
				{
					ch			= 0xff - *(ptr_buf+k);
					*(ptr+k)	= ch;													// copy one byte
					checksum	+= (unsigned int)ch;									// checksum
				}
				for (int kk=k; kk<k+sizeof(unsigned int); kk++)							// copy checksum bytes
					*(ptr+kk)	= 0xff - *(ptr_buf+kk);
				if (checksum == stkHedge_record[index].checksum && stkHedge_record[index].strategyNo[0] == 'v')
				{
					memcpy(stkHedge_record1[index].strategyNo, stkHedge_record[index].strategyNo, sizeof(stkHedge_record[0]));		// recoverd from data buffer 2
					f_restored	= 1;
				}
			}
		}

		if 		(f_restored == 1)	{}													// error recovered by backup data, continue to run
		else if (f_backupData == 0)														// if a blank area, initialized it
		{
			memset(&stkHedge_record[index].strategyNo[0], 0, sizeof(stkHedge_record[0]));
			memcpy(stkHedge_record[index].strategyNo, strategyNo_a, strlen(strategyNo_a));
			stkHedge_record[index].max_to_buy_cnt[0]	= qua_cash_n_init;					// init for first time running!
			stkHedge_record[index].max_to_buy_cnt[1]	= qua_cash_n_init;					// keep always same value
			stkHedge_record[index].max_to_sel_cnt[0]	= qua_cash_n_init-net_buy_n_init;	// trade and change one of then on sell
			stkHedge_record[index].max_to_sel_cnt[1]	= qua_cash_n_init+net_buy_n_init;
			if (qua_cash_n_init == 0)														// initial quantity zero
			{
				if (net_buy_n_init > 0)	stkHedge_record[index].max_to_sel_cnt[0]	= 0;
				else					stkHedge_record[index].max_to_sel_cnt[0]	= 1;	// A has 1
			}
			stkHedge_record[index].net_buy_cnt			= net_buy_n_init;
			if (net_buy_n_init < 0)		stkHedge_record[index].sell_b	= 1;
			else						stkHedge_record[index].sell_b	= 0;
			checksum	= 0;
			for (int k = 0; k < (int)((unsigned long)&stkHedge_record[0].checksum - (unsigned long)&stkHedge_record[0].strategyNo[0]); k++)
				checksum	+= (unsigned int)*(ptr+k);
			stkHedge_record[index].checksum	= checksum;
		}
		else return 0;																	// backup data exist but, both failed both checksums (this shall never happens!)
	}
	else if (stkHedge_record[index].strategyNo[0] != 0)									// run-time checksum calc to avoid any error on data crash!
	{
		unsigned int	checksum=0;
		int				f_restored=0;
		unsigned char	*ptr=NULL;
		unsigned char	*ptr_buf=NULL;
		unsigned char	ch;

		ptr	= (unsigned char *)&stkHedge_record[index].strategyNo[0];
		for (int k = 0; k < (int)((unsigned long)&stkHedge_record[0].checksum - (unsigned long)&stkHedge_record[0].strategyNo[0]); k++)
			checksum	+= (unsigned int)*(ptr+k);
		if (checksum != stkHedge_record[index].checksum)
		{
			if (stkHedge_record1[index].strategyNo[0] != 'v' && (0xff - (unsigned char)'v') != *((unsigned char *)stkHedge_record2[index].strategyNo))
			{	// no backup data exist, we assume it just a run-time error, clear it!
				stkHedge_record[index].strategyNo[0]	= 0;
				return 0;
			}
			else
			{	// Try to recover data from two backup data
				memcpy(stkHedge_record[index].strategyNo, stkHedge_record1[index].strategyNo, sizeof(stkHedge_record[0]));
				ptr			= (unsigned char *)&stkHedge_record[index].strategyNo[0];
				checksum	= 0;
				for (int k = 0; k < (int)((unsigned long)&stkHedge_record[0].checksum - (unsigned long)&stkHedge_record[0].strategyNo[0]); k++)
					checksum	+= (unsigned int)*(ptr+k);
				if (checksum == stkHedge_record[index].checksum && stkHedge_record[index].strategyNo[0] == 'v')		// recoverd from data buffer 1
					f_restored	= 1;
				else if ((0xff - (unsigned char)'v') == *((unsigned char *)stkHedge_record2[index].strategyNo))
				{
					ptr_buf		= (unsigned char *)&stkHedge_record2[index].strategyNo[0];
					checksum	= 0;
					for (int k = 0; k < (int)((unsigned long)&stkHedge_record[0].checksum - (unsigned long)&stkHedge_record[0].strategyNo[0]); k++)
					{
						ch			= 0xff - *(ptr_buf+k);
						*(ptr+k)	= ch;
						checksum	+= (unsigned int)ch;
					}
					for (int kk=k; kk<k+sizeof(unsigned int); kk++)						// copy checksum bytes
						*(ptr+kk)	= 0xff - *(ptr_buf+kk);
					if (checksum == stkHedge_record[index].checksum)					// recoverd from data buffer 2
					{
						memcpy(stkHedge_record1[index].strategyNo, stkHedge_record[index].strategyNo, sizeof(stkHedge_record[0]));
						f_restored	= 1;
					}
				}
			}

			if (f_restored == 0)														// if error happens, but no data recovered
			{
				gotoxy(0, 14);
				cout<<"数据校验失败,该组已停止交易: ";
				cout<<strategyNo_a<<endl;
				saveErrLoglist("对冲交易数据校验失败,该组交易暂停");
				saveErrLoglist(strategyNo_a);
				return 0;
			}
		}
	}
	//if (f_order_enable != 0xA55A00a5 || f_trade_inprogress != 1)	return 0;


	readElementOrder(stkOrder_data_arry[j], 		threshold, 		4);				// price delta in %
	readElementOrder(stkOrder_data_arry[j], 		price_last[0], 	8);				// 上次成交价 a
	f_threshold	= char_to_float(threshold);
	readElementOrder(stkOrder_data_arry[orderID], 	stkcode[1], 	1);				// stock code b
	readElementOrder(stkOrder_data_arry[orderID], 	price_last[1], 	8);				// 上次成交价 b

	for (int i=0; i<sizeof(stkPrice_data_arry)/sizeof(stkPrice_data_arry[0]); i++)
	{
		readElementOrder(stkPrice_data_arry[i], temp_buf, 10);						// get stock code in price arry, and then get price now
		if (temp_buf[0] == 0)	break;
		if (!strcmp(temp_buf, stkcode[0]))
		{
			readElementOrder(stkPrice_data_arry[i], price_now	[0], 3);			// get current price a
			readElementOrder(stkPrice_data_arry[i], price_sell1	[0], 6);			// get sell1 price a
			readElementOrder(stkPrice_data_arry[i], price_buy1	[0], 8);			// get buy1 price a
		}
		else if (!strcmp(temp_buf, stkcode[1]))
		{
			readElementOrder(stkPrice_data_arry[i], price_now	[1], 3);			// get current price b
			readElementOrder(stkPrice_data_arry[i], price_sell1	[1], 6);			// get sell1 price b
			readElementOrder(stkPrice_data_arry[i], price_buy1	[1], 8);			// get buy1 price b
		}
	}

	price_buy1_dw	[0]	= char_to_dword_multi_1000(price_buy1	[0]);
	price_buy1_dw	[1]	= char_to_dword_multi_1000(price_buy1	[1]);
	price_sell1_dw	[0]	= char_to_dword_multi_1000(price_sell1	[0]);
	price_sell1_dw	[1]	= char_to_dword_multi_1000(price_sell1	[1]);
	priceLast_dw	[0]	= char_to_dword_multi_1000(price_last	[0]);
	priceLast_dw	[1]	= char_to_dword_multi_1000(price_last	[1]);
	priceNow_dw		[0]	= char_to_dword_multi_1000(price_now	[0]);
	priceNow_dw		[1]	= char_to_dword_multi_1000(price_now	[1]);
	if ((price_buy1_dw[0] == 0 || price_buy1_dw[1] == 0 || price_sell1_dw[0] == 0 || price_sell1_dw[1] == 0)	||
		(priceLast_dw[0]  == 0 || priceLast_dw[1]  == 0 || f_threshold < 0.001f)								||
		(priceNow_dw[0]   == 0 || priceNow_dw[1]   == 0)														||
		(priceNow_dw[0] > price_LmtHi_dw[0] || priceNow_dw[0] < price_LmtLow_dw[0])								||
		(priceNow_dw[1] > price_LmtHi_dw[1] || priceNow_dw[1] < price_LmtLow_dw[1]))
	{
		if (hedge_display_tmr1 == 0 && (orderID == hedge_display_buffer[hedge_display_index]))
		{
			if (++hedge_display_index >= hedge_display_No)	hedge_display_index	= 0;	// last display end and skip the next pair display due to price range check
		}
		return 0;
	}

	// 取得精确的价格差, 当前价可能波动剧烈, 使用盘口买一卖一价计算减少波动干扰
	delta_a		= ((float)price_buy1_dw[0] - (float)priceLast_dw[0])/(float)priceLast_dw[0];
	delta_b		= ((float)price_buy1_dw[1] - (float)priceLast_dw[1])/(float)priceLast_dw[1];
	if 		(delta_a < delta_b)		delta_a	= ((float)price_sell1_dw[0] - (float)priceLast_dw[0])/(float)priceLast_dw[0];
	else if (delta_b < delta_a)		delta_b	= ((float)price_sell1_dw[1] - (float)priceLast_dw[1])/(float)priceLast_dw[1];
	delta_a_minus_b	= delta_a - delta_b;

	{///////////////////////////////////////////////////////////////////////////////////////////////////
		int		Category[2];
		int		PriceType[2];
		char*	Gddm[2];
		char*	Zqdm[2];
		float	Price[2];
		int		Quantity[2];
		char	Result_tmp[4][1024];
		char*	Result1[2];
		char*	ErrInfo1[2];
		char	buf[20];
		char	*ptr=NULL;
		char	*ptr_1=NULL;
		int		len;
		int		move_a;
		int		move_b;


		Category	[0]	= F_BS_unknown;
		Category	[1]	= F_BS_unknown;
		PriceType	[0]	= 0;
		PriceType	[1]	= 0;
		Gddm		[0]	= NULL;
		Gddm		[1]	= NULL;
		Zqdm		[0]	= stkcode[0];
		Zqdm		[1]	= stkcode[1];
		Result1		[0]	= Result_tmp[0];
		Result1		[1]	= Result_tmp[1];
		ErrInfo1	[0]	= Result_tmp[2];
		ErrInfo1	[1]	= Result_tmp[3];

		// quantity optimization
		Quantity[0]	= 0;
		Quantity[1]	= 0;

		// do with 可转债 11/12/13 xxxx (可转债相互对冲, 不支持可转债和其它类型标的对冲)
		if (((stkcode[0][0] == '1') && ((stkcode[0][1] == '1') || (stkcode[0][1] == '2') || (stkcode[0][1] == '3')))	||
			((stkcode[1][0] == '1') && ((stkcode[1][1] == '1') || (stkcode[1][1] == '2') || (stkcode[1][1] == '3'))))
		{
			if ((priceNow_dw[0] > 80000) && (priceNow_dw[1] > 80000) && (stkcode[0][0] == '1') && (stkcode[1][0] == '1'))
			{
				if (priceNow_dw[0] > priceNow_dw[1])
				{
					Quantity	[0]	= (int)((qua_cash/priceNow_dw[0])/10)*10;
					if (Quantity[0] < 10)	Quantity[0]	= 10;
					Quantity	[1]	= (int)((((DWORD)Quantity[0]*priceNow_dw[0])/priceNow_dw[1])/10)*10;
				}
				else
				{
					Quantity	[1]	= (int)((qua_cash/priceNow_dw[1])/10)*10;
					if (Quantity[1] < 10)	Quantity[1]	= 10;
					Quantity	[0]	= (int)((((DWORD)Quantity[1]*priceNow_dw[1])/priceNow_dw[0])/10)*10;
				}
			}
		}
		else
		{
			// 根据股价的涨跌幅 扩大或者减少一半增量的交易额度，eg, 上涨20%， 加大10%交易量, 下跌20%减少10%交易额
			float k;
			k	= 0.50f + ((float)(priceNow_dw[0] + priceNow_dw[1])/(float)(priceBase_dw[0] + priceBase_dw[1]))/2.0f;
			qua_cash	= (DWORD)((float)qua_cash * k);
			// 根据股价的涨跌幅 扩大或者减少一半增量的交易额度，eg, 上涨20%， 加大10%交易量, 下跌20%减少10%交易额


			if (gSysConfig.hedge_optimze_quantity == 1)
				qua_cash	= (DWORD)((float)qua_cash * get_ratio_on_quantity(stkHedge_record[index].net_buy_cnt, stkHedge_record[index].sell_b, (delta_b > delta_a ? F_Sell : F_Buy)));
			if (priceNow_dw[0] > priceNow_dw[1])
			{
				Quantity	[0]	= (int)(((qua_cash+priceNow_dw[0]*50)/priceNow_dw[0])/100)*100;
				Quantity	[1]	= (int)((((DWORD)Quantity[0]*priceNow_dw[0]+priceNow_dw[1]*50)/priceNow_dw[1])/100)*100;
			}
			else
			{
				Quantity	[1]	= (int)(((qua_cash+priceNow_dw[1]*50)/priceNow_dw[1])/100)*100;
				Quantity	[0]	= (int)((((DWORD)Quantity[1]*priceNow_dw[1]+priceNow_dw[0]*50)/priceNow_dw[0])/100)*100;
			}
		}


		if (strategyNo_b[2] == 's')			// vts.. for small threshold trade without ratio changes
			{}
		else
			f_threshold		= f_threshold * get_ratio_on_threshold(delta_ts, stkHedge_record[index].net_buy_cnt, stkHedge_record[index].trade_cnt_dir, stkHedge_record[index].sell_b, (delta_b > delta_a ? F_Sell : F_Buy), f_threshold);

		if (f_threshold < F_Threshold_Val)	f_threshold	= F_Threshold_Val;


		if (hedge_display_tmr1 == 0 && (orderID == hedge_display_buffer[hedge_display_index]))
		{
			hedge_display_tmr1	= 3;
			gotoxy(0, 14);
			if (stkMovingState[orderID] != 0)	SetConsoleColor(FOREGROUND_RED | FOREGROUND_INTENSITY | BACKGROUND_BLUE);
			else								SetConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
			printf("当 前  差 价: %.2f", delta_a_minus_b*(stkHedge_record[index].sell_b ? 100 : -100));
			cout<<"%  ";
			gotoxy(29, 14);
			printf("阈值: %.2f", f_threshold*100);
			cout<<"%    "<<strategyNo_b<<"      ";
			gotoxy(53, 14);
			printf("%2d", st.wSecond);

			if (stkMovingState[orderID] != 0)	SetConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
		}


		if (f_order_enable != 0xA55A00a5 || f_trade_inprogress != 1)	return 0;


		switch (stkMovingState[orderID])		// state machine to recongnize moving status of both stocks
		{
			default:	break;															// this never happens
			case 0:
			case 2:
				//if (fabsf(delta_a_minus_b) < 0.003f)	stkMovingState[orderID]	= 0;	// return to 0 state.
				if (delta_a_minus_b < 0.003f && delta_a_minus_b > -0.003f)	stkMovingState[orderID]	= 0;	// return to 0 state.
				move_a	= get_stock_moving_stat(stkMovingStatus[j].up_15F,		stkMovingStatus[j].up_5F,		stkMovingStatus[j].up_3F, 		stkMovingStatus[j].f_position);
				move_b	= get_stock_moving_stat(stkMovingStatus[orderID].up_15F,stkMovingStatus[orderID].up_5F,	stkMovingStatus[orderID].up_3F, stkMovingStatus[orderID].f_position);
				if (delta_a_minus_b > (f_threshold+0.001f))
				{// stock A to sell, B to buy
					if (stkMovingState[orderID] == 0)	stkHedge_priceDelta[orderID]	= fabsf(delta_a_minus_b);
					if (move_a == 1)													// stock A: rising up
					{
						if 		(move_b == 1)	stkMovingState[orderID]	= 2;			//1;		//to compare.......................
						else if (move_b == -1)	stkMovingState[orderID]	= 2;			// just wait....
						else					stkMovingState[orderID]	= 2;
					}
					else if (move_a == -1)												// stock A: falling down
					{
						if 		(move_b == 1)	stkMovingState[orderID]	= 4;			// trade at once
						else if (move_b == -1)	stkMovingState[orderID]	= 2;			//5;		// to compare.......................
						else					stkMovingState[orderID]	= 2;//4;
					}
					else																// stock A: up and down without clear direction
					{
						if 		(move_b == 1)	stkMovingState[orderID]	= 2;//4;
						else if (move_b == -1)	stkMovingState[orderID]	= 2;
						else					stkMovingState[orderID]	= 2;//4;
					}

					if (strategyNo_b[2] == 'x' || (gSysConfig.hedge_no_wait == 1))
						stkMovingState[orderID]	= 4;									// trade at once
				}
				else if (fabsf(delta_a_minus_b) > (f_threshold+0.001f))
				{// stock A to buy, B to sell
					if (stkMovingState[orderID] == 0)	stkHedge_priceDelta[orderID]	= fabsf(delta_a_minus_b);
					if (move_a == 1)													// stock A: rising up
					{
						if 		(move_b == 1)	stkMovingState[orderID]	= 2;			//21;		// to compare.......................
						else if (move_b == -1)	stkMovingState[orderID]	= 4;
						else					stkMovingState[orderID]	= 2;//4;
					}
					else if (move_a == -1)												// stock A: falling down
					{
						if 		(move_b == 1)	stkMovingState[orderID]	= 2;
						else if (move_b == -1)	stkMovingState[orderID]	= 2;			//25;		// to compare.......................
						else					stkMovingState[orderID]	= 2;
					}
					else																// stock A: up and down without clear direction
					{
						if 		(move_b == 1)	stkMovingState[orderID]	= 2;
						else if (move_b == -1)	stkMovingState[orderID]	= 2;//4;
						else					stkMovingState[orderID]	= 2;//4;
					}

					if (strategyNo_b[2] == 'x' || (gSysConfig.hedge_no_wait == 1))
						stkMovingState[orderID]	= 4;									// trade at once
				}
				else if ((stkHedge_80threstmrDn[orderID] == 0) && (fabsf(delta_a_minus_b) > (f_threshold*0.80f)) && (f_threshold < 0.05f) && (stkHedge_record[index].sell_b != (delta_b > delta_a ? F_Sell : F_Buy)))
				// 80% f_threshold while up and down, no sell twice or buy twice
					stkHedge_80threstmrDn[orderID]	= 600;																					// in second
				//if (fabsf(delta_a_minus_b) < (f_threshold*0.80f))
				if ((stkHedge_80threstmrDn[orderID] > 0 && stkHedge_80threstmrDn[orderID] < 540) && fabsf(delta_a_minus_b) < (f_threshold*0.80f))	// more than 1 minutes
					stkHedge_80threstmrDn[orderID]	= 1;																					// to trade immediately
				else if (fabsf(delta_a_minus_b) < (f_threshold*0.80f))
					stkHedge_80threstmrDn[orderID]	= 0;

				// track the max value on price differs, set a count down timer
				if (stkHedge_priceDelta[orderID] < fabsf(delta_a_minus_b))	stkHedge_priceDelta[orderID]	= fabsf(delta_a_minus_b);

				// check draw value, keep not to trade if draw back value is small,
				// draw back value compares to profit, shall smaller than 0.35% : (1%-0.26%) ~ 1:2, so fast draw is not allowed
				delta_drawBack	= stkHedge_priceDelta[orderID] - fabsf(delta_a_minus_b);
				if (delta_drawBack < 0.00065f)											stkHedge_tmrDn[orderID]	= 6;						// ~6s timing for filtering
				else if (delta_drawBack > 0.0035f && fabsf(delta_a_minus_b) < 0.01f)	stkMovingState[orderID]	= 0;						// reach threshold by pulse and then quickly draw back

				if (stkMovingState[orderID] == 2)
				{
				#if (TDX_IS_AVAILABLE == 0)
					if ((delta_a - delta_b) > f_threshold)	sendTradePreOrder(F_Sell, Zqdm[0], F_Buy,  Zqdm[1], 2);
					if ((delta_b - delta_a) > f_threshold)	sendTradePreOrder(F_Buy,  Zqdm[0], F_Sell, Zqdm[1], 2);
				#endif
					stkHedge_80threstmrDn[orderID]	= 0;
					if (stkHedge_tmrDn[orderID] < 1 || (delta_drawBack > (0.0013f+0.1f*fabsf(stkHedge_priceDelta[orderID]-f_threshold))))	// 超时不创新高或者回撤过大
							stkMovingState[orderID] = 4;
					else	delta_a	= delta_b;																								// 等待状态 ( 1. 差价不创新高超时, 2. 差价回落幅度超过限度 )
				}
				//else if (stkHedge_80threstmrDn[orderID] == 1/* && (fabsf(delta_a_minus_b) > (f_threshold*0.90f)) && (fabsf(delta_a_minus_b) < (f_threshold*1.00f))*/)	// 80% threshold reached and time out, check if need to trade
				//	stkMovingState[orderID]	= 4;			// 80% reaches, but fall down after 1 minutes

				if (stkMovingState[orderID] == 4 || (f_tvtMode == 1 && (fabsf(delta_a_minus_b)*100 > f_tvtVal)))
				{
					f_test_mode						= 0;
					stkHedge_tmrDn[orderID]			= 0;
					stkHedge_80threstmrDn[orderID]	= 0;
					stkMovingState[orderID] 		= 0;
					stkHedge_priceDelta[orderID]	= 0.0001f;
					if(fabsf(delta_a_minus_b) > (f_threshold*0.5f) || (fabsf(delta_a_minus_b) > (2*F_Threshold_Val)))						// 下单前最后差价阈值检测
					{
						if (delta_a > delta_b)	delta_a	= delta_b + f_threshold + 0.01f;
						else					delta_b	= delta_a + f_threshold + 0.01f;
					}
				}
				break;
		}// state machine end.


		if ((delta_a - delta_b) > f_threshold && stkHedge_record[index].net_buy_cnt < 5 && stkHedge_record[index].max_to_sel_cnt[0] > 0)
		{
			Category[0]		= F_Sell;																			// safety related data
			Category[1]		= F_Buy;
			f_safety_mode	+= SAFETY_PASS_CODE6;																// safety related data
			priceNow_dw[0]	= price_buy1_dw[0];
			priceNow_dw[1]	= price_sell1_dw[1];
			delta_a			= ((float)priceNow_dw[0] - (float)priceLast_dw[0])/(float)priceLast_dw[0];
			delta_b			= ((float)priceNow_dw[1] - (float)priceLast_dw[1])/(float)priceLast_dw[1];
			if ((priceNow_dw[0] > 0 && priceNow_dw[1] > 0) && ((delta_a - delta_b) > (f_threshold*0.5f) || ((delta_a - delta_b) > (2*F_Threshold_Val))))
			// check twice with buy1 and sell1 price, 0s is not allowed
			{
				DWORD	delt=0;
				int		rt=1;
				if (stkHedge_record[index].max_to_buy_cnt[0] == 0)	rt	= 1;

				if ((stkcode[0][0] == '0') || (stkcode[0][0] == '3') || (stkcode[0][0] == '6'))
				{
					if (priceNow_dw[0] >= 50000)		delt	= 50;
					else if (priceNow_dw[0] >= 20000)	delt	= 30;
					else if (priceNow_dw[0] >= 10000)	delt	= 20;
					else								delt	= 10;
				//	delt	= (((20.0f/(float)priceNow_dw[0]) < 0.001f) ? 20 : 10);
				}
				else																			delt	= ((( 2.0f/(float)priceNow_dw[0]) < 0.001f) ? 2  : 1);
				//if (strategyNo_b[2] != 'x' && (gSysConfig.hedge_no_wait != 1))
					priceSave_dw[0]	= priceNow_dw[0];
					priceNow_dw[0]	= priceNow_dw[0] - delt*rt;

				if ((stkcode[1][0] == '0') || (stkcode[1][0] == '3') || (stkcode[1][0] == '6'))	delt	= (((14.0f/(float)priceNow_dw[1]) < 0.001f) ? 20 : 10);// 20.0f change to 14.0f
				else																			delt	= ((( 2.0f/(float)priceNow_dw[1]) < 0.001f) ? 2  : 1);
				//if (strategyNo_b[2] != 'x' && (gSysConfig.hedge_no_wait != 1))
					priceSave_dw[1]	= priceNow_dw[1];
					priceNow_dw[1]	= priceNow_dw[1] + delt;

				Price[0]	= ((float)priceNow_dw[0])/1000;
				Price[1]	= ((float)priceNow_dw[1])/1000;
				Gddm[0]		= (stkcode[0][0] >= '5' ? gddm[0] : gddm[1]);										// safety related data
				Gddm[1]		= (stkcode[1][0] >= '5' ? gddm[0] : gddm[1]);										// safety related data
				result		= 1;
			}
		}
		else if ((delta_b - delta_a) > f_threshold && stkHedge_record[index].net_buy_cnt > -5 && stkHedge_record[index].max_to_sel_cnt[1] > 0)
		{
			Category[1]		= F_Sell;																			// safety related data
			Category[0]		= F_Buy;
			f_safety_mode	+= SAFETY_PASS_CODE6;																// safety related data
			priceNow_dw[0]	= price_sell1_dw[0];
			priceNow_dw[1]	= price_buy1_dw[1];
			delta_a			= ((float)priceNow_dw[0] - (float)priceLast_dw[0])/(float)priceLast_dw[0];
			delta_b			= ((float)priceNow_dw[1] - (float)priceLast_dw[1])/(float)priceLast_dw[1];
			if ((priceNow_dw[0] > 0 && priceNow_dw[1] > 0) && ((delta_b - delta_a) > (f_threshold*0.5f) || ((delta_b - delta_a) > (2*F_Threshold_Val))))
			// check twice with buy1 and sell1 price, 0s is not allowed
			{
				DWORD	delt=0;
				int		rt=1;
				if (stkHedge_record[index].max_to_buy_cnt[0] == 0)	rt	= 1;

				if ((stkcode[0][0] == '0') || (stkcode[0][0] == '3') || (stkcode[0][0] == '6'))	delt	= (((14.0f/(float)priceNow_dw[0]) < 0.001f) ? 20 : 10);// 20.0f change to 14.0f
				else																			delt	= ((( 2.0f/(float)priceNow_dw[0]) < 0.001f) ? 2  : 1);
				//if (strategyNo_b[2] != 'x' && (gSysConfig.hedge_no_wait != 1))
					priceSave_dw[0]	= priceNow_dw[0];
					priceNow_dw[0]	= priceNow_dw[0] + delt;

				if ((stkcode[1][0] == '0') || (stkcode[1][0] == '3') || (stkcode[1][0] == '6'))
				{
					if 		(priceNow_dw[1] >= 50000)	delt	= 50;
					else if (priceNow_dw[1] >= 20000)	delt	= 30;
					else if (priceNow_dw[1] >= 10000)	delt	= 20;
					else								delt	= 10;
				//  delt	= (((20.0f/(float)priceNow_dw[1]) < 0.001f) ? 20 : 10);
				}
				else									delt	= ((( 2.0f/(float)priceNow_dw[1]) < 0.001f) ? 2  : 1);
				//if (strategyNo_b[2] != 'x' && (gSysConfig.hedge_no_wait != 1))
					priceSave_dw[1]	= priceNow_dw[1];
					priceNow_dw[1]	= priceNow_dw[1] - delt*rt;

				Price[0]		= ((float)priceNow_dw[0])/1000;
				Price[1]		= ((float)priceNow_dw[1])/1000;
				Gddm[0]			= (stkcode[0][0] >= '5' ? gddm[0] : gddm[1]);									// safety related data
				Gddm[1]			= (stkcode[1][0] >= '5' ? gddm[0] : gddm[1]);									// safety related data
				result			= 1;
			}
		}


		///////////////////////// 组合交易立即下单入口 /////////////////////////
		if (result == 1 && f_threshold > 0 && f_safety_mode == SAFETY_PASS_CODE)										// check safety related
		{
		#if (TDX_IS_AVAILABLE == 1)
			(gSendOrders)(gClientID, Category, PriceType, Gddm, Zqdm, Price, Quantity, 2, Result1, ErrInfo1);
		#else
			{	int ret	= sendTradeAnOrder(Category[0], Zqdm[0], priceNow_dw[0], Quantity[0], Category[1], Zqdm[1], priceNow_dw[1], Quantity[1], 2);
				if 		(ret == 0x00)	{ErrInfo1[0][0]	= 0; ErrInfo1[1][0]	= 0;}										// 完全正确执行
				else if (ret == 0x01)	{ErrInfo1[0][0]	= 1; ErrInfo1[1][0]	= 1;}										// 执行第一单出错, 后一单未动作
				else					{ErrInfo1[0][0]	= 0; ErrInfo1[1][0]	= 1;}										// 执行后一单出错 或者其它未知错误
			}
		#endif
			Gddm[0]	= NULL;
			Gddm[1]	= NULL;																								// destory these pointer (safety related)

			if (ErrInfo1[0][0] == 0 && ErrInfo1[1][0] == 0 &&
				strategyNo_b[0] == 'v' && stkcode[1][0] >= '0' && stkcode[1][0] <= '9')
			{
				unsigned char	ch=0;

				///// stock a
				ptr		= readElementOrder(stkOrder_data_arry[j], buf, 8);												// 上次成交价
				//if ((delta_a - delta_b) > (f_threshold*0.5f) || ((delta_a - delta_b) > (2*F_Threshold_Val)))
				//	ptr_1	= dword_to_string_devideBy_1000(price_buy1_dw[0]);											// 买一价格 卖出a
				//else
				//	ptr_1	= dword_to_string_devideBy_1000(price_sell1_dw[0]);
				ptr_1	= dword_to_string_devideBy_1000(priceSave_dw[0]);
				memcpy(ptr, ptr_1, strlen(ptr_1));
				len	= strlen(ptr_1);
				ptr[len]	=',';
				ptr[len+1]	= 0;

				ch	= 0;
				len	= strlen(stkOrder_data_arry[j]);
				for (int k = 2; k < len; k++)																			// checksum calc
					ch	+= (unsigned char)stkOrder_data_arry[j][k];
				*((unsigned char *)&stkOrder_data_arry[j][len])	= ch;
				stkOrder_data_arry[j][len+1]	= 0;																	// end of string

				///// stock b
				ptr		= readElementOrder(stkOrder_data_arry[orderID], buf, 8);										// 上次成交价
				//if ((delta_a - delta_b) > (f_threshold*0.5f) || ((delta_a - delta_b) > (2*F_Threshold_Val)))
				//	ptr_1	= dword_to_string_devideBy_1000(price_sell1_dw[1]);
				//else
				//	ptr_1	= dword_to_string_devideBy_1000(price_buy1_dw[1]);
				ptr_1	= dword_to_string_devideBy_1000(priceSave_dw[1]);
				memcpy(ptr, ptr_1, strlen(ptr_1));
				len	= strlen(ptr_1);
				ptr[len]	=',';
				ptr[len+1]	= 0;

				swprintf(wsz, L"完成一次组合交易");
				F_isXML				= 0;
				tmrVoice_count_down	= 20;
				send_WeChat_bs_message (Category[0], Zqdm[0], Quantity[0], priceSave_dw[0], 0);
				send_WeChat_bs_message (Category[1], Zqdm[1], Quantity[1], priceSave_dw[1], 0);


				// update checksum
				ch	= 0;
				len	= strlen(stkOrder_data_arry[orderID]);
				for (k = 2; k < len; k++)																				// checksum calc
					ch	+= (unsigned char)(stkOrder_data_arry[orderID][k]);
				*((unsigned char *)&stkOrder_data_arry[orderID][len])	= ch;
				stkOrder_data_arry[orderID][len+1]	= 0;																// end of string

				if ( index < (sizeof(stkHedge_record)/sizeof(stkHedge_record[0])))										// range check
				{
					memcpy(stkHedge_record[index].strategyNo,	strategyNo_b,	strlen(strategyNo_b));					// store strategy number, a&b are the same
					memcpy(stkHedge_record[index].stkCode,		stkcode[1],		strlen(stkcode[1]));					// store stock code b
					if (stkHedge_record[index].sell_b == Category[1])	stkHedge_record[index].trade_cnt_dir	= 1;
					else												stkHedge_record[index].trade_cnt_dir++;			// counter for up &down cycle /2
					stkHedge_record[index].net_buy_cnt	+= (Category[1] == F_Buy ? 1 : -1);								// record net buy count of stock B, equals to net sell count of stock A
					stkHedge_record[index].sell_b		= Category[1];													// store buy or sell infor, 0: buy, 1: sell
					if (Category[0] == F_Sell)	stkHedge_record[index].max_to_sel_cnt[0]--;
					else						stkHedge_record[index].max_to_sel_cnt[1]--;

					if ((Category[0] == F_Buy) && (!strcmp("510900", stkcode[0]) || !strcmp("159920", stkcode[0]) || !strcmp("511880", stkcode[0]) || !strcmp("518880", stkcode[0])))
						stkHedge_record[index].max_to_sel_cnt[0]++;
					else if ((Category[1] == F_Buy) && (!strcmp("510900", stkcode[1]) || !strcmp("159920", stkcode[1]) || !strcmp("511880", stkcode[1]) || !strcmp("518880", stkcode[1])))
						stkHedge_record[index].max_to_sel_cnt[1]++;

					GetLocalTime(&st);
					memcpy(&stkHedge_record[index].st, &st, sizeof(st));												// store time stamp
					stkHedge_record[index].checksum	= 0;
					ptr	= &stkHedge_record[index].strategyNo[0];
					for (k = 0; k < (int)((unsigned long)&stkHedge_record[0].checksum - (unsigned long)&stkHedge_record[0].strategyNo[0]); k++)
						stkHedge_record[index].checksum		+= (unsigned int)*((unsigned char *)ptr+k);
				}
				stkMovingState[orderID]	= 0;																			// clear the state machine step.
				f_update_screen			= 1;
				trade_count++;

				if (f_safety_mode == SAFETY_PASS_CODE)
				{	// updata backup buffer 1 & 2 with buffer id: 'index', j, orderID
					unsigned char	*pch;
					unsigned char	*pchdest;

					//// 2 stock orders , backup to buffer 1&2
					memcpy(stkOrder_data_arry1[j], 		stkOrder_data_arry[j], 		sizeof(stkOrder_data_arry[0]));		// backup data 1
					pch		= (unsigned char *)&stkOrder_data_arry [j];
					pchdest	= (unsigned char *)&stkOrder_data_arry2[j];
					for (int k=0; k < sizeof(stkOrder_data_arry2[j]); k++)
						*pchdest++	= (0xff - *pch++);																	// backup data 2, mirror , sum = 0xff
					memcpy(stkOrder_data_arry1[orderID],stkOrder_data_arry[orderID],sizeof(stkOrder_data_arry[0]));		// backup data 1
					pch		= (unsigned char *)&stkOrder_data_arry [orderID];
					pchdest	= (unsigned char *)&stkOrder_data_arry2[orderID];
					for (k=0; k < sizeof(stkOrder_data_arry2[orderID]); k++)
						*pchdest++	= (0xff - *pch++);

					//// 1 hedge record , backup to buffer 1&2
					memcpy(&stkHedge_record1[index], &stkHedge_record[index], sizeof(stkHedge_record[0]));
					pch		= (unsigned char *)&stkHedge_record [index];
					pchdest	= (unsigned char *)&stkHedge_record2[index];
					for (k=0; k < sizeof(stkHedge_record2[index]); k++)
						*pchdest++	= (0xff - *pch++);
					if (_1saveOrderlist() == FALSE)
					{
						cout<<"保存订单文件失败!"<<endl;
						saveErrLoglist("对冲交易保存订单文件失败!");
						system("pause");
						f_order_enable	= 0;																			// disable auto trader
					}
				}
			}
			else if (ErrInfo1[0][0] != 0 && ErrInfo1[1][0] != 0)														// both fail, try later !
			{
				send_WeChat_bs_message (Category[0], strategyNo_a, Quantity[0], priceNow_dw[0], 1);
				send_WeChat_message("TRADE WILL RETRY LATER...");
				swprintf(wsz, L"组合交易返回错误，稍后将重新尝试");
				saveErrLoglist("对冲交易返回错误");
				F_isXML				= 0;
				tmrVoice_count_down	= 20;
			}
			else
			{
				send_WeChat_bs_message (Category[0], strategyNo_a, Quantity[0], priceNow_dw[0], 1);
				send_WeChat_message("TRADE ERROR...AUTO TRADE STOPS ");
				f_order_enable		= 0;																				// disable auto trader
				f_update_screen		= 1;
				swprintf(wsz, L"组合交易出错，自动交易已停止");
				saveErrLoglist("组合交易出错，自动交易已停止");
				F_isXML				= 0;
				tmrVoice_count_down	= 20;
			}
		}

		Gddm[0]	= NULL;
		Gddm[1]	= NULL;
	}


	return result;
}

// quantity & price strategy, mainly handle on quantity now!
// 处理买卖委托量，适合于低位或者高位的仓位管理 (低位买入量放大，高位卖出量放大)
// specified quantity has priority than % sell of holding stock mode
void stock_quanAndPrice_strategy(char *strategyNo, int Category, int *pQuantity, char *stkcode, float percent)
{
	int		qua;
	int		i;

	if (strategyNo[0] != 'v' || strategyNo[2] < '0' || strategyNo[2] > '9')		return;		// not a correct strategy
	switch (strategyNo[1])
	{
		default:	break;						// strategy parameter not ok
		case 'b':
			if (Category == F_Buy)				// 买入建仓模式, "Category == 0" 买入
			{
				qua			= 50 + (*pQuantity) * (int)(strategyNo[2] - '0') / 10;			// 4舍五入
				qua			= (qua / 100) * 100;
				qua			+= *pQuantity;
				*pQuantity	= qua;
			}
			break;

		case 's':
			if (Category == F_Sell)				// 卖出减仓模式, "Category == 1" 卖出
			{
				qua			= 50 + (*pQuantity) * (int)(strategyNo[2] - '0') / 10;			// 4舍五入
				qua			= (qua / 100) * 100;
				qua			+= *pQuantity;
				*pQuantity	= qua;
			}
			break;

		case 'p':								// 当前持仓百分比买卖模式 / 1/10 ~ 10/10 * x %
			for (i = 0; i < 20; i++)
				if (strcmp(stkcode,&stock_storage[i].stkcode[0]) == 0)	break;
			if (i < 20 && percent > 0.0001f && percent < 0.25f && *pQuantity < 100)										// qua < 100 for % rate sell
			{
				qua	= (int)((float)(stock_storage[i].quantity_left * (int)(strategyNo[2]-'0'+1)) * percent);			// x/10 times * percentage
				qua	= ((qua/10+50)/100)*100;
				if ((Category == F_Sell) && (qua > stock_storage[i].quantity_usable))	qua	= stock_storage[i].quantity_usable;
				if (qua < 0)															qua	= 0;
				*pQuantity	= qua;
			}
			break;
	}
}

// called upon data updated!
void stock_moving_status_analyze(void)
{
	DWORD	hi=0;
	DWORD	low=0;
	int		i;
	int		j;


	for (i = 0; i < 22; i++)
	{
		hi		= stkPrice_raw_x1000[i][299];
		low		= stkPrice_raw_x1000[i][299];
		for (j = 299; j >= 0; j--)
		{
			if (stkPrice_raw_x1000[i][j] == 0)			break;
			if (stkPrice_raw_x1000[i][j] > hi)			hi	= stkPrice_raw_x1000[i][j];
			else if (stkPrice_raw_x1000[i][j] < low)	low	= stkPrice_raw_x1000[i][j];
		}

		stkMovingStatus[i].hilow_15F[0]	= hi;
		stkMovingStatus[i].hilow_15F[1]	= low;
		stkMovingStatus[i].priceNow		= stkPrice_raw_x1000[i][299];
		if (hi != low)
			stkMovingStatus[i].f_position	= (float)(stkPrice_raw_x1000[i][299] - low)/(float)(hi-low);		// ~1: 靠近最高点, ~0: 靠近最低点儿

		// calculate the rise up speed, rate in % (15min/ 5min / 3min / 1min)
		if (stkPrice_raw_x1000[i][j+1] != 0)
			// 全部15分钟时间段涨跌幅，如果没到15分钟有多少算多少。// should not be zero as it break from the loop.
			stkMovingStatus[i].up_15F	= 100*((float)stkPrice_raw_x1000[i][299] - (float)stkPrice_raw_x1000[i][j+1])/(float)stkPrice_raw_x1000[i][j+1];

		if (stkPrice_data_5F[i][2] != 0 && stkPrice_raw_x1000[i][200] != 0)
			stkMovingStatus[i].up_5F	= 100*((float)stkPrice_raw_x1000[i][299] - (float)stkPrice_raw_x1000[i][200])/(float)stkPrice_raw_x1000[i][200];
		else
			stkMovingStatus[i].up_5F	= stkMovingStatus[i].up_15F;

		if (stkPrice_data_60s[i][12] != 0 && stkPrice_raw_x1000[i][240] != 0)
			stkMovingStatus[i].up_3F	= 100*((float)stkPrice_raw_x1000[i][299] - (float)stkPrice_raw_x1000[i][240])/(float)stkPrice_raw_x1000[i][240];
		else
			stkMovingStatus[i].up_3F	= stkMovingStatus[i].up_15F;

		if (stkPrice_data_60s[i][14] != 0 && stkPrice_raw_x1000[i][280] != 0)
			stkMovingStatus[i].up_1F	= 100*((float)stkPrice_raw_x1000[i][299] - (float)stkPrice_raw_x1000[i][280])/(float)stkPrice_raw_x1000[i][280];
		else
			stkMovingStatus[i].up_1F	= stkMovingStatus[i].up_15F;

		// fast 15s data calc...
		if (stkPrice_data_15s[i][57] != 0 && stkPrice_raw_x1000[i][284] != 0)
			stkMovingStatus[i].up_15s_3	= 100*((float)stkPrice_raw_x1000[i][289] - (float)stkPrice_raw_x1000[i][284])/(float)stkPrice_raw_x1000[i][284];
		else
			stkMovingStatus[i].up_15s_3	= stkMovingStatus[i].up_15F;

		if (stkPrice_data_15s[i][58] != 0 && stkPrice_raw_x1000[i][289] != 0)
			stkMovingStatus[i].up_15s_2	= 100*((float)stkPrice_raw_x1000[i][294] - (float)stkPrice_raw_x1000[i][289])/(float)stkPrice_raw_x1000[i][289];
		else
			stkMovingStatus[i].up_15s_2	= stkMovingStatus[i].up_15F;
		if (stkPrice_data_15s[i][59] != 0 && stkPrice_raw_x1000[i][294] != 0)
			stkMovingStatus[i].up_15s_1	= 100*((float)stkPrice_raw_x1000[i][299] - (float)stkPrice_raw_x1000[i][294])/(float)stkPrice_raw_x1000[i][294];
		else
			stkMovingStatus[i].up_15s_1	= stkMovingStatus[i].up_15F;
	}
}

// data handler run in every 3 seconds, price updated in "stkPrice_data_arry[][]"
void _2stock_data_process(int start)
{
	SYSTEMTIME	st;
	WORD		delta_ts;


	GetLocalTime(&st);
	delta_ts	= ((st.wHour-timestamp_data_aqusition.wHour)*60 + st.wMinute - timestamp_data_aqusition.wMinute)*60 + st.wSecond - timestamp_data_aqusition.wSecond;
	if (delta_ts >= 3 && ((st.wSecond%3) == 0) && (st.wMilliseconds >= 200) && st.wHour < 15)	// sychnize with sina server at each 3 seconds
	{
		char		url_buf[512];
		CHttpFile	*pfile=NULL;
		char		*pUrl=NULL;

		// link all stock codes together to get all data once (current price)
		memset (url_buf, 0, sizeof(url_buf));
		strcat (url_buf, "http://hq.sinajs.cn/list=");
		pUrl	= url_buf + strlen(url_buf);
		for (int j=0; j<index_order; j++)
		{
			if (stkOrder_data_arry[j][3] >= '5' || (stkOrder_data_arry[j][3] == '1' && stkOrder_data_arry[j][4] == '1') || (stkOrder_data_arry[j][3] == '1' && stkOrder_data_arry[j][4] == '3'))
					memcpy(&pUrl[j*11+0], "s_sh", 4);
			else	memcpy(&pUrl[j*11+0], "s_sz", 4);
			memcpy(&pUrl[j*11+4], &stkOrder_data_arry[j][3], 6);				// 股票代码
			pUrl[j*11+10]	= ',';												// s_sh600xxx,s_sz000xxx,
		}
		strcat (url_buf, "s_sh000001,s_sz399106");								// add the two index

		CInternetSession	session("HttpClient");
		session.SetOption(INTERNET_OPTION_CONNECT_TIMEOUT, 		2000);			// 2秒的连接超时
		session.SetOption(INTERNET_OPTION_SEND_TIMEOUT, 		1000);			// 1秒的发送超时
		session.SetOption(INTERNET_OPTION_RECEIVE_TIMEOUT, 		2000);			// 2秒的接收超时
		session.SetOption(INTERNET_OPTION_DATA_SEND_TIMEOUT, 	1000);			// 1秒的发送超时
		session.SetOption(INTERNET_OPTION_DATA_RECEIVE_TIMEOUT, 2000);			// 2秒的接收超时
		session.SetOption(INTERNET_OPTION_CONNECT_RETRIES, 		1);				// 1次重试

		try{
			pfile	= (CHttpFile *)session.OpenURL(url_buf);
		}catch(CInternetException * m_pException){
			pfile = NULL;
			m_pException->m_dwError;
			m_pException->Delete();
			session.Close();
		}


		if(pfile != NULL)
		{
		#if 0 // sina -> tencent
			DWORD	dwStatusCode;
			pfile->QueryInfoStatusCode(dwStatusCode);
			if(dwStatusCode == HTTP_STATUS_OK)
			{
				CString		content	= "";
				CString		data	= "";
				int			count	= 0;
				int			idx		= 0;

				f_price_raw_updated	= 1;															// set flag , raw updated!
				memcpy(&timestamp_data_aqusition, &st, sizeof(st));									// record the time stamp

				while (pfile->ReadString(data) && (count < 22))
				{
					//printf("%s\n", (LPCTSTR)data);
					idx		= data.Find(",");
					content	= data.Mid(idx+1);
					idx		= content.Find(",");

					// left move, new data put to the end of buffer: [300]
					memcpy(stkPrice_raw_x1000[count], &stkPrice_raw_x1000[count][1], (sizeof(stkPrice_raw_x1000[0])-sizeof(DWORD)));
					stkPrice_raw_x1000[count][sizeof(stkPrice_raw_x1000[0])/sizeof(DWORD)-1]	= char_to_dword_multi_1000((char *)(LPCSTR)(content.Left(idx)));
					if (count == 0)																	// only 1 data in 3 seconds
						if (++stkPrice_raw_cnt > sizeof(stkPrice_raw_x1000[0])/sizeof(DWORD))
							stkPrice_raw_cnt	= sizeof(stkPrice_raw_x1000[0])/sizeof(DWORD);		// point to the last once if data buffer full

					// if 15 seconds reaches
					if ((stkPrice_raw_cnt%5) == 0)
					{
						stkPrice_15s_cnt	= stkPrice_raw_cnt/5;
						for (int j=0; j<60; j++)
							stkPrice_data_15s[count][j]	= (	stkPrice_raw_x1000[count][j*5+4] + stkPrice_raw_x1000[count][j*5+3] + stkPrice_raw_x1000[count][j*5+2] +
														 	stkPrice_raw_x1000[count][j*5+1] + stkPrice_raw_x1000[count][j*5+0] )/5;
					}
					// if 1 minutes reaches
					if ((stkPrice_raw_cnt%20) == 0)
					{
						stkPrice_60s_cnt	= stkPrice_raw_cnt/20;
						for (int j=0; j<15; j++)
							stkPrice_data_60s[count][j]	= (	stkPrice_data_15s[count][j*4+3] + stkPrice_data_15s[count][j*4+2] +
															stkPrice_data_15s[count][j*4+1] + stkPrice_data_15s[count][j*4+0] )/4;
					}
					// if 5 minutes reaches
					if ((stkPrice_raw_cnt%100) == 0)
					{
						stkPrice_5F_cnt	= stkPrice_raw_cnt/100;
						for (int j=0; j<3; j++)
							stkPrice_data_5F[count][j]	= (	stkPrice_data_60s[count][j*5+4] + stkPrice_data_60s[count][j*5+3] + stkPrice_data_60s[count][j*5+2] +
															stkPrice_data_60s[count][j*5+1] + stkPrice_data_60s[count][j*5+0] )/5;
					}

					count++;
				}
			}
		#endif
			pfile->Close();

		} else {
			timer1_count_down	= 30;			// 30s count down to refresh display
			gotoxy(0,30);
			cout<<"无网络联接\n";
		}

		session.Close();
		delete	pfile;
		pfile	= NULL;
	}

	start	= 0;
}


//以下为股票行情获取程序
void _0stock_data_update (char *stkcode)
{
	CHttpFile	*pfile=NULL;
	char		url_buf[128];

	CInternetSession	session("HttpClient");
	session.SetOption(INTERNET_OPTION_CONNECT_TIMEOUT, 		2000);			// 2秒的连接超时
	session.SetOption(INTERNET_OPTION_SEND_TIMEOUT, 		1000);			// 1秒的发送超时
	session.SetOption(INTERNET_OPTION_RECEIVE_TIMEOUT, 		2000);			// 2秒的接收超时
	session.SetOption(INTERNET_OPTION_DATA_SEND_TIMEOUT, 	1000);			// 1秒的发送超时
	session.SetOption(INTERNET_OPTION_DATA_RECEIVE_TIMEOUT, 2000);			// 2秒的接收超时
	session.SetOption(INTERNET_OPTION_CONNECT_RETRIES, 		1);				// 1次重试

	memset (url_buf, 0, sizeof(url_buf));
	if (stkcode[0] >= '5' || (stkcode[0] == '1' && stkcode[1] == '1') || (stkcode[0] == '1' && stkcode[1] == '3'))		// add 上海可转债
			//strcat (url_buf, "http://hq.sinajs.cn/list=sh");
			strcat (url_buf, "http://qt.gtimg.cn/q=sh");
	else	//strcat (url_buf, "http://hq.sinajs.cn/list=sz");
			strcat (url_buf, "http://qt.gtimg.cn/q=sz");
	
	strcat (url_buf, stkcode);

//memset (url_buf, 0, sizeof(url_buf));
//strcat (url_buf, "http://push2.eastmoney.com/api/qt/stock/get?secid=10.10010566"); /* option data is OK */

	try{
		pfile	= (CHttpFile *)session.OpenURL(url_buf);

	}catch(CInternetException * m_pException){
		pfile = NULL;
		m_pException->m_dwError;
		m_pException->Delete();
		session.Close();
	}

	f_safety_mode	= (f_safety_mode<<1);

	if(pfile != NULL && f_safety_mode == 0xA5000000)
	{
		DWORD	dwStatusCode;
		pfile->QueryInfoStatusCode(dwStatusCode);
		if(dwStatusCode == HTTP_STATUS_OK)
		{
			CString		strStockObject[50];						// 33 data, added by 7 to avoid range err!
			CString		content	= "";
			CString		data	= "";
			int			count	= 0;
			int			idx		= 0;


			f_safety_mode	+= SAFETY_PASS_CODE2;
			if (timer1_count_down > 6 && timer1_count_down < 50)
				timer1_count_down = 6;
			while (pfile->ReadString(data) && (count++ <=80))	// limit the loop to avoid dead loop.
			{
				//printf("%s\n", (LPCTSTR)data);
				idx		= data.Find("\"");
				content	= data.Mid(idx+1);
				content.TrimRight("\";");
			}

			count	= 0;
			CString object	= "";
			while (!content.IsEmpty() && count <= 49)			// range check, valid on [0]~[32]
			{
				//idx	= content.Find(",");
				idx	= content.Find("~");
				if (idx >= 0)
				{
					object	= content.Left(idx);
					strStockObject[count++]	= object;
					object	= content.Mid(idx+1);
					content	= object;
				}
				else
				{
					strStockObject[count++]	= content;
					content	= "";
				}
			}

			// search stk price table, store data accordingly
			for (int i=0; i<sizeof(stkPrice_data_arry)/sizeof(stkPrice_data_arry[0]); i++)
			{
				char	buf[20];
				char	*ptr;
				char	*ptr_1;
				WORD	len;

				// find the correct data arry for data saving...
				readElementOrder(stkPrice_data_arry[i], buf, 0);
				if (strcmp (buf,STK_NAME_CH) == 0 || ((unsigned char)stkPrice_data_arry[i][0] == 0))
				{
					f_safety_mode	&= 0xFFFF0000;
					f_safety_mode	+= SAFETY_PASS_CODE3;

					// 股票name,今开盘,昨收盘,当前价,今最高,今最低,卖一价,卖一量,买一价,买一量
					len		= strlen(strStockObject[1]);        // STK_NAME_CH Chinese name
					ptr		= stkPrice_data_arry[i];
					memcpy(ptr, strStockObject[1], len);		// save stock name
					ptr		+= len;
					*ptr++	= ',';
					len		= strlen(strStockObject[5]);
					memcpy(ptr, strStockObject[5], len);		// price open
					ptr		+= len;
					*ptr++	= ',';
					len		= strlen(strStockObject[4]);
					memcpy(ptr, strStockObject[4], len);		// price close day before
					ptr		+= len;
					*ptr++	= ',';
					len		= strlen(strStockObject[3]);
					memcpy(ptr, strStockObject[3], len);		// price now
					ptr		+= len;
					*ptr++	= ',';
					len		= strlen(strStockObject[33]);
					memcpy(ptr, strStockObject[33], len);		// price High
					ptr		+= len;
					*ptr++	= ',';
					len		= strlen(strStockObject[34]);
					memcpy(ptr, strStockObject[34], len);		// price Low
					ptr		+= len;
					*ptr++	= ',';
					len		= strlen(strStockObject[19]);
					memcpy(ptr, strStockObject[19], len);		// Price Sell 1
					ptr		+= len;
					*ptr++	= ',';
					len		= strlen(strStockObject[20]);
					memcpy(ptr, strStockObject[20], len);		// Quantity Sell 1
					ptr		+= len;
					*ptr++	= ',';
					len		= strlen(strStockObject[9]);
					memcpy(ptr, strStockObject[9], len);		// Price buy 1
					ptr		+= len;
					*ptr++	= ',';
					len		= strlen(strStockObject[10]);
					memcpy(ptr, strStockObject[10], len);		// Quantity buy 1
					ptr		+= len;
					*ptr++	= ',';
					len		= 6;
					memcpy(ptr, stkcode, 6);					// stock code
					ptr		+= len;
					*ptr++	= ',';
					*ptr	= 0;								// put flag, end of string.


					// search order list same with current stock code
					for (int j=0; ((j<index_order)/*&&(f_order_enable==0xA55A00a5 && f_trade_inprogress==1)*/); j++)
					{
						char	Zqdm[20];														// param

						f_safety_mode	&= 0xFFFFF000;
						f_safety_mode	+= SAFETY_PASS_CODE4;
						readElementOrder(stkOrder_data_arry[j], Zqdm, 1);
						if (strcmp(Zqdm, stkcode) == 0 && Zqdm[0] != 0 && f_safety_mode == 0xA5A55A00)
						{
							unsigned char	ch=0;												// checksum

							len	= strlen(stkOrder_data_arry[j]);								// checksum code not take into account
							if (stkOrder_data_arry[j][len-2] != ',')
								len	+= 1;														// checksum is 0
							for (int k = 2; k < (len-1); k++)									// checksum calc
								ch	+= (unsigned char)stkOrder_data_arry[j][k];
							if (ch == (unsigned char)stkOrder_data_arry[j][len-1])				// 校验正确
							{
								int			Category;											// param of send order
								int			PriceType;											// param
								char		tmp_gddm[11];										// param
								float		price_order;										// param
								int			Quantity=0;											// param
								char		ErrInfo[256];										// param
								SYSTEMTIME	timestamp;											// record the timestamp of the order sent
								int			orderID;											// id of order set by user under monitoring...
								DWORD		PriceB;												// string to DWORD for comparision
								DWORD		PriceGrid;
								DWORD		PriceLmtHi;
								DWORD		PriceLmtLow;
								char		strategyNo[16];
								DWORD		PriceLastJy=0;
								DWORD		PriceNow=0;
								DWORD		nq=0;
								DWORD		PriceDelta=0;
								DWORD		PriceDrawback=0;
								DWORD		np=100;												// 1% by default



								f_safety_mode	&= 0xFFFFFF00;
								f_safety_mode	+= SAFETY_PASS_CODE5;
								//"0: 编号,1:代码, 2:委托量, 3:基础价, 4:差价, 5:/6:价上下限, 7:策略号, 8: 上次成交价, 9: checksum \0"
								readElementOrder(stkOrder_data_arry[j], buf, 0);
								orderID		= atoi(buf);										// 编号,转换为整型值
								readElementOrder(stkOrder_data_arry[j], Zqdm,1);				// 股票代码
								readElementOrder(stkOrder_data_arry[j], buf, 2);				// 委托数量
								Quantity	= atoi(buf);
								readElementOrder(stkOrder_data_arry[j], buf, 3);				// 基础价
								PriceB		= char_to_dword_multi_1000(buf);
								readElementOrder(stkOrder_data_arry[j], buf, 4);				// 差价
								PriceGrid	= char_to_dword_multi_1000(buf);
								readElementOrder(stkOrder_data_arry[j], buf, 5);				// 价上限
								PriceLmtHi	= char_to_dword_multi_1000(buf);
								readElementOrder(stkOrder_data_arry[j], buf, 6);				// 价下限
								PriceLmtLow	= char_to_dword_multi_1000(buf);
								readElementOrder(stkOrder_data_arry[j], strategyNo, 7);			// 策略号
								readElementOrder(stkOrder_data_arry[j], buf, 8);				// 上次成交价
								PriceLastJy	= char_to_dword_multi_1000(buf);

								// adjust grid according to pric delta for grid mode
								if (PriceGrid > 0)	np	= ((PriceB/PriceGrid)%5000);
								if (np < 4)			np	= 4;									// to avoid devide by 0

								if (	strategyNo[0] == 'v'
									&& (strategyNo[1] == 's'||strategyNo[1] == 'b'||strategyNo[1] == 'p'||strategyNo[1] == '1'||strategyNo[1] == '2')
									&& PriceGrid > 0)
								{
								//	DWORD	PriceAv	= (char_to_dword_multi_1000((char *)(LPCSTR)Price_Buy1)+char_to_dword_multi_1000((char *)(LPCSTR)Price_Sell1))/2;
								//	PriceGrid		= ((PriceLastJy/np + 5)/10)*10;
									PriceGrid		= ((PriceGrid < 20) ? PriceGrid : (((PriceLastJy/np + 5)/10)*10));
								}

								if (stkcode[0] == '0' || stkcode[0] == '3' || stkcode[0] == '6')
								{
									PriceDrawback	= (((2*PriceGrid)/10 + 5)/10)*10;			// 20% window
									PriceDrawback	= PriceDrawback/20;	//4						// change to 1% window,
									if (PriceDrawback < 10)	PriceDrawback	= 0;
								}
								else
								{
									PriceDrawback	= (2*PriceGrid + 5)/10;
									PriceDrawback	= PriceDrawback/4;							// change to 5% window,
								}
								if ((PriceGrid*100) <= PriceB)	PriceDrawback	= 0;			// grid less than 1%, no drawback check, trade immediately

								//PriceDrawback	= 0;											// 2018.11.08, trade immediately for grid trade!!!
								if (strategyNo[0] == 'v' && strategyNo[1] == 't')				// 对冲策略差价 / 差额可能为负, don't care it, just make it works.
									PriceGrid	= 1000;

								// safety data range check
								GetLocalTime(&timestamp);
								if ((timestamp.wHour == timestamp_trade.wHour)	&&				// no trade action in 30 seconds after previous trade,
									((timestamp.wMinute*60 + timestamp.wSecond) <
									(timestamp_trade.wMinute*60 + timestamp_trade.wSecond + timestamp_delay_sec))
								){}
								else if ((Quantity < 0 || Quantity > 4000000)	||				// 400w, long int range [0-429w*1000)
									(PriceB <=0 || PriceB >3000000)				||				// price < 3000rmb
									(PriceGrid <= 0 || PriceGrid > 200000)		||				// grid < 200, > 0
									(PriceLmtHi <= 0 || PriceLmtLow < 0)		||				//
									(PriceLmtHi <= PriceLmtLow)					||				// 最高 > 最低价
									(strategyNo[0] != 'v')						||				// 策略号 vxx
									(orderID >= (sizeof(stkOrder_data_arry)/sizeof(stkOrder_data_arry[0])))
								)
								{
									cout << "order check err!";
									saveErrLoglist("订单边界条件检测超出范围");
								}
								// 添加套利组合下单
								else if (strategyNo[0] == 'v' && strategyNo[1] == 't')
								{
									if (_0stock_hedge_strategy(j, strategyNo))					// search the same group stocks to hedge
									{
										cnt_dn_trm_hedge	= 30;
										timestamp_delay_sec	= 10;
										GetLocalTime(&timestamp_trade);
									}
								}
								else if (/*-- sell --*/
									(f_order_enable==0xA55A00a5 && f_trade_inprogress==1 && Quantity > 0)	&&
									(char_to_dword_multi_1000((char *)(LPCSTR)Price_Buy1) <= PriceLmtHi )	&&
									(char_to_dword_multi_1000((char *)(LPCSTR)Price_Buy1) >= PriceLmtLow)	&&
									((strategyNo[1] == '2') || (char_to_dword_multi_1000((char *)(LPCSTR)Price_Buy1) >= (PriceLastJy + PriceGrid*9/10 + PriceDrawback))) // strategy 2 is for Zhangtingban
								)
								{
									f_safety_mode	&= 0xFFFFFFF0;
									f_safety_mode	+= SAFETY_PASS_CODE6;
									Category		= F_Sell;																		// sell at a new grid
									PriceType		= 0;
									PriceNow		= char_to_dword_multi_1000((char *)(LPCSTR)Price_Buy1);
									if (stkMovingStatus[j].priceStopGrid < PriceNow)
										stkMovingStatus[j].priceStopGrid	= PriceNow;												// set stop price to highest value reaches

									//////////////////////////////////////////////////////////////////////////////////////////
									// grid *n + 1/2 grid check: (0,0.5)*grid => 0 grid sell; [0.5,1)*grid => 0.5 grid sell //
									// up then down sell strategy                                                           //
									//////////////////////////////////////////////////////////////////////////////////////////
									//nq				= 1;// (stkMovingStatus[j].priceStopGrid - PriceLastJy - PriceDrawback)/PriceGrid;
									if (strategyNo[0] == 'v' && strategyNo[1] == '2')
									{
										nq	= 0;
										if (PriceNow >= stkMovingStatus[j].priceStopGrid)	{}											// keep rising ...
										else if (stkMovingStatus[j].priceStopGrid >= (PriceLastJy+PriceGrid) &&
												PriceNow <= (stkMovingStatus[j].priceStopGrid - PriceLastJy/110))						// price decrease 1/3 grid from highest point
											nq	= 1;
									}
									else if (strategyNo[0] == 'v')
									{
										nq				= (stkMovingStatus[j].priceStopGrid - PriceLastJy - PriceDrawback)/PriceGrid;	// optimize sell strategy
										if (PriceNow >= stkMovingStatus[j].priceStopGrid)	{nq	= 0;}									// keep rising ...
										if (nq > 0)																						// falling back ...
										{
											if (PriceNow == (PriceLastJy + nq*PriceGrid))							// sell at n*grid
											{}
											else if (PriceNow <= (stkMovingStatus[j].priceStopGrid - PriceGrid/3))	// price decrease 1/3 grid from highest point
												nq		= (PriceNow - PriceLastJy)/PriceGrid;
											else if (PriceNow < (PriceLastJy + nq*PriceGrid))						// sell at n*grid
												nq		= (PriceNow - PriceLastJy)/PriceGrid + 1;					// sell at the point when price fall into the grid
											else if ((stkMovingStatus[j].priceStopGrid > (PriceLastJy + nq*PriceGrid + PriceGrid/2 + PriceDrawback)) && (PriceNow <= (PriceLastJy + nq*PriceGrid + PriceGrid/2)))
												nq		= (PriceNow - PriceLastJy)/PriceGrid;						// sell > 1/2 grid then back to 1/2
											else
												nq		= 0;														// no sell action
										}
									}

									price_order		= ((float)PriceNow)/1000;
									Quantity		= Quantity * nq;												// 跳空走势, 多格卖出
									stock_quanAndPrice_strategy(strategyNo, Category, &Quantity, stkcode, (float)(nq*(np-1))/(np*np));
									if (stkcode[0] == '0' || stkcode[0] == '3' || stkcode[0] == '6')
									{
										if (nq*PriceGrid >= 100)
										{
											price_order	-= 0.01f;
											PriceDelta	= 10;				// 10: 0.01 $Yuan
										}
									}
									else if (nq*PriceGrid >= 20)
									{
										price_order	-= 0.001f;
										PriceDelta	= 1;
									}
									//PriceDelta		= 0; to sell lower price than buy 1 price / ensure sell out
									if (strategyNo[1] == '2')	PriceDelta		= 20;		// ZTB zhang ting ban strategy

									PriceDrawback	= 0;

									if ((f_safety_mode == SAFETY_PASS_CODE)  && (Quantity>0) && (PriceNow > PriceLastJy) && (PriceNow <= (PriceLastJy + nq*PriceGrid) || !PriceDrawback) && (nq>0&&nq<=5))	// protection code of nq
									{	// 网格回落卖出, possible loss profit of 10%// commented out, 2018/11/8, no delay window for grid trade
										GetLocalTime(&timestamp_trade);
										memset (tmp_gddm, 0, sizeof(tmp_gddm));
										if (	(f_safety_mode == SAFETY_PASS_CODE) && (stkcode[0] >= '5'))		memcpy (tmp_gddm, gddm[0], sizeof(tmp_gddm));
										else if (f_safety_mode == SAFETY_PASS_CODE)								memcpy (tmp_gddm, gddm[1], sizeof(tmp_gddm));

										ErrInfo[0]	= 1;
										if (f_safety_mode == SAFETY_PASS_CODE)
									#if (TDX_IS_AVAILABLE == 1)
											(gSendOrder)(gClientID, Category ,PriceType, tmp_gddm, Zqdm, price_order, Quantity, Result, ErrInfo);
									#else
										{	int ret	= sendTradeAnOrder(Category, Zqdm, (PriceNow - PriceDelta), Quantity, 0, 0, 0, 0, 1);
											ErrInfo[0]	= (ret == 0x00 ? 0 : 1);
										}
									#endif

										memset (tmp_gddm, 0, sizeof(tmp_gddm));														// clear gddm for safety reason
										if (ErrInfo[0] == 0)																		// 委托没有发生错误 (股东错误, 代码错误, 非允许时间等...)
										{
											send_WeChat_bs_message (Category, Zqdm, Quantity, PriceNow, 0);
											stock_bs_voice_play(Category, STK_NAME_CH, Quantity, dword_to_string_devideBy_1000((PriceNow - PriceDelta)));
											stkMovingStatus[j].priceStopGrid	= 0;												// clear stop profit price

											/* !!!update price limit low to (PriceNow -1.8 grid) in vpx mode!!! */
											/* grid trad freely range: [base price - 1.8 grid ~ base price + 2 grid] */
											if (strategyNo[0] == 'v' && strategyNo[1] == 'p')
											{
												ptr		= readElementOrder(stkOrder_data_arry[j], buf, 6);							// price limit low
												ptr_1	= dword_to_string_devideBy_1000((PriceNow >= (PriceB + 3*PriceB/np)) ?
																						(PriceNow - 9*PriceGrid/5) : (PriceB - 9*PriceGrid/5));
												memcpy(ptr, ptr_1, strlen(buf));
											}

											ptr		= readElementOrder(stkOrder_data_arry[j], buf, 8);								// 上次成交价
											ptr_1	= dword_to_string_devideBy_1000(PriceLastJy + nq*PriceGrid);//(PriceNow);		// record the grid price only
											memcpy(ptr, ptr_1, strlen(ptr_1));
											len			= strlen(ptr_1);
											ptr[len]	=',';
											ptr[len+1]	= 0;
											len			= strlen(stkOrder_data_arry[j]);
											ch			= 0;
											for (int k = 2; k < len; k++)															// checksum calc
												ch	+= (unsigned char)stkOrder_data_arry[j][k];
											*((unsigned char *)&stkOrder_data_arry[j][len])	= ch;
											stkOrder_data_arry[j][len+1]	= 0;													// end of string
											if (f_safety_mode == SAFETY_PASS_CODE)
											{
												{	// updata backup buffer 1 & 2
													unsigned char	*pch;
													unsigned char	*pchdest;

													//// 1 stock order , backup to buffer 1&2
													memcpy(stkOrder_data_arry1[j], stkOrder_data_arry[j], sizeof(stkOrder_data_arry[0]));
													pch		= (unsigned char *)&stkOrder_data_arry [j];
													pchdest	= (unsigned char *)&stkOrder_data_arry2[j];
													for (int k=0; k < sizeof(stkOrder_data_arry2[j]); k++)
														*pchdest++	= (0xff - *pch++);												// backup data 2, mirror , sum = 0xff
												}

												if (_1saveOrderlist() == FALSE)
												{
													cout<<"保存订单文件失败!"<<endl;
													saveErrLoglist("保存订单文件失败!");
													system("pause");
													f_order_enable	= 0;															// disable auto trader
												}
											}
											f_update_screen	= 1;
											trade_count++;
										}
										else
										{
											send_WeChat_bs_message (Category, Zqdm, Quantity, PriceNow, 1);
											voiceStr[0]			= 0;
											strcat (voiceStr, "下单卖出返回错误信息,请手动检查");
											string_to_MultiByte(wsz, voiceStr);
											F_isXML				= 0;
											tmrVoice_count_down	= 20;
										}
									}
								}
								else if (
									(strategyNo[1] != '2')	&&																		// except the ztb which does NOT need to buy
									(f_order_enable==0xA55A00a5 && f_trade_inprogress ==1 && Quantity > 0)	&&
									(char_to_dword_multi_1000((char *)(LPCSTR)Price_Sell1) <= PriceLmtHi )	&&
									(char_to_dword_multi_1000((char *)(LPCSTR)Price_Sell1) >= PriceLmtLow)	&&
									(/*(stkMovingStatus[j].priceStopGrid > 0) || */(char_to_dword_multi_1000((char *)(LPCSTR)Price_Sell1) <= (PriceLastJy - PriceGrid*9/10 - PriceDrawback)))
								)// commented out, 2018/11/8, no delay window for grid trade
								{
									f_safety_mode	&= 0xFFFFFFF0;
									f_safety_mode	+= SAFETY_PASS_CODE6;
									Category		= F_Buy;																		// buy at a new grid
									PriceType		= 0;
									PriceNow		= char_to_dword_multi_1000((char *)(LPCSTR)Price_Sell1);
									if (stkMovingStatus[j].priceStopGrid > PriceNow || stkMovingStatus[j].priceStopGrid <= PriceLmtLow)
										stkMovingStatus[j].priceStopGrid	= PriceNow;												// set stop price to lowest value reaches
									nq				= (PriceLastJy - stkMovingStatus[j].priceStopGrid - PriceDrawback)/PriceGrid;
									if (PriceNow <= stkMovingStatus[j].priceStopGrid)	{nq	= 0;}									// keep falling ...
									if (nq > 0)																						// rising up ...
									{
										if (PriceNow == (PriceLastJy - nq*PriceGrid))							// buy at n*grid
										{}
										else if (PriceNow > (PriceLastJy - nq*PriceGrid))						// buy at n*grid
											nq		= (PriceLastJy - PriceNow)/PriceGrid + 1;
										else if ((stkMovingStatus[j].priceStopGrid < (PriceLastJy - nq*PriceGrid - PriceGrid/2 - PriceDrawback)) && (PriceNow >= (PriceLastJy - nq*PriceGrid - PriceGrid/2)))
											nq		= (PriceLastJy - PriceNow)/PriceGrid;						// buy: < 1/2 grid then rising to 1/2
										else
											nq		= 0;														// no sell action
									}

									price_order		= ((float)PriceNow)/1000;														// 跳空走势, 多格买入
									Quantity		= Quantity * nq;
									stock_quanAndPrice_strategy(strategyNo, Category, &Quantity, stkcode, ((float)nq)/np);
									if (stkcode[0] == '0' || stkcode[0] == '3' || stkcode[0] == '6')
									{
										if (nq*PriceGrid >= 400)	// 400: 0.4 yuan
										{
											price_order	+= 0.01f;
											PriceDelta	= 10;		// sell1 + 0.01
										}
									}
									else if (nq*PriceGrid >= 20)
									{
										price_order	+= 0.001f;
										PriceDelta	= 1;
									}
									//PriceDelta		= 0;		// 2018/11/8, no delay window for grid trade
									PriceDrawback	= 0;			// 2018/11/8, no delay window for grid trade

									if (	(f_safety_mode == SAFETY_PASS_CODE)
										&& (Quantity>0) && (PriceNow < PriceLastJy)
										&& (PriceNow >= (PriceLastJy - nq*PriceGrid) || !PriceDrawback)
										&& (nq > 0 && nq <= 5)	)									// protection code of nq
									{	// 网格回升买入// function commented out, 2018/11/8, no delay window for grid trade
										GetLocalTime(&timestamp_trade);
										memset (tmp_gddm, 0, sizeof(tmp_gddm));
										if (	(f_safety_mode == SAFETY_PASS_CODE) && (stkcode[0] >= '5'))		memcpy (tmp_gddm, gddm[0], sizeof(tmp_gddm));
										else if (f_safety_mode == SAFETY_PASS_CODE)								memcpy (tmp_gddm, gddm[1], sizeof(tmp_gddm));

										ErrInfo[0]	= 1;
										if (f_safety_mode == SAFETY_PASS_CODE)
									#if (TDX_IS_AVAILABLE == 1)
											(gSendOrder)(gClientID, Category ,PriceType, tmp_gddm, Zqdm, price_order, Quantity, Result, ErrInfo);
									#else
										{	int ret	= sendTradeAnOrder(Category, Zqdm, (PriceNow + PriceDelta), Quantity, 0, 0, 0, 0, 1);
											ErrInfo[0]	= (ret == 0x00 ? 0 : 1);
										}
									#endif
										memset (tmp_gddm, 0, sizeof(tmp_gddm));
										if (ErrInfo[0] == 0)
										{
											send_WeChat_bs_message (Category, Zqdm, Quantity, PriceNow, 0);
											stock_bs_voice_play(Category, STK_NAME_CH, Quantity, dword_to_string_devideBy_1000((PriceNow + PriceDelta)));
											stkMovingStatus[j].priceStopGrid	= 0;												// clear stop profit price
											ptr		= readElementOrder(stkOrder_data_arry[j], buf, 8);								// 上次成交价
											ptr_1	= dword_to_string_devideBy_1000(PriceLastJy - nq*PriceGrid);//(PriceNow);		// record grid price only
											memcpy(ptr, ptr_1, strlen(ptr_1));
											len			= strlen(ptr_1);
											ptr[len]	=',';
											ptr[len+1]	= 0;
											len			= strlen(stkOrder_data_arry[j]);
											ch			= 0;
											for (int k = 2; k < len; k++)															// checksum calc
												ch	+= (unsigned char)stkOrder_data_arry[j][k];
											*((unsigned char *)&stkOrder_data_arry[j][len])	= ch;
											stkOrder_data_arry[j][len+1]	= 0;													// end of string
											if (f_safety_mode == SAFETY_PASS_CODE)
											{
												{	// updata backup buffer 1 & 2
													unsigned char	*pch;
													unsigned char	*pchdest;

													//// 1 stock order , backup to buffer 1&2
													memcpy(stkOrder_data_arry1[j], stkOrder_data_arry[j], sizeof(stkOrder_data_arry[0]));
													pch		= (unsigned char *)&stkOrder_data_arry [j];
													pchdest	= (unsigned char *)&stkOrder_data_arry2[j];
													for (int k=0; k < sizeof(stkOrder_data_arry2[j]); k++)
														*pchdest++	= (0xff - *pch++);												// backup data 2, mirror , sum = 0xff
												}

												if (_1saveOrderlist() == FALSE)
												{
													cout<<"保存订单文件失败!"<<endl;
													saveErrLoglist("保存订单文件失败!");
													system("pause");
													f_order_enable	= 0;															// disable auto trader
												}
											}
											f_update_screen	= 1;
											trade_count++;
										}
										else
										{
											send_WeChat_bs_message (Category, Zqdm, Quantity, PriceNow, 1);
											voiceStr[0]			= 0;
											strcat (voiceStr, "下单买入返回错误信息,请手动检查");
											string_to_MultiByte(wsz, voiceStr);
											F_isXML				= 0;
											tmrVoice_count_down	= 20;
											saveErrLoglist("下单买入返回错误信息");
										}
									}
								}
							}
						}
						else{}
					}

					break;					// found stock and check if any order triggers.
				}
			}
		}

		pfile->Close();

	} else {
		timer1_count_down	= 30;			// 30s count down to refresh display
		gotoxy(0,30);
		cout<<"无网络联接\n";
	}


	session.Close();
	delete	pfile;
	pfile	= NULL;
	f_safety_mode	= (f_safety_mode&0xFF000000);
	return;
}

void _tsk_voice_player (PVOID param)
{
//	if (FAILED(CoInitialize(NULL)))		return;

	while (1)
	{
#if 0
		if (tmrVoice_count_down > 0)
		{
			ISpObjectToken*		pSpObjectToken	= NULL;
			ISpVoice*			pVoice			= NULL;

		    HRESULT hr	= CoCreateInstance(CLSID_SpVoice, NULL, CLSCTX_ALL, IID_ISpVoice, (void **)&pVoice);		// 初始化SAPI
		    if (SUCCEEDED(SpFindBestToken(SPCAT_VOICES, L"language=804", NULL, &pSpObjectToken)))					// 804代表中文
		    {
				pVoice->SetVoice		(pSpObjectToken);															// 设置使用的语音库
				pVoice->SetRate			(-2);																		// 语速
				pVoice->SetVolume		(0);																		// mute
				pSpObjectToken->Release	();
		    }
		    else	break;

		    if (SUCCEEDED(hr))
			{
				pVoice->SetVolume		(90);
				pVoice->Speak			(wsz, (SPF_ASYNC|F_isXML), NULL);
		    }

			while (tmrVoice_count_down-- != 0 && tmrVoice_count_down < 50)	Sleep(1000);							// timer out or command to stop
		    pVoice->Release	();
	        pVoice				= NULL;
	        pSpObjectToken		= NULL;
    		tmrVoice_count_down	= 0;
    	}

	//	if (tmrVoice_count_down >= 50)	tmrVoice_count_down	= 0;
	//  if (f_exit_programm == 0xa55a)	break;
#endif
		Sleep(100);
	}

//    CoUninitialize();
}

void _tsk_keyIn (PVOID param)
{
	char m[20];

    while (1)
	{
		Sleep(1000);

		WaitForSingleObject(hMutex, INFINITE);
		f_keyDn	= 0;
		ReleaseMutex(hMutex);
		if (f_exit_programm == 0xa55a)	return;
		gets(m);
		WaitForSingleObject(hMutex, INFINITE);
		f_keyDn	= 1;
		ReleaseMutex(hMutex);
    }
}

void _tsk_stock_data_update (PVOID param)
{
	char		str_stk[10]="510050";
	WORD		count=20;
	int			start=1;
	SYSTEMTIME	st;
	int			f_tmr_1second;
	WORD		tmr_second=0;


	while (1)
	{
		GetLocalTime(&st);
		f_tmr_1second	= 0;
		if (st.wSecond != tmr_second)
		{
			tmr_second		= st.wSecond;
			f_tmr_1second	= 1;																// flag for each second
		}
		if (f_tmr_1second == 1)
		{
			if (g_tmrPreOrder > 0)											g_tmrPreOrder--;
			if (g_tst_version_tmrDn > 0 && (--g_tst_version_tmrDn == 0))	f_exit_programm		= 0xa55a;
			if (cnt_dn_trm_hedge > 0)
			{
				if (--cnt_dn_trm_hedge == 0)	timestamp_delay_sec	= 30;						// return back to 30 seconds
				else							timestamp_delay_sec	= 10;						// temparally change to 10s
			}

			if (--cnt_dn_trm_WeChat == 0)
			{
				cnt_dn_trm_WeChat	= gSysConfig.timer_wechat*60;
				send_WeChat_message("SOFTWARE RUNNING...");
				if ((ghWnd != NULL) && (GetWndHwnd("XIADAN.EXE") != NULL || GetWndHwnd("xiadan.exe") != NULL))
				{
					ShowWindow 			(ghWnd, SW_SHOWNORMAL);
					SetForegroundWindow (ghWnd);
					locate_stock_blank_area();
				}
			}

			if (hedge_display_tmr1 > 0 && (--hedge_display_tmr1 == 0))	hedge_display_index++;
			if (hedge_display_index >= hedge_display_No)				hedge_display_index	= 0;
			for (int i=0; i<index_order; i++)
			{
				if (stkHedge_tmrDn[i] > 0)			stkHedge_tmrDn[i]--;						// timer counter down to 0
				if (stkHedge_80threstmrDn[i] > 1)	stkHedge_80threstmrDn[i]--;					// timer counter down to 1
			}

			// refresh 3rd part trade software, at each --: xx : 00
		#if (TDX_IS_AVAILABLE == 0)
			if (--trade_refresh_tmr <= 0)
			{
				trade_refresh_tmr	= 300;														// max 5 mins to refresh
				if ((ghWnd != NULL) && (GetWndHwnd("XIADAN.EXE") != NULL || GetWndHwnd("xiadan.exe") != NULL))
				{
					ShowWindow 			(ghWnd, SW_SHOWNORMAL);
					while (!SetForegroundWindow (ghWnd)){}
				#if (ZYGJ_XY_ACCOUNT == 1)
					locate_stock_blank_area();
					mouse_event (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );
					Sleep(100);
					key_send_string		("E",	100);
				#else
					locate_stock_blank_area();
					key_send_function	(VK_F2, 1000);
					key_send_string		("R",	100);
					key_send_function	(VK_F1, 1000);
				#endif
					if ((gSysConfig.stkcode.x > 0) && (POSITION_ADJ_EN == 1))
					{
						key_send_string		("W",	1000);
						key_send_function	(VK_F5, 500);
					//	account_stock_info_update(FALSE);
					}
					key_send_string		("R",	100);
				#if (ZYGJ_XY_ACCOUNT == 1)
					open_menu_1_2();
				#endif
				}
			}
		#endif
		}


		if (f_price_raw_updated == 1)	stock_moving_status_analyze();							// updated in every 3 seconds
		else							Sleep (100);
		f_price_raw_updated	= 0;
		f_trade_inprogress	= 1;

#define offline_test    0
		if(
#if offline_test == 1
#else
		    (st.wDayOfWeek < 1 || st.wDayOfWeek > 5)	||										// 非交易日
#endif
			(st.wHour < 9 	|| st.wHour >= 15)			||										// 非交易时段
			(st.wHour == 9  && st.wMinute < 30)			||										// 早盘, 集合竞价时间段禁止委托(价格变化大且不能立即成交且不可撤单)
			(st.wHour == 11 && st.wMinute >= 30)		||										// 午间休息时间段
			(st.wHour >= 12 && st.wHour < 13)			||										// 午间休息时间段
			(st.wHour == 14 && ((st.wMinute == 56 && st.wSecond > 30) || st.wMinute >= 57)))	// 尾盘集合竞价时间段
			f_trade_inprogress	= (f_test_mode > 0 ? 1 : 0);
		if (f_exit_programm == 0xa55a)	return;
		WaitForSingleObject(hMutex, INFINITE);

		if (++count >= index_order)	count	= 0;
		if (index_order > 0)		memcpy(str_stk, &stkOrder_data_arry[count][3], 6);			// 0-1: order id  2: ','  3-8: stock code
		str_stk[6]	= 0;
		if (stkOrder_data_arry[count][0] 		>= '0'	&&										// check on order ID, 0~19
			stkOrder_data_arry[count][0] 		<= '1'	&&
			stkOrder_data_arry[count][1] 		>= '0'	&&
			stkOrder_data_arry[count][1] 		<= '9'	&&
			stkOrder_data_arry[count][2] 		== ','	&&										// seperator ',' check
			(str_stk[0] >= '0' && str_stk[0] 	<= '6')	&&										// "699999"
			(str_stk[1] >= '0' && str_stk[1] 	<= '9')	&&
			(str_stk[2] >= '0' && str_stk[2] 	<= '9')	&&
			(str_stk[3] >= '0' && str_stk[3] 	<= '9')	&&
			(str_stk[4] >= '0' && str_stk[4] 	<= '9')	&&
			(str_stk[5] >= '0' && str_stk[5] 	<= '9'))
		{
			f_safety_mode	= (f_safety_mode>>1);
			if (st.wHour == 14 && ((st.wMinute == 56 && st.wSecond > 30) || st.wMinute >= 57))	f_safety_mode	= SAFETY_PASS_CODE0;	// 集合竞价时间段
			else																				_0stock_data_update(str_stk);
		}

		//if (f_trade_inprogress)		_2stock_data_process(start);
		start	= 0;
		ReleaseMutex(hMutex);
	}
}

int _0main(int argc, char* argv[])
{
	WORD			i=0;
	WORD			j=0;
	int				next=0;

	memset(safetyArea1, 				0, sizeof(safetyArea1));
	memset(safetyArea2, 				0, sizeof(safetyArea2));
	memset(safetyArea3, 				0, sizeof(safetyArea3));
	memset(safetyArea4, 				0, sizeof(safetyArea4));
	memset(safetyArea5, 				0, sizeof(safetyArea5));
	memset(safetyArea6, 				0, sizeof(safetyArea6));
	memset(safetyArea7, 				0, sizeof(safetyArea7));
	memset(safetyArea8, 				0, sizeof(safetyArea8));
	memset(safetyArea9, 				0, sizeof(safetyArea9));
	memset(stkOrder_data_arry, 			0, sizeof(stkOrder_data_arry));
	memset(stkPrice_data_arry, 			0, sizeof(stkPrice_data_arry));
	memset(stkPrice_raw_x1000, 			0, sizeof(stkPrice_raw_x1000));
	memset(stkPrice_data_15s, 			0, sizeof(stkPrice_data_15s));
	memset(stkPrice_data_60s, 			0, sizeof(stkPrice_data_60s));
	memset(stkPrice_up_spd_x15s,		0, sizeof(stkPrice_up_spd_x15s));
	memset(stkPrice_up_acc_x15s,		0, sizeof(stkPrice_up_acc_x15s));
	memset(stkPrice_up_spd_x1F, 		0, sizeof(stkPrice_up_spd_x1F));
	memset(stkPrice_up_acc_x1F, 		0, sizeof(stkPrice_up_acc_x1F));
	memset(stkPrice_up_spd_x5F, 		0, sizeof(stkPrice_up_spd_x5F));
	memset(stkMovingState, 				0, sizeof(stkMovingState));
	memset(stkMovingStatus, 			0, sizeof(stkMovingStatus));
	memset(stkHedge_record, 			0, sizeof(stkHedge_record));
	memset(stkHedge_priceDelta, 		0, sizeof(stkHedge_priceDelta));
	memset(stkHedge_tmrDn, 				0, sizeof(stkHedge_tmrDn));
	memset(stkHedge_80threstmrDn, 		0, sizeof(stkHedge_80threstmrDn));
	memset(gTempStr, 					0, sizeof(gTempStr));
	memset(test_param, 					0, sizeof(test_param));
	memset(&account_data, 				0, sizeof(account_data));
	memset(&timestamp_data_aqusition, 	0, sizeof(timestamp_data_aqusition));
	memset(&timestamp_trade, 			0, sizeof(timestamp_trade));
	memset(&gSysConfig, 				0, sizeof(gSysConfig));
	memset(errlist, 					0, sizeof(errlist));
	memset(hedge_display_buffer, 		0, sizeof(hedge_display_buffer));
	memset(stock_storage, 				0, sizeof(stock_storage));

	safetyArea8[0]		= 0;
	ghConsoleOut		= GetStdHandle(STD_OUTPUT_HANDLE);
	tmrVoice_count_down	= 0;
	f_price_raw_updated	= 0;
	f_exit_programm		= 0;
	f_test_mode			= 0;
	f_order_enable		= 0;
	g_tst_version_tmrDn	= 0;												// 测试版标志及倒计时
	if (!_1uploadOrderlist())	{system	("pause");	return 0; }				// read system data, eg, coord of stock number
	stk_num_p.x			= gSysConfig.stkcode.x;
	stk_num_p.y			= gSysConfig.stkcode.y;
	cnt_dn_trm_WeChat	= gSysConfig.timer_wechat*60;


	if (DBG_test_interface() == FALSE)	return 0;
#if (TDX_IS_AVAILABLE == 0)
	if (account_stock_info_update(TRUE))
	{
		cout <<"======================================="<<endl;
		cout <<"股票代码    持仓量    可用量     成本价"<<endl;
		for (i=0; i<20; i++)
		{
			if (stock_storage[i].stkcode[0] == 0)	break;
			cout<<(i%10)<<" "<<&stock_storage[i].stkcode[0];
			printf("  %8d", stock_storage[i].quantity_left);
			printf("  %8d", stock_storage[i].quantity_usable);
			printf("  %9.3f\n", stock_storage[i].price_base);
		}
		cout <<"======================================="<<endl;
		cout <<""<<endl;
		Sleep(8000);
	}
#endif
	send_WeChat_message("PROGRAMM STARTUP...");
	if ((strcmp(account_data.TradeAccount, "8937293") != 0) && !HDiskSNVerifyOK())
	{
		g_tst_version_tmrDn	= 600;											// 10 minutes down timer
		cout << "测试版本, 10分钟后程序自动关闭";
	}
//_account_retry:
	next++;
	if (!getAccountData(next))
	{
#if (TDX_IS_AVAILABLE == 1)
		cout << "找不到账户文件";
		system	("pause");
		return 0;
#endif
	}

#if (TDX_IS_AVAILABLE == 1)
	if (account_data.AccountNo[0] == 0)
	{
		cout << "首次登陆，输入账户和资金账号\n";
		cout << "1.请输入登录账号，回车结束\n";
		gets(account_data.AccountNo);
		cout << "2.请输入资金账号，回车结束\n";
		gets(account_data.TradeAccount);
		if (account_data.TradeAccount[0] == 0)
			memcpy(account_data.TradeAccount, account_data.AccountNo, sizeof(account_data.AccountNo));
		saveAccountNo();
	}

	if (account_data.JyPassword[0] == 0)
	{
		cout << "登录账号: ****" <<&account_data.AccountNo[4]<<endl;
		cout << "请输入登录密码，回车结束\n";
		SetConsoleColor(0x66);
		gets(account_data.JyPassword);
		SetConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
		memcpy(account_data.TxPassword, account_data.JyPassword, sizeof(account_data.JyPassword));
	}



	writeDLL_file		(account_data.AccountNo);																			// update DLL file if account changes
	HMODULE HMODULE1								= LoadLibrary (getFileAndDirctory("trade.dll"));						// 载入dll, 所有4个dll都要复制到debug和release目录下, 必须采用多字节字符集编程设置
	OpenTdxDelegate				OpenTdx				= (OpenTdxDelegate)GetProcAddress			(HMODULE1, "OpenTdx");
	CloseTdxDelegate			CloseTdx			= (CloseTdxDelegate)GetProcAddress			(HMODULE1, "CloseTdx");
	LogonDelegate				Logon				= (LogonDelegate)GetProcAddress				(HMODULE1, "Logon");
	LogoffDelegate				Logoff				= (LogoffDelegate)GetProcAddress			(HMODULE1, "Logoff");
	QueryDataDelegate			QueryData			= (QueryDataDelegate)GetProcAddress			(HMODULE1, "QueryData");
	SendOrderDelegate			SendOrder			= (SendOrderDelegate)GetProcAddress			(HMODULE1, "SendOrder");
	CancelOrderDelegate			CancelOrder			= (CancelOrderDelegate)GetProcAddress		(HMODULE1, "CancelOrder");
	GetQuoteDelegate			GetQuote			= (GetQuoteDelegate)GetProcAddress			(HMODULE1, "GetQuote");
	RepayDelegate				Repay				= (RepayDelegate)GetProcAddress				(HMODULE1, "Repay");
	QueryDatasDelegate			QueryDatas			= (QueryDatasDelegate)GetProcAddress		(HMODULE1, "QueryDatas");
	QueryHistoryDataDelegate	QueryHistoryData	= (QueryHistoryDataDelegate)GetProcAddress	(HMODULE1, "QueryHistoryData");
	SendOrdersDelegate			SendOrders			= (SendOrdersDelegate)GetProcAddress		(HMODULE1, "SendOrders");
	CancelOrdersDelegate		CancelOrders		= (CancelOrdersDelegate)GetProcAddress		(HMODULE1, "CancelOrders");
	GetQuotesDelegate			GetQuotes			= (GetQuotesDelegate)GetProcAddress			(HMODULE1, "GetQuotes");
	gSendOrder										= SendOrder;
	gSendOrders										= SendOrders;
	gQueryData										= QueryData;
	gCancelOrder									= CancelOrder;


	char	*ErrInfo	= new char[256];

	OpenTdx();														//打开通达信,OpenTdx在整个应用程序中只能被调用一次,不能多次调用
	memset(&Result[0],0,1000);
	int ClientID	= Logon(account_data.IP, account_data.Port, account_data.Version, account_data.YybID,
							account_data.AccountNo, account_data.TradeAccount, account_data.JyPassword, account_data.TxPassword, ErrInfo);


	if(ClientID == -1)
	{
		cout <<"账户 "<<next<<" 无法登陆" << endl;
		cout <<ErrInfo << endl;
		//cout <<"将查找备用账户登陆，文件名: accountn1/n2.txt"<< endl;
		system	("pause");

		if (next < 1)												// try account next
		{
			CloseTdx ();											//关闭通达信,CloseTdx在整个应用程序中只能被调用一次,不能多次调用
			delete[] ErrInfo;
			FreeLibrary(HMODULE1);
			//goto _account_retry;
		}

		cout << ErrInfo << endl;									//登录失败
	}
	else
#endif
	{
	#if (TDX_IS_AVAILABLE == 1)
		gClientID	= ClientID;
		memset(&Result[0],0,1000);
		QueryData(ClientID, 0, Result, ErrInfo);				//查询资金

		memset(&Result[0],0,1000);
		QueryData(ClientID, 5, Result, ErrInfo);				//查询股东代码
		for (i = 0, j = 0; i < 1000; i++)
		{
			if (Result[i] == '\n')
			{
				gddm[j][10]	= '\0';
				memcpy(&gddm[j++][0],&Result[i+1],10);
			}

			if (j >= 2)
				break;
		}

		cout << "\n\n\n股东代码:\n"<<Result << " " << ErrInfo;
		us_Delay(1000*100);
		/// <summary>
		/// 下委托交易证券
		/// <param name="Category">表示委托的种类，0买入 1卖出  2融资买入  3融券卖出   4买券还券   5卖券还款  6现券还券</param>
		/// <param name="PriceType">表示报价方式 0上海限价委托 深圳限价委托 1(市价委托)深圳对方最优价格  2(市价委托)深圳本方最优价格  3(市价委托)深圳即时成交剩余撤销  4(市价委托)上海五档即成剩撤 深圳五档即成剩撤 5(市价委托)深圳全额成交或撤销 6(市价委托)上海五档即成转限价
		/// <param name="Gddm">股东代码, 交易上海股票填上海的股东代码；交易深圳的股票填入深圳的股东代码</param>
		/// void  SendOrder(int ClientID, int Category ,int PriceType,  char* Gddm,  char* Zqdm , float Price, int Quantity,  char* Result, char* ErrInfo);
		//memset(&Result[0],0,1000);
		//SendOrder(ClientID, 1, 0, gddm[0], "510050", 2.8f, 100, Result, ErrInfo);
		//if (ErrInfo[0] == 0)
		//	readElementTradeResult(Result, Result_new, 6);
		//cout << "\n\n\n下单结果:\n" << Result << " " << ErrInfo;

		us_Delay(1000*100);
		memset(&Result[0],0,1000);
		QueryData(ClientID, 1, Result, ErrInfo);
		cout << "\n\n\n股份:\n" << Result << " " << ErrInfo;

		memset(&Result[0],0,1000);
		QueryData(ClientID, 2, Result, ErrInfo);
		cout << "\n\n\n当日委托:\n" << Result << " " << ErrInfo;

		memset(&Result[0],0,1000);
		QueryData(ClientID, 3, Result, ErrInfo);
		cout << "\n\n\n当日成交:\n" << Result << " " << ErrInfo;

		memset(&Result[0],0,1000);
		QueryData(ClientID, 4, Result, ErrInfo);

		//if (ErrInfo[0] == 0)
		//{
		//	if (readElementTradeResult(Result, Result_new, 27))		// 34 交易所代码 sh 1 sz 0
		//	{
		//		memset(&Result[0],0,1000);
		//		(gCancelOrder)(gClientID, ((ErrInfo[0] == 0) ? "1" : "0"), Result_new, Result, ErrInfo);
		//	}
		//}
		cout << "\n\n\n可撤单:\n" << Result << " " << ErrInfo;
		cout << "\n\n"<<endl;
		memset(&Result[0],0,2048);
		if (ClientID != -1)	system	("pause");						// 按任意键继续......
	#endif
		system	("cls");
		init_display_double_buffer();


		/*-- start KEY task, stock data update --*/
		f_safety_mode		= SAFETY_PASS_CODE0;					// write the initial step of safety password
		trade_refresh_tmr	= 10;									// refresh trade software in 10 seconds
		timer1_count_down	= 64;									// 64-50+6=20 seconds
		_beginthread(_tsk_keyIn, 				0, NULL);
		_beginthread(_tsk_stock_data_update, 	0, NULL);
		_beginthread(_tsk_voice_player, 		0, NULL);
		hMutex	= CreateMutex(NULL, FALSE,"screen");


		/*-- main task: i/o input handler, display, order setting etc. --*/
		while (f_exit_programm != 0xa55a)							// user request to exit
		{
			SYSTEMTIME	st;

			WaitForSingleObject(hMutex, INFINITE);
			_2stock_disp_handler();
			_2main_hmi_handler();
			ReleaseMutex(hMutex);

			GetLocalTime(&st);
			if (st.wMilliseconds <= 980)		Sleep(980-st.wMilliseconds);
			GetLocalTime(&st);
			while (st.wMilliseconds >= 800)		GetLocalTime(&st);
			if (st.wMonth >= 4 && st.wYear>= 2019 && (strcmp(account_data.TradeAccount, "8937293") != 0))			// 使用时间限制
			{
				cout<<"软件版本已到期！"<<endl;
				system	("pause");
				break;
			}
		}
	#if (TDX_IS_AVAILABLE == 1)
		Logoff(ClientID);											// 注销
	#endif
	}

#if (TDX_IS_AVAILABLE == 1)
	CloseTdx ();													// 关闭通达信,CloseTdx在整个应用程序中只能被调用一次,不能多次调用
	delete[] ErrInfo;
	FreeLibrary(HMODULE1);
#endif
	system("pause");
	return 0;
}
void _0debug_main(void)
{}

int main(int argc, char* argv[])
{
	return (_0main(0,0));
}

//以下程序是获得硬盘序列号
#define   DFP_GET_VERSION			0x00074080
#define   DFP_SEND_DRIVE_COMMAND	0x0007c084
#define   DFP_RECEIVE_DRIVE_DATA	0x0007c088
#pragma pack(1)
typedef	struct	_GETVERSIONOUTPARAMS   {
	BYTE   bVersion;     		//   Binary   driver   version.　　
	BYTE   bRevision;     		//   Binary   driver   revision.　　
	BYTE   bReserved;     		//   Not   used.　　
	BYTE   bIDEDeviceMap;   	//   Bit   map   of   IDE   devices.　　
	DWORD   fCapabilities;   	//   Bit   mask   of   driver   capabilities.　　
	DWORD   dwReserved[4];   	//   For   future   use.　　
}   GETVERSIONOUTPARAMS,   *PGETVERSIONOUTPARAMS,   *LPGETVERSIONOUTPARAMS;

typedef struct _IDEREGS {
	BYTE   bFeaturesReg;     	//   Used   for   specifying   SMART   "commands ".　　
	BYTE   bSectorCountReg;   	//   IDE   sector   count   register　　
	BYTE   bSectorNumberReg;   	//   IDE   sector   number   register　　
	BYTE   bCylLowReg;       	//   IDE   low   order   cylinder   value　　
	BYTE   bCylHighReg;     	//   IDE   high   order   cylinder   value　　
	BYTE   bDriveHeadReg;     	//   IDE   drive/head   register　　
	BYTE   bCommandReg;     	//   Actual   IDE   command.　　
	BYTE   bReserved;       	//   reserved   for   future   use.     Must   be   zero.　　
}   IDEREGS,   *PIDEREGS,   *LPIDEREGS;


typedef   struct   _SENDCMDINPARAMS   {
	DWORD   cBufferSize;     	//   Buffer   size   in   bytes　　
	IDEREGS   irDriveRegs;     	//   Structure   with   drive   register   values.　　
	BYTE   bDriveNumber;     	//   Physical   drive   number   to   send　　
	//   command   to   (0,1,2,3).　　
	BYTE   bReserved[3];    	//   Reserved   for   future   expansion.　　
	DWORD   dwReserved[4];     	//   For   future   use.　　
	//BYTE     bBuffer[1];   	//   Input   buffer.　　
}   SENDCMDINPARAMS,   *PSENDCMDINPARAMS,   *LPSENDCMDINPARAMS;


typedef   struct   _DRIVERSTATUS   {
	BYTE   bDriverError;    	//   Error   code   from   driver,　　
	//   or   0   if   no   error.　　
	BYTE   bIDEStatus;       	//   Contents   of   IDE   Error   register.　　
	//   Only   valid   when   bDriverError　　
	//   is   SMART_IDE_ERROR.　　
	BYTE   	bReserved[2];     	//   Reserved   for   future   expansion.　　
	DWORD   dwReserved[2];     	//   Reserved   for   future   expansion.　　
}   DRIVERSTATUS,   *PDRIVERSTATUS,   *LPDRIVERSTATUS;

typedef   struct   _SENDCMDOUTPARAMS   {
	DWORD         	cBufferSize;	//   Size   of   bBuffer   in   bytes　　
	DRIVERSTATUS   	DriverStatus;	//   Driver   status   structure.　　
	BYTE       		bBuffer[512];	//   Buffer   of   arbitrary   length　　//   in   which   to   store   the   data   read   from   the   drive.　　
}   SENDCMDOUTPARAMS,   *PSENDCMDOUTPARAMS,   *LPSENDCMDOUTPARAMS;

typedef struct	{
	USHORT   	wGenConfig;
	USHORT   	wNumCyls;
	USHORT   	wReserved;
	USHORT		wNumHeads;
	USHORT   	wBytesPerTrack;
	USHORT   	wBytesPerSector;
	USHORT   	wSectorsPerTrack;
	USHORT   	wVendorUnique[3];
	CHAR   		sSerialNumber[20];
	USHORT   	wBufferType;
	USHORT   	wBufferSize;
	USHORT   	wECCSize;
	CHAR   		sFirmwareRev[8];
	CHAR   		sModelNumber[40];
	USHORT   	wMoreVendorUnique;
	USHORT   	wDoubleWordIO;
	USHORT   	wCapabilities;
	USHORT   	wReserved1;
	USHORT   	wPIOTiming;
	USHORT   	wDMATiming;
	USHORT   	wBS;
	USHORT   	wNumCurrentCyls;
	USHORT   	wNumCurrentHeads;
	USHORT   	wNumCurrentSectorsPerTrack;
	ULONG   	ulCurrentSectorCapacity;
	USHORT   	wMultSectorStuff;
	ULONG   	ulTotalAddressableSectors;
	USHORT   	wSingleWordDMA;
	USHORT   	wMultiWordDMA;
	BYTE   		bReserved[128];
}   IDSECTOR,   *PIDSECTOR;

/*+++　　Global   vars　　---*/
GETVERSIONOUTPARAMS		vers;
SENDCMDINPARAMS			in;
SENDCMDOUTPARAMS		out;
HANDLE					h;
DWORD					i;
BYTE					j;

void CopyRight()
{
	cerr <<endl << "HDD   identifier   v1.0   for   WIN95/98/Me/NT/2000.   written   by   Lu   Lin " <<endl;
	cerr << "For   more   information,   please   visit   Inside   Programming:   http://lu0.126.com " <<endl;
	cerr << "2000.11.3 " <<endl <<endl;
}

void ChangeByteOrder(PCHAR szString, USHORT uscStrSize)
{
	USHORT   i;
	CHAR   temp;
	for   (i   =   0;   i   <   uscStrSize;   i+=2)
	{
		temp   			=   szString[i];
		szString[i]   	=   szString[i+1];
		szString[i+1]   =   temp;
	}
}

void   DetectIDE(BYTE   bIDEDeviceMap)
{	if   (bIDEDeviceMap&1)
	{
		if   (bIDEDeviceMap&16)
		{
			cout << "ATAPI   device   is   attached   to   primary   controller,   drive   0. " <<endl;
		}else{
			cout << "IDE   device   is   attached   to   primary   controller,   drive   0. " <<endl;
		}
	}

	if   (bIDEDeviceMap&2)
	{
		if   (bIDEDeviceMap&32)
		{
			cout << "ATAPI   device   is   attached   to   primary   controller,   drive   1. " <<endl;
		}else{
			cout << "IDE   device   is   attached   to   primary   controller,   drive   1. " <<endl;
		}
	}

	if   (bIDEDeviceMap&4)
	{
		if   (bIDEDeviceMap&64)
		{
			cout << "ATAPI   device   is   attached   to   secondary   controller,   drive   0. " <<endl;
		}else{
			cout << "IDE   device   is   attached   to   secondary   controller,   drive   0. " <<endl;
		}
	}

	if   (bIDEDeviceMap&8)
	{
		if   (bIDEDeviceMap&128)
		{
			cout << "ATAPI   device   is   attached   to   secondary   controller,   drive   1. " <<endl;
		}else{
			cout << "IDE   device   is   attached   to   secondary   controller,   drive   1. " <<endl;
		}
	}
}

void   hdid9x()
{
	ZeroMemory(&vers,sizeof(vers));		//We   start   in   95/98/Me
	h=CreateFile( "\\\\.\\Smartvsd ",0,0,0,CREATE_NEW,0,0);
	if   (!h)
	{
		cout << "open   smartvsd.vxd   failed " <<endl;
		exit(0);
	}
	if   (!DeviceIoControl(h,DFP_GET_VERSION,0,0,&vers,sizeof(vers),&i,0))
	{
		cout << "DeviceIoControl   failed:DFP_GET_VERSION " <<endl;
		CloseHandle(h);
		return;
	}
	//If   IDE   identify   command   not   supported,   fails
	if   (!(vers.fCapabilities&1))
	{
		cout << "Error:   IDE   identify   command   not   supported. ";
		CloseHandle(h);
		return;
	}

	//Display   IDE   drive   number   detected
	DetectIDE(vers.bIDEDeviceMap);
	//Identify   the   IDE   drives
	for   (j=0;j <4;j++){
		PIDSECTOR   phdinfo;
		char   s[41];

		ZeroMemory(&in,sizeof(in));
		ZeroMemory(&out,sizeof(out));
		if   (j&1){
			in.irDriveRegs.bDriveHeadReg=0xb0;
		}else{
			in.irDriveRegs.bDriveHeadReg=0xa0;
		}

		if   (vers.fCapabilities&(16>> j)){
		//We   don 't   detect   a   ATAPI   device.
			cout << "Drive   " <<(int)(j+1) << "   is   a   ATAPI   device,   we   don 't   detect   it " <<endl;
			continue;
		}else{
			in.irDriveRegs.bCommandReg=0xec;
		}

		in.bDriveNumber=j;
		in.irDriveRegs.bSectorCountReg=1;
		in.irDriveRegs.bSectorNumberReg=1;
		in.cBufferSize=512;
		if   (!DeviceIoControl(h,DFP_RECEIVE_DRIVE_DATA,&in,sizeof(in),&out,sizeof(out),&i,0)){
			cout << "DeviceIoControl   failed:DFP_RECEIVE_DRIVE_DATA " <<endl;
			CloseHandle(h);
			return;
		}

		phdinfo=(PIDSECTOR)out.bBuffer;
		memcpy(s,phdinfo-> sModelNumber,40);
		s[40]=0;
		ChangeByteOrder(s,40);
		cout <<endl << "Module   Number: " <<s <<endl;
		memcpy(s,phdinfo-> sFirmwareRev,8);
		s[8]=0;
		ChangeByteOrder(s,8);
		cout << "\tFirmware   rev: " <<s <<endl;
		memcpy(s,phdinfo-> sSerialNumber,20);
		s[20]=0;
		ChangeByteOrder(s,20);
		memcpy(serial_NoHDisk,s,20);
		serial_NoHDisk[20]=0;
		cout << "\tSerial   Number: " <<s <<endl;
		cout << "\tCapacity: " <<phdinfo-> ulTotalAddressableSectors/2/1024 << "M " <<endl <<endl;
	}

	//Close   handle   before   quit　　
	CloseHandle(h);
	//CopyRight();
}

void   hdidnt()
{
	char		hd[80];
	PIDSECTOR   phdinfo;
	char		s[41];

	ZeroMemory(&vers,sizeof(vers));		//We   start   in   NT/Win2000

	for   (j=0;j <4;j++){
		sprintf(hd, "\\\\.\\PhysicalDrive%d ",j);
		h=CreateFile(hd,GENERIC_READ|GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,0,0);
		if (!h){

			continue;
		}

		if (!DeviceIoControl(h,DFP_GET_VERSION,0,0,&vers,sizeof(vers),&i,0))
		{
			CloseHandle(h);
			continue;
		}

		//If   IDE   identify   command   not   supported,   fails
		if   (!(vers.fCapabilities&1)){
			cout << "Error:   IDE   identify   command   not   supported. ";
			CloseHandle(h);
			return;
		}

		//Identify   the   IDE   drives
		ZeroMemory(&in,sizeof(in));
		ZeroMemory(&out,sizeof(out));
		if   (j&1){
			in.irDriveRegs.bDriveHeadReg=0xb0;
		}else{
			in.irDriveRegs.bDriveHeadReg=0xa0;
		}
		if   (vers.fCapabilities&(16>> j)){
			//We   don 't   detect   a   ATAPI   device.
			cout << "Drive   " <<(int)(j+1) << "   is   a   ATAPI   device,   we   don 't   detect   it " <<endl;
			continue;
		}else{
			in.irDriveRegs.bCommandReg=0xec;
		}
		in.bDriveNumber=j;
		in.irDriveRegs.bSectorCountReg=1;
		in.irDriveRegs.bSectorNumberReg=1;
		in.cBufferSize=512;
		if   (!DeviceIoControl(h,DFP_RECEIVE_DRIVE_DATA,&in,sizeof(in),&out,sizeof(out),&i,0)){
			cout << "DeviceIoControl   failed:DFP_RECEIVE_DRIVE_DATA " <<endl;
			CloseHandle(h);
			return;
		}

		phdinfo=(PIDSECTOR)out.bBuffer;
		memcpy(s,phdinfo-> sModelNumber,40);
		s[40]=0;
		ChangeByteOrder(s,40);
		cout <<endl << "Module   Number: " <<s <<endl;
		memcpy(s,phdinfo-> sFirmwareRev,8);
		s[8]=0;
		ChangeByteOrder(s,8);
		cout << "\tFirmware   rev: " <<s <<endl;
		memcpy(s,phdinfo-> sSerialNumber,20);
		s[20]=0;
		ChangeByteOrder(s,20);
		memcpy(serial_NoHDisk,s,20);
		serial_NoHDisk[20]=0;
		cout << "\tSerial   Number: " <<s <<endl;
		cout << "\tCapacity: " <<phdinfo-> ulTotalAddressableSectors/2/1024 << "M " <<endl <<endl;
		CloseHandle(h);
	}

	//CopyRight();
}

void getHDiskSN (void)
{
	OSVERSIONINFO   VersionInfo;

	ZeroMemory(&VersionInfo,sizeof(VersionInfo));
	VersionInfo.dwOSVersionInfoSize=sizeof(VersionInfo);
	GetVersionEx(&VersionInfo);

	switch   (VersionInfo.dwPlatformId)
	{
		case   VER_PLATFORM_WIN32s:
			return;
		case   VER_PLATFORM_WIN32_WINDOWS:
			hdid9x();
			return;
		case   VER_PLATFORM_WIN32_NT:
			hdidnt();
			return;
	}
}

BOOL HDiskSNVerifyOK (void)
{
	char	buf_tmp[30];

	getHDiskSN();
	if (serial_NoHDisk[0] == 0)					// 没有串号
	{
		cout << "程序未经许可,请联系管理员!";
		system	("pause");
		return FALSE;
	}

	for (i = 0,j=0; i < 30; i++)
		if (serial_NoHDisk[i] > ' ' && serial_NoHDisk[i] <= '~')				// visible characters (printable)
			buf_tmp[j++]	= serial_NoHDisk[i];
	buf_tmp[j]	= 0;
	for (i = 0; i < (sizeof(HDisk_Number)/sizeof(HDisk_Number[0])); i++)
		if (strcmp(buf_tmp, HDisk_Number[i]) == 0)
			break;
	if (i >= (sizeof(HDisk_Number)/sizeof(HDisk_Number[0])))
	{
		cout << "程序未经许可,不能正常使用!";
		system	("pause");
		return FALSE;
	}

	return TRUE;
}


////////////////////////////////////////////////////////////
// for test purpose
////////////////////////////////////////////////////////////
#include   "shellapi.h "
#include   "winuser.h "
#include <TlHelp32.h>

//1.首先定义一个结构：
typedef struct tagWNDINFO
{
    DWORD dwProcessId;
    HWND hWnd;
} WNDINFO, *LPWNDINFO;

//2.枚举所有进程
BOOL CALLBACK MyEnumProc(HWND hWnd,LPARAM lParam)//枚举所有进程
{
    DWORD dwProcId;
    GetWindowThreadProcessId(hWnd, &dwProcId);
    LPWNDINFO pInfo=(LPWNDINFO)lParam;
    if(dwProcId==pInfo->dwProcessId)
    {
        pInfo->hWnd = hWnd;
        return FALSE;
    }

    return TRUE;
}

//3.获取给定进程ID的窗口handle
HWND GetProcessMainWnd(DWORD dwProcessId)//获取给定进程ID的窗口handle
{
    WNDINFO wi;
    wi.dwProcessId = dwProcessId;
    wi.hWnd = NULL;
    EnumWindows(MyEnumProc,(LPARAM)&wi);

    return wi.hWnd;
}

HWND GetWndHwnd(char *strExeName)
{
    PROCESSENTRY32 pe32;
    //在使用这个结构前，先设置它的大小
    pe32.dwSize = sizeof(pe32);
    //给系统内所有的进程拍个快照
    HANDLE hProcessSnap = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    if (hProcessSnap == INVALID_HANDLE_VALUE)
    {
        //printf("CreateToolhelp32Snapshot 调用失败.\n");
        return NULL;
    }
    //遍历进程快照，轮流显示每个进程的信息
    BOOL bMore = ::Process32First(hProcessSnap,&pe32);
    while (bMore)
    {
        //if(pe32.szExeFile == strExeName)//找到了进程
        if(_tcscmp(pe32.szExeFile,(const char *)strExeName) == 0)
        {
            HWND game_window_hwnd=GetProcessMainWnd(pe32.th32ProcessID );
            if (NULL != game_window_hwnd)
            {
                ::CloseHandle(hProcessSnap);
                return game_window_hwnd;
            }
        }
        bMore = ::Process32Next(hProcessSnap,&pe32);
    }
    //不要忘记清除掉snapshot对象
    ::CloseHandle(hProcessSnap);
    return NULL;
}

BOOL key_send_string (char *ptr, int delay)
{
	BYTE	vkey;
	int		len=strlen(ptr);

	for (int i=0; i<len; i++)
	{
		if (ptr[i] == '.')	vkey	= VK_DECIMAL;
		else				vkey	= (BYTE)(ptr[i]);
		keybd_event	(vkey, 0, 0, 0);
		keybd_event	(vkey, 0, KEYEVENTF_KEYUP, 0);
		Sleep		(delay);
	}

	return TRUE;
}

BOOL key_send_function (BYTE vkey, int delay)
{
	keybd_event	(vkey, 0, 0, 0);
	keybd_event	(vkey, 0, KEYEVENTF_KEYUP, 0);
	Sleep		(delay);
	return TRUE;
}

int Read_ini_position (void)
{
	int 	position	= 0;
	FILE	*fp			= NULL;
#if (ZYGJ_XY_ACCOUNT == 1)
	if (POSITION_ADJ_EN && (fp = fopen("C:\\bocigroup\\xiadan.ini", "r")))
#else
	if (POSITION_ADJ_EN && (fp = fopen("C:\\gfzqrzrq\\XIADAN.ini", "r")))
#endif
	{
		char		temp_buf[1024*32];
		char		temp_buf_pos[10];
		char		*p;

		fread (temp_buf, 1, sizeof(temp_buf), fp);
		if (p = strstr(temp_buf,"WT_LEFTWIDTH"))
		{
			memcpy(temp_buf_pos, p+13, 4);
			if (temp_buf_pos[3] > '9' || temp_buf_pos[3] < '0')	temp_buf_pos[3]	= 0;
			position	= 98 + char_to_dword_multi_1000(temp_buf_pos)/1000;				// 98 offset of stock code to leftwidth
		}
	}

	position    = 262;

	return position;
}

BOOL account_stock_info_update (BOOL startup)
{
	int 	result	= TRUE;
	WORD	*ptr	= NULL;
	LPSTR	filename1;
	RECT	rect;
	RECT	rect3;																		// store the x coordination of separator before stock quantity left
	RECT	rect4;																		// store the x coordination of separator before stock quantity usable
	RECT	rect7;																		// store the x coordination of separator before stock buy price
	int		row;
	int		i;
	int		j;
	int 	k=1;
	int		separator_column=0;
	WORD	val_filter;
	BYTE	ch;


	if ((gSysConfig.stkcode.x == 0) || (POSITION_ADJ_EN == 0))
		return FALSE;
	ShowWindow 			(ghWnd, SW_SHOWNORMAL);
	while (!SetForegroundWindow (ghWnd)){}
	Sleep(3000);
	if (startup == TRUE)
	{
	#if (ZYGJ_XY_ACCOUNT == 1)
		locate_stock_blank_area();
		mouse_event (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );
		Sleep(100);
		key_send_string		("E",	100);
		key_send_string		("W",	100);
	#else
		key_send_function	(VK_F2, 1000);
		key_send_function	(VK_F1, 1000);
		key_send_string		("W", 1000);
	#endif
	}
#if (ZYGJ_XY_ACCOUNT == 1)
	locate_stock_blank_area();
#else
	SetCursorPos(RECT_LFT_STKNUM+346+48, RECT_TOP_STKNUM+38+64);
#endif
	mouse_event (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );
	Sleep(100);
	memset(stock_storage, 0, sizeof(stock_storage));
	rect3.left	= 0;
	rect4.left	= 0;
	rect7.left	= 0;


	for (row=0; row<20; row++)																// 20 stocks maximum
	{
		if (row == 2)
		{
		#if (ZYGJ_XY_ACCOUNT == 1)
		    locate_stock_1stRow();
		#else
			SetCursorPos(RECT_LFT_STKNUM+346+48, RECT_TOP_STKNUM+38);						// point to first row
		#endif
			mouse_event (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );
			Sleep(100);
		}
	#if (ZYGJ_XY_ACCOUNT == 1)
		rect.top	= get_y_coordinate_stock_share() + row*16;
	#else
		rect.top	= RECT_TOP_STKNUM+41+row*16;											// offset 38
	#endif
		rect.bottom = rect.top+8;

		// "证券代码" | "证券名称" | "股票余额" | "可用余额" | "冻结数量" | "盈亏" | "成本价" |...
		// step1: get stock code
		for (i = 0; i < 6; i++)
		{
			DWORD	dw_sum=0;

			rect.left	= RECT_LFT_STKNUM+343+i*6;											// offset 343
		#if (ZYGJ_XY_ACCOUNT == 1)
			rect.left	= get_x_coordinate_stock_share() + i*6;
		#endif
			rect.right	= rect.left + 6;
			filename1	= "d:\\tradeStkcode6.bmp";
			ScreenCapture(filename1,16, &rect);

			/*-- software filtering mechanism --*/
			ptr	= &gbitval[0][0];
			for (j = 0; j < (sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++)
				dw_sum	+= (DWORD)(*ptr++);
			val_filter	= (WORD)(dw_sum/(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])));
			ptr	= &gbitval[0][0];
			for (j=0; j<(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++,ptr++)
			{
				if (*ptr < val_filter)	*ptr	= 0x0000;
				else					*ptr	= 0x7fff;
			}

			/*-- check a digital number of quantity --*/
			for (j = 0, ch= 0xff; j < 10; j++)
			{
				if (memcmp(gbitval, ptr_num[j], sizeof(number_0_Bm)) == 0)					// number identified
				{	ch	= j;	break;	}
			}

			if (ch != 0xff)	stock_storage[row].stkcode[i]	= ch + '0';
			else
				return TRUE;															// no any stock any more
		}

		// step2: search to get x coordination of the 3rd column falgs just behind the stock quantity left
		// "证券代码" | "证券名称" | "股票余额" | "可用余额" | "冻结数量" | "盈亏" | "成本价" |...
		rect.left	= rect3.left;
		if (rect3.left == 0)
		{
			rect.left	= RECT_LFT_STKNUM+343;
		#if (ZYGJ_XY_ACCOUNT == 1)
			rect.left	= get_x_coordinate_stock_share();
		#endif
			for (i = 0; i < 1000; i++)
			{
				rect.left	+= 1;
				rect.right	= rect.left+2;
				filename1	= "d:\\tradeStkcode6.bmp";
				ScreenCapture(filename1,16, &rect);
				ptr	= &gbitval[0][0];
				if (gbitval[0][0] == 0x6318	&& gbitval[0][2]  == 0x6318 && gbitval[0][4]  == 0x6318 && gbitval[0][6]  == 0x6318 &&
					gbitval[0][8] == 0x6318 && gbitval[0][10] == 0x6318 && gbitval[0][12] == 0x6318 && gbitval[0][14] == 0x6318)
				{
					if (++separator_column >= 3)
					{
						rect.left	-= 12;													// point to first column of last digital number just before | separator
						rect3.left	= rect.left;
						break;
					}
					rect.left	+= 50;														// 每个汉字12列
				}
			}
			if (separator_column < 3)
				return FALSE;										// error
		}

		// step3: get quantity left
		for (i = 0,k=1; i < 8; i++)
		{
			DWORD	dw_sum=0;

			rect.left	-= (i > 0 ? 6 : 0);
			rect.right	= rect.left+6;
			filename1	= "d:\\tradeStkcode6.bmp";
			ScreenCapture(filename1,16, &rect);
			/*-- software filtering mechanism --*/
			ptr	= &gbitval[0][0];
			for (j = 0; j < (sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++)
				dw_sum	+= (DWORD)(*ptr++);
			val_filter	= (WORD)(dw_sum/(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])));
			ptr	= &gbitval[0][0];
			for (j=0; j<(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++,ptr++)
			{
				if (*ptr < val_filter)	*ptr	= 0x0000;
				else					*ptr	= 0x7fff;
			}

			/*-- check a digital number of quantity --*/
			for (j = 0, ch= 0xff; j < 10; j++)
			{
				if (memcmp(gbitval, ptr_num[j], sizeof(number_0_Bm)) == 0)							// number identified
				{	ch	= j;	break;	}
			}

			if (ch != 0xff)	stock_storage[row].quantity_left	= stock_storage[row].quantity_left + ch*k;
			else if (memcmp(gbitval, number_blank_Bm, sizeof(number_0_Bm)) == 0)	break;
			else
			{
				stock_storage[row].quantity_left	= 0;
				return	FALSE;
			}
			k	= k*10;
		}

		// step4.1: search to get x coordination of the 4th column falgs just behind stock quantity usable
		// "证券代码" | "证券名称" | "股票余额" | "可用余额" | "冻结数量" | "盈亏" | "成本价" |...
		rect.left	= rect4.left;
		if (rect4.left == 0)
		{
			rect.left	= rect3.left + 12 + 50;
			for (i = 0; i < 1000; i++)
			{
				rect.left	+= 1;
				rect.right	= rect.left+2;
				filename1	= "d:\\tradeStkcode6.bmp";
				ScreenCapture(filename1,16, &rect);
				ptr	= &gbitval[0][0];
				if (gbitval[0][0] == 0x6318	&& gbitval[0][2]  == 0x6318 && gbitval[0][4]  == 0x6318 && gbitval[0][6]  == 0x6318 &&
					gbitval[0][8] == 0x6318 && gbitval[0][10] == 0x6318 && gbitval[0][12] == 0x6318 && gbitval[0][14] == 0x6318)
				{
					rect.left	-= 12;
					rect4.left	= rect.left;
					break;
				}
			}
			if (rect4.left == 0)
				return FALSE;											// error
		}

		// step4.2: get quantity usable
		for (i = 0,k=1; i < 8; i++)
		{
			DWORD	dw_sum=0;

			rect.left	-= (i > 0 ? 6 : 0);
			rect.right	= rect.left+6;
			filename1	= "d:\\tradeStkcode6.bmp";
			ScreenCapture(filename1,16, &rect);
			/*-- software filtering mechanism --*/
			ptr	= &gbitval[0][0];
			for (j = 0; j < (sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++)
				dw_sum	+= (DWORD)(*ptr++);
			val_filter	= (WORD)(dw_sum/(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])));
			ptr	= &gbitval[0][0];
			for (j=0; j<(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++,ptr++)
			{
				if (*ptr < val_filter)	*ptr	= 0x0000;
				else					*ptr	= 0x7fff;
			}

			/*-- check a digital number of quantity --*/
			for (j = 0, ch= 0xff; j < 10; j++)
			{
				if (memcmp(gbitval, ptr_num[j], sizeof(number_0_Bm)) == 0)							// number identified
				{	ch	= j;	break;	}
			}

			if (ch != 0xff)	stock_storage[row].quantity_usable	= stock_storage[row].quantity_usable + ch*k;
			else if (memcmp(gbitval, number_blank_Bm, sizeof(number_0_Bm)) == 0)	break;
			else
			{
				stock_storage[row].quantity_usable	= 0;
				return	FALSE;
			}
			k	= k*10;
		}

		// step5.1: search to get x coordination ( 7th column falgs: ||||||xxx| ) ,  buy price
		// "证券代码" | "证券名称" | "股票余额" | "可用余额" | "冻结数量" | "盈亏" | "成本价" |...
		rect.left	= rect7.left;
		if (rect7.left == 0)
		{
			separator_column	= 0;
			rect.left			= rect4.left + 12 + 50;
			for (i = 0; i < 1000; i++)
			{
				rect.left	+= 1;
				rect.right	= rect.left+2;
				filename1	= "d:\\tradeStkcode6.bmp";
				ScreenCapture(filename1,16, &rect);
				ptr	= &gbitval[0][0];
				if (gbitval[0][0] == 0x6318	&& gbitval[0][2]  == 0x6318 && gbitval[0][4]  == 0x6318 && gbitval[0][6]  == 0x6318 &&
					gbitval[0][8] == 0x6318 && gbitval[0][10] == 0x6318 && gbitval[0][12] == 0x6318 && gbitval[0][14] == 0x6318)
				{
					if (++separator_column >= 3)
					{
						rect.left	-= 12;
						rect7.left	= rect.left;
						break;
					}
					if (separator_column == 1)	rect.left	+= 24;							// 每个汉字12列
					if (separator_column == 2)	rect.left	+= 36;
				}
			}
			if (separator_column < 3)
				return FALSE;										// error
		}

		// step5.2: get all numbers of buy price
		int ratio=1;
		int	f_dot=0;
		int	pm=1;
		for (i = 0,k=1; i < 12; i++)
		{
			DWORD	dw_sum=0;

			rect.left	-= (i > 0 ? 6 : 0);
			rect.right	= rect.left+6;
			filename1	= "d:\\tradeStkcode6.bmp";
			ScreenCapture(filename1,16, &rect);
			/*-- software filtering mechanism --*/
			ptr	= &gbitval[0][0];
			for (j = 0; j < (sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++)
				dw_sum	+= (DWORD)(*ptr++);
			val_filter	= (WORD)(dw_sum/(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])));
			ptr	= &gbitval[0][0];
			for (j=0; j<(sizeof(number_0_Bm)/sizeof(number_0_Bm[0])); j++,ptr++)
			{
				if (*ptr < val_filter)	*ptr	= 0x0000;
				else					*ptr	= 0x7fff;
			}

			/*-- check a digital number of price --*/
			for (j = 0, ch= 0xff; j < (N_numberS-1); j++)
			{
				if (memcmp(gbitval, ptr_num[j], sizeof(number_0_Bm)) == 0)							// number identified
				{	ch	= j;	break;	}
			}

			if 		(ch == 10)		f_dot	= 1;
			else if (ch == 11)		pm		= -1;
			else if (ch != 0xff)
			{
				 if (f_dot == 0)	ratio	*= 10;
				stock_storage[row].price_base	= stock_storage[row].price_base + ch*k;
			}
			else if (memcmp(gbitval, number_blank_Bm, sizeof(number_0_Bm)) == 0)
			{
				stock_storage[row].price_base	= pm*stock_storage[row].price_base/(ratio>0?ratio:1);
				break;
			}
			else
				return	FALSE;
			if (ch != 10)	k	= k*10;
		}


		// checksum of stock info
		unsigned char	*ptr;
		ptr	= (unsigned char *)&(stock_storage[row].stkcode[0]);
		GetLocalTime(&stock_storage[row].st);
		stock_storage[row].checksum		= 0;
		for (i=0; i<(int)((unsigned int)&stock_storage[0].checksum-(unsigned int)&stock_storage); i++)
			stock_storage[row].checksum	= stock_storage[row].checksum + (unsigned int)*ptr++;
	}

	return result;
}

/// 校正交易窗口坐标位置
BOOL position_adj_startup (void)
{
	if (POSITION_ADJ_EN || !strcmp(account_data.TradeAccount, "8937293"))
	{
		gSysConfig.stkcode.x	= 1;		// to enable the adjustment procedure
		stk_num_p.x				= 0;
		stk_num_p.y				= 0;
		ShowWindow (ghWnd, SW_SHOWNORMAL);
		Sleep(3000);
		sendTradePreOrder	(0, "510900", 1, "510900", 1);
		POINT	p;
		LONG	x = Read_ini_position();
		if (x == 0)
		{
			cout << "10秒后开始校正坐标位置,请单击向上价格按钮并保持鼠标位置"<<endl;
			Sleep(10000);
			GetCursorPos(&p);
			printf("%ld%ld\n",p.x,p.y);
		}
		else
		{
			p.x	= x;
			p.y	= 300+42;
		}
		//
		x   = 261;
		p.x = 261;
		p.y = 814;
		//

		int	f_adjok	= 0;
		for (stk_num_p.x=(x ? x: (p.x-82)); (f_adjok == 0 && stk_num_p.x<(x ? (x+1): (p.x-62))); stk_num_p.x++)
		{
			for (stk_num_p.y=p.y-42; (f_adjok == 0 && stk_num_p.y<(x ? 2000 : (p.y-30))); stk_num_p.y++)
			{
				if (IsStkCodeFilledOK("510900"))	f_adjok	= 1;
				if (f_adjok)	break;
			}
				if (f_adjok)	break;
		}

		if (f_adjok == 1)
		{
			gSysConfig.stkcode.x	= stk_num_p.x;
			gSysConfig.stkcode.y	= stk_num_p.y;
			printf("%ld%ld\n", stk_num_p.x, stk_num_p.y);
			cout << "坐标位置校验成功"<<endl;
			if (_1saveOrderlist() == TRUE)		{saveErrLoglist("坐标位置校验成功"); return TRUE;	}
			else								{cout << "保存坐标位置至文件失败"<<endl;			}
		}
		else									{cout << "坐标位置校验失败"<<endl; saveErrLoglist("坐标位置校验失败");	}

		gSysConfig.stkcode.x	= 0;	// clear for end of test procedure with fail
		system("pause");
	}

	return	FALSE;
}

BOOL send_WeChat_message (char *pstr)
{
#if 0
	HWND tmphWnd=NULL;
	if ((tmphWnd = GetWndHwnd("WeChat.exe")) == NULL)	return FALSE;
	if (gSysConfig.WeChatCommEnable == 0)				return FALSE;

	ShowWindow			(tmphWnd, SW_SHOWNORMAL);
	SetForegroundWindow	(tmphWnd);
	Sleep(100);
	keybd_event	(VK_LCONTROL, 0, 0, 0);											// CTRL + SHIFT + W, activate WeChat.exe
	keybd_event	(VK_LSHIFT, 0, 0, 0);
	keybd_event	('W', 0, 0, 0);
	Sleep(100);
	keybd_event	('W', 0, KEYEVENTF_KEYUP, 0);
	keybd_event	(VK_LCONTROL, 0, KEYEVENTF_KEYUP, 0);
	keybd_event	(VK_LSHIFT, 0, KEYEVENTF_KEYUP, 0);
	Sleep(100);
	key_send_string			(pstr, 50);											// send string from WeChat
	key_send_function		(VK_RETURN, 200);
#endif
	return TRUE;
}

BOOL send_WeChat_bs_message (int bs, const char *stkcode, int qua, DWORD dwprice, int flag)
{
#if 0
	char buf[200];
	char bufQ[20];


	memset(buf, 0, sizeof(buf));
	if (flag)	strcat (buf, "FAIL...");
	if (bs)		strcat (buf, "SELL  ");
	else		strcat (buf, "BUY   ");
	strcat (buf, stkcode);
	strcat (buf, "  ");
	itoa(qua, bufQ, 10);
	strcat (buf, bufQ);
	strcat (buf, "  PRICE ");
	strcat (buf, dword_to_string_devideBy_1000(dwprice));
	return send_WeChat_message(buf);
#endif
	return TRUE;
}

BOOL order_test_startup (void)
{
	cout << " 集合竞价测试卖2-3价格时, 由于只有卖一价,正确结果应该测试失败"<<endl;
	cout << " 集合竞价测试卖2-3价格时, 由于只有卖一价,正确结果应该测试失败"<<endl;
	cout << "启动检查,下单测试 step 1..."<<endl;
	Sleep(1000);
	sendTradePreOrder	(0, "511880", 1, "511880", 2);
	cout << "启动检查,下单测试 step 2..."<<endl;
	Sleep(5000);
	for (int i=0; i<9;i++)
	{
		//if (sendTradeAnOrder (1, "600980", 18550, 600, 1, "510900", 734, 100*(i+1), 1) != 0)
		if (sendTradeAnOrder (0, "511880", 100123, 100*(i+1), 1, "511880", 100456, 100*(i+1), 2) != 0)
		{
			cout << "下单测试 -> 失败."<<endl;
			saveErrLoglist("下单测试 -> 失败.");
			system("pause");
			return	FALSE;
		}
		else
			cout << "下单测试 -> 成功."<<i+1<<endl;
	}
	cout << "清除委托数量..."<<endl;
	g_tmrPreOrder	= 0;
	sendTradePreOrder	(0, "511880", 1, "511880", 2);
	//system("pause");
	Sleep(2000);

	return TRUE;
}

BOOL DBG_test_interface (void)
{
	saveErrLoglist("程序启动");
#if (TDX_IS_AVAILABLE == 1)
	return TRUE;
#else
//////////////////
//_0stock_data_update("510050");
//////////////////////////
	getAccountData (1);
	if ((ghWnd = GetWndHwnd("XIADAN.EXE")) == NULL && (ghWnd = GetWndHwnd("xiadan.exe")) == NULL)
	{
	#if (ZYGJ_XY_ACCOUNT == 1)
		ShellExecute (NULL,"open","C:\\bocigroup\\xiadan.exe",NULL,NULL,SW_SHOWNORMAL);
		Sleep(8000);
		Sleep(4000);
		ghWnd = GetWndHwnd("用户登录");
		Sleep(500);
	#else
		ShellExecute (NULL,"open","C:\\gfzqrzrq\\XIADAN.EXE",NULL,NULL,SW_SHOWNORMAL);
		Sleep(8000);
		ghWnd = GetWndHwnd("用户登录");
		CaptureLolToDesktop		();
	#endif
		ShowWindow				(ghWnd, SW_SHOWNORMAL);
		SetForegroundWindow		(ghWnd);
		cout << "请首先手动登录独立委托交易软件"<<endl;
		cout << "软件名为: XIADAN.EXE 或 xiadan.exe"<<endl;
		key_send_string			(account_data.JyPassword,	100);
		key_send_function		(VK_TAB,					100);
	#if (ZYGJ_XY_ACCOUNT == 1)
		key_send_string			(account_data.TxPassword,	100);
		key_send_function		(VK_TAB,					100);
		key_send_string			("Y",						100);
	#else
		if (strcmp(account_data.TradeAccount, "8937293") == 0)					// 本机广发账户判断验证码
		{
			key_send_string		((char *)code_decode5,		10);
			key_send_function	(VK_TAB,					10);
			key_send_string		("Y",						10);
		}
		else	system("pause");
	#endif

		cout << "请稍后..."<<endl;
		Sleep(8000);
		cout << "请稍后..."<<endl;
		Sleep(8000);
		if ((ghWnd = GetWndHwnd("XIADAN.EXE")) == NULL && (ghWnd = GetWndHwnd("xiadan.exe")) == NULL)
		{
			cout << "软件名未能成功匹配."<<endl;
			system("pause");
			saveErrLoglist("软件名未能成功匹配");
			return	FALSE;
		}
	#if (ZYGJ_XY_ACCOUNT == 1)
		locate_account_XY();
		mouse_event (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, 0, 0, 0, 0 );
		Sleep(500);
		key_send_string			(account_data.TxPassword,	100);
		key_send_function		(VK_RETURN,					100);
		Sleep(6000);
		open_menu_1_2();		// open menu 担保品/ 融资 , // 80-885: 融资买入 / sell: 80-825
	#endif
	}
	cout << "委托软件完成匹配."<<endl;


	HDC	desktopDc		= GetDC(NULL);
	int horizontalDPI	= GetDeviceCaps(desktopDc,LOGPIXELSX);					// 96: 正常100%大小字体
	int verticalDPI		= GetDeviceCaps(desktopDc,LOGPIXELSY);
	if (horizontalDPI != 96 || verticalDPI != 96)
	{
		gSysConfig.stkcode.x	= 0;
		gSysConfig.stkcode.y	= 0;
		cout << "系统字体非标准大小,交易行情窗口精确的位置校准忽略"<<endl;
	}
	else if (gSysConfig.stkcode.x == 0 || gSysConfig.stkcode.y == 0)			// 未有校准坐标
	{
		cout << "交易行情窗口精确的位置坐标校准: 未校准"<<endl;
	#if (ZYGJ_XY_ACCOUNT == 0)
		position_adj_startup();
	#endif
	}

	cout << " 回车跳过测试,  '1' + 回车进入下单测试..."<<endl;
#if (ZYGJ_XY_ACCOUNT == 0)
	LONG	x = Read_ini_position();
	if (POSITION_ADJ_EN && x != 0 && x != gSysConfig.stkcode.x)		cout << "交易行情窗口精确的位置坐标未校准:菜单位置变化"<<endl;
#endif
	char m[80];
	memset(m,0,80);
	gets(m);
	if (m[0] == '1' && m[1] == 0)
	{
		if (order_test_startup() == FALSE)										// 下单测试
		{
			if (horizontalDPI == 96 && verticalDPI == 96)
			{
				position_adj_startup();											// 坐标位置校准
				return (order_test_startup());
			}
		}
		saveErrLoglist("下单测试成功");
	}
///////////////////////////////////
//SYSTEMTIME	st1,st2;
//GetLocalTime(&st1);
//IsSellPriceNowait(27700);
//GetLocalTime(&st2);
///////////////////////////////////
	return TRUE;
#endif
}
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//												end of file                                                     //
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////
char 				safetyArea9[1024];						// safety area use
#define END_OF_FILE
#define END_OF_FILE

