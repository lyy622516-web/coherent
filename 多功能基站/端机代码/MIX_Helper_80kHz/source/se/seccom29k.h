#ifndef SECCOM29K_H
#define SECCOM29K_H

#include "mac.h"

#if defined(SUPPORT_29K) && GB_SECCOMM
extern int fmse_comm_init(struct macops* themacops);
extern int gbAuthProc(struct macops*themacops, unsigned short handle,  int enable);
extern void gbClrAuthFlag(void);
extern int gbTxPreamble(void);
extern int gbTxCmd(unsigned short bitlen, unsigned char *pBuf, unsigned short flags);
extern int gbRxBuffer(unsigned int usTimeout, unsigned short bitlen, unsigned char *pBuf);
extern int gbRxResp(unsigned int usTimeout, unsigned short bitlen, unsigned char *pBuf, unsigned short handle);

extern uint8_t SE_Reset(uint8_t mode, uint8_t* resp_data, uint16_t* resp_len);
extern uint8_t SE_DisActive(void);
extern uint8_t SE_Apdu(uint8_t* send_data, uint32_t send_len, uint8_t* resp_data, uint16_t* resp_len);
extern uint8_t SE_Tpdu(uint8_t* send_data, uint32_t send_len, uint8_t* resp_data, uint16_t* resp_len);
#endif

#endif

