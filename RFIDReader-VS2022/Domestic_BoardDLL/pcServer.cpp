// pcServer.cpp : �������̨Ӧ�ó������ڵ�

#include "stdafx.h"
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")


SOCKET  m_clientSocket = INVALID_SOCKET;

int RegisterSocketFunc(void)
{
	REGISTER_FUNC(pCommandSendFunc, &SocketSendData);
	REGISTER_FUNC(pCommandRecvFunc, &SocketRecvData);

	return 0;
}

int RegisterSerialFunc(void)
{
	REGISTER_FUNC(pCommandSendFunc, &CommSendData);
	REGISTER_FUNC(pCommandRecvFunc, &CommRecvData);

	return 0;
}

Domestic_Board_API INT16U OpenRFIDDll(InterfaceSel interfaceSel)
{
	int ret = RFID_NO_ERROR;

	switch (interfaceSel.intSel)
	{
	case RFID_INTERFACE_SOCKET:
		RegisterSocketFunc();
		ret = SockInit(interfaceSel.ipAddr);
		//		ret = ConnectReader(interfaceSel);
		break;
	case RFID_INTERFACE_COMM:
		RegisterSerialFunc();
		ret = CommInit(interfaceSel.comPort);
		break;
	default:
		//printf("Open RFID dll interface params error\n");
		return RFID_REMOTE_INTERFACE_SELECT_PARAMS_ERROR;
	}
	return ret;
}

Domestic_Board_API INT16U ConnectReader(InterfaceSel interfaceSel)
{
	int ret = RFID_NO_ERROR;

	switch (interfaceSel.intSel)
	{
	case RFID_INTERFACE_SOCKET:
		ret = SockConnectReader(interfaceSel.ipAddr);
		break;
	case RFID_INTERFACE_COMM:
		//do nothing
		break;
	default:
		//       LOG1("Open RFID dll interface params error\n");
		return RFID_REMOTE_INTERFACE_SELECT_PARAMS_ERROR;
	}
	return ret;
}

Domestic_Board_API INT16U CloseRFIDDll(InterfaceSel interfaceSel)
{
	switch (interfaceSel.intSel)
	{
	case RFID_INTERFACE_SOCKET:
		SockClose();
		break;
	case RFID_INTERFACE_COMM:
		CommClose();
		break;
	default:
		//printf("Close RFID Dll interface parmas error\n");
		return RFID_REMOTE_INTERFACE_SELECT_PARAMS_ERROR;
	}
	return RFID_NO_ERROR;
}

int SockInit(INT8S socketIP[])
{
	WORD wVersionRequested;
	WSADATA wsaData;
	wVersionRequested = MAKEWORD(2, 2);

	if (WSAStartup(wVersionRequested, &wsaData) != 0)
	{
		//printf("%s\n","Winsocket����ʧ�ܣ�");
		return RFID_REMOTE_SOCKET_OPEN_WSA_FAIL;
	}
	int ret = SockConnectReader(socketIP);
	if (ret != RFID_NO_ERROR)
		return ret;
#if 0
	m_clientSocket = WSASocket(AF_INET, SOCK_STREAM, 0, NULL, 0, WSA_FLAG_OVERLAPPED);//�����׽���0,SOCK_STREAM,FD_CONNECT
	if (m_clientSocket == INVALID_SOCKET)
	{
		WSACleanup();
		return RFID_REMOTE_SOCKET_SETUP_FAIL;
	}
	sockaddr_in SevAddr;

	SevAddr.sin_family = AF_INET;
	SevAddr.sin_port = htons(SERVER_PORT);
	SevAddr.sin_addr.S_un.S_addr = inet_addr((char *)socketIP);
	if (connect(m_clientSocket, (struct sockaddr*)&SevAddr, sizeof(SevAddr)))
	{
		//WSACleanup();
		return RFID_REMOTE_SOCKET_CONNECT_FAIL;
	}
	Sleep(20);
#endif
	return RFID_NO_ERROR;
}

int SockConnectReader(INT8S socketIP[])
{
	if (m_clientSocket != INVALID_SOCKET)
	{
		closesocket(m_clientSocket);
	}
	m_clientSocket = WSASocket(AF_INET, SOCK_STREAM, 0, NULL, 0, WSA_FLAG_OVERLAPPED);//�����׽���0,SOCK_STREAM,FD_CONNECT
	if (m_clientSocket == INVALID_SOCKET)
	{
		WSACleanup();
		return RFID_REMOTE_SOCKET_SETUP_FAIL;
	}
	sockaddr_in SevAddr;
	SevAddr.sin_family = AF_INET;
	SevAddr.sin_port = htons(SERVER_PORT);
	SevAddr.sin_addr.S_un.S_addr = inet_addr((char *)socketIP);
	if (connect(m_clientSocket, (struct sockaddr*)&SevAddr, sizeof(SevAddr)))
	{
		//WSACleanup();
		return RFID_REMOTE_SOCKET_CONNECT_FAIL;
	}
	Sleep(20);
	return RFID_NO_ERROR;
}

void SockClose(void)
{
	if (INVALID_SOCKET != m_clientSocket)
	{
		closesocket(m_clientSocket);
	}
	WSACleanup();
}

int SocketRecvData(void *privateData)
{
	fd_set fdset;
	struct timeval tv;
	int result = 0;
	RecvParams_t recvParams = *(RecvParams_t *)privateData;
	uint32 totalRecvLen = recvParams.recvLen;
	uint32 recvLen = totalRecvLen;
	uint8 *precvBuff = recvBuff;
	FD_ZERO(&fdset);
	FD_SET(m_clientSocket, &fdset);
	tv.tv_sec = recvParams.timeout;
	tv.tv_usec = 0;
	while (1)
	{
		result = select(0, &fdset, NULL, NULL, &tv);
		if (result == SOCKET_ERROR)
		{
			return SELECT_INTERFACE_ERROR;
		}
		else if (result == 0)
		{
			/* receive timeout */
			return SELECT_INTERFACE_NO_DATA;
		}
		else
		{
			result = recv(m_clientSocket, (char *)precvBuff, recvLen, 0);
			if (result == recvLen)
			{
				return totalRecvLen;
			}
			else if (result < recvLen)
			{
				recvLen -= result;
				precvBuff += result;
			}
			else
			{
				//				LOG1("Socket recv error\n");
				return SELECT_INTERFACE_ERROR;
			}
		}
	}
}

int SocketSendData(void *privateData)
{
	int ret = 0;
	int len = *(int *)privateData;

	/* clear receive buffer firstly */
	struct timeval tmOut;
	tmOut.tv_sec = 0;
	tmOut.tv_usec = 0;
	fd_set fds;
	FD_ZERO(&fds);
	FD_SET(m_clientSocket, &fds);

	uint8 temBuf[32];
	memset(temBuf, 0, sizeof(temBuf));
	while (1)
	{
		ret = select(0, &fds, NULL, NULL, &tmOut);
		if (ret == SOCKET_ERROR)
		{
			return SELECT_INTERFACE_ERROR;
		}
		else if (ret == 0)
		{
			break;
		}
		else
		{
			ret = recv(m_clientSocket, (int8 *)temBuf, sizeof(temBuf), 0);
			if (ret == -1)
			{
				return SELECT_INTERFACE_ERROR;
			}
		}
	}
	/* send data */
	ret = send(m_clientSocket, (const char *)sendBuff, len, 0);
	if (ret != len)
	{
		return SELECT_INTERFACE_ERROR;
	}
	return 0;
}

void PrintError(void)
{
	wchar_t errorMsg[128] = { 0 };
	char error[256] = { 0 };
	int wstrLen;
	int ret = 0;
	size_t conv = 0;
	DWORD errCode = GetLastError();

	FormatMessage(
		FORMAT_MESSAGE_FROM_SYSTEM |
		FORMAT_MESSAGE_IGNORE_INSERTS,
		NULL,
		errCode,
		MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
		errorMsg,
		128,
		NULL);
	wstrLen = wcslen(errorMsg) + 1;
	wcstombs_s(&conv, error, wstrLen, errorMsg, _TRUNCATE);

	//printf("error occurs: error code = %d\n", errCode);
}

HANDLE hSerial;

int CommInit(INT8S comPort[])
{
	DCB dcbSerialParams = { 0 };
#ifdef UNICODE
	wchar_t portName[10] = { 0 };
	mbstowcs(portName, (char *)comPort, 10);
#else
	char *portName = comPort;
#endif
	hSerial = CreateFile(portName, GENERIC_READ | GENERIC_WRITE, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
	if (hSerial == INVALID_HANDLE_VALUE)
	{
		PrintError();
		return RFID_REMOTE_COMM_OPEN_PORT_FAIL;
	}

	dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
	if (!GetCommState(hSerial, &dcbSerialParams))
	{
		PrintError();
		CloseHandle(hSerial);
		return RFID_REMOTE_COMM_SETTING_PORT_PARAMS_FAIL;
	}
	dcbSerialParams.BaudRate = COM_BR;
	dcbSerialParams.ByteSize = 8;
	dcbSerialParams.StopBits = ONESTOPBIT;
	dcbSerialParams.Parity = NOPARITY;

	if (!SetCommState(hSerial, &dcbSerialParams))
	{
		PrintError();
		CloseHandle(hSerial);
		return RFID_REMOTE_COMM_SETTING_PORT_PARAMS_FAIL;
	}

	COMMTIMEOUTS timeouts = { 0 };
	timeouts.ReadIntervalTimeout = 50;
	timeouts.ReadTotalTimeoutConstant = SERIAL_RECEIVE_TIMEOUT;
	/* configure receive timeout value = mutiplier * receive length */
	timeouts.ReadTotalTimeoutMultiplier = 0;

	if (!SetCommTimeouts(hSerial, &timeouts))
	{
		PrintError();
		CloseHandle(hSerial);
		return RFID_REMOTE_COMM_SETTING_PORT_PARAMS_FAIL;
	}
	return RFID_NO_ERROR;
}

int CommSendData(void *privateData)
{
	DWORD nSendBytes = 0;
	int sendLen = (*(int *)privateData);
	/* TODO : clear receive buffer */
	PurgeComm(hSerial, PURGE_TXCLEAR | PURGE_RXCLEAR);
	if (!WriteFile(hSerial, sendBuff, sendLen, &nSendBytes, NULL))
	{
		PrintError();
		//CloseHandle(hSerial);
		//return SELECT_INTERFACE_ERROR;
		return -1;
	}
	return 0;
}

int CommRecvData(void *privateData)
{
	DWORD nRecvBytes = 0;
	RecvParams_t recvParams = *(RecvParams_t *)privateData;
	int totalRecvLen = recvParams.recvLen;
	int recvLen = totalRecvLen;
	uint8 *precvBuff = (uint8 *)recvBuff;
	int8 recvFinish = 0;


	COMMTIMEOUTS timeouts = { 0 };
	timeouts.ReadIntervalTimeout = 50;
	timeouts.ReadTotalTimeoutConstant = recvParams.timeout * 1000; //millisecond
	/* configure receive timeout value = mutiplier * receive length */
	timeouts.ReadTotalTimeoutMultiplier = 0;

	if (!SetCommTimeouts(hSerial, &timeouts))
	{
		PrintError();
		CloseHandle(hSerial);
		//return SELECT_INTERFACE_ERROR;
		return -1;
	}
	while (!recvFinish)
	{
		if (!ReadFile(hSerial, precvBuff, recvLen, &nRecvBytes, NULL))
		{
			PrintError();
			CloseHandle(hSerial);
			//return SELECT_INTERFACE_ERROR;
			return -1;
		}
		if (nRecvBytes == recvLen)
		{
			return totalRecvLen;
		}
		else if (nRecvBytes == 0)
		{
			//return SELECT_INTERFACE_NO_DATA;
			return 0;
		}
		else if (nRecvBytes < recvLen)
		{
			recvLen -= nRecvBytes;
			precvBuff += nRecvBytes;
		}
		else
		{
		}
	}
	return totalRecvLen;
}

void CommClose(void)
{
	if (hSerial != INVALID_HANDLE_VALUE)
	{
		CloseHandle(hSerial);
	}
}