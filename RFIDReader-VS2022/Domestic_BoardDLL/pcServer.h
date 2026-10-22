#pragma once
#include "Domestic_BoardDll.h"
#include "CommandProcess.h"
/* Interface : socket */
#define SOCKET_RECEIVE_TIMEOUT_US 0
#define SOCKET_RECEIVE_TIMEOUT_S RECEIVE_TIMEOUT_S

enum {
	SELECT_INTERFACE_ERROR = -1,
	SELECT_INTERFACE_NO_DATA,
	SELECT_RECEIVE_DATA
};

int SocketSendData(void *privateData);
int SocketRecvData(void *privateData);

void SockClose();
int SockInit(INT8S socketIP[]);
int SockConnectReader(INT8S socketIP[]);
#define SERVER_PORT 7000
/* Interface : comm */

#define COM_BR CBR_115200
#define SERIAL_RECEIVE_TIMEOUT_S RECEIVE_TIMEOUT_S
#define SERIAL_RECEIVE_TIMEOUT (SERIAL_RECEIVE_TIMEOUT_S * 1000)

void PrintError(void);

int CommInit(INT8S comPort[]);

int CommSendData(void *privateData);

int CommRecvData(void *privateData);

void CommClose(void);