/************************************************************
 Shanghai Fudan MicroeleCardTyperonics Group Company Limited
 
 file name:comm_bt.h
 
 version:v0.01

 projeCardType:FM8303
*************************************************************/
#ifndef _COMM_BLE_H
#define _COMM_BLE_H


extern u8 BLE_Address[6];
extern u8 g_bFlagBLEAddress;
extern u32 CheckCount;			//定时查询计数
extern u8 BLE_beep;			//ble状态，对应蜂鸣器

extern u16 TimeOutCnt;
extern u8 TimeOutCtrl;



void BT_UART5_Init(void);
void UART5_SendData(u8 *ibuf , u16 ilen);
void GetBLEAddress(void);
u8 CheckUart5Data(void);
u8 BLE_proc(u8 *ibuf,u16 ilen,u8 *rbuf,u16 *rlen,u32 timerout);
void UART5_Interrupt(void);

void BLE_datasend(u8 *ibuf,u16 ilen);
void BLE_datarecv(void);


#endif


