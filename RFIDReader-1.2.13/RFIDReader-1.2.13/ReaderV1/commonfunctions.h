
#pragma once

#include "Domestic_Board_6c.h"
#include "..\Domestic_BoardDLL\Domestic_BoardDll.h"
#include <map>
#include <string>
#include <iostream>
#include <sstream>

// CString to std::string
#define CSTR2STDSTR(a) (std::string(CT2A((LPCTSTR)(a))))
// CString to char*
#define CSTR2CHARPTR(a) ((const char *)CT2A((LPCTSTR)(a)))
// std::string to unicode CString
#define STDSTR2CSTR(a) (CString(a.c_str()))

static const int DevTypeNum = 2;
static const std::string DEVTYPE_NAME1("ISO 18000-6C");
static const std::string DEVTYPE_NAME2("GB/T 29768");
static const std::string DEVTYPE_NAME3("FDM_Pro");

static const std::string DevTypeNames[DevTypeNum] = {
    DEVTYPE_NAME1,
    DEVTYPE_NAME3};

enum
{
    enDev6c,
    enDevGB,
    enDevFDM
};

/**
static const TCHAR DEVTYPE_NAME1[] = _T("ISO 18000-6C");
static const TCHAR DEVTYPE_NAME2[] = _T("GB/T 29768");
static const TCHAR DEVTYPE_NAME3[] = _T("x_FDM");
/**/
inline static CString Int2CSting(int val)
{
    CString str;
    str.Format(_T("%d"), val);
    return str;
}

inline static int CString2Int(const CString &data, int defval)
{
    int num = defval;
    try
    {
        num = _ttoi(data);
    }
    catch (const std::exception &e)
    {
    }
    return num;
}

// 将字符0-9，a-f，A-F转换为16进制的数字
inline static INT8U ConvertHexChar(char ch)
{
    if ((ch >= '0') && (ch <= '9'))
    {
        return ch - 0x30;
    }
    if ((ch >= 'A') && (ch <= 'F'))
    {
        return ch - 'A' + 10;
    }
    if ((ch >= 'a') && (ch <= 'f'))
    {
        return ch - 'a' + 10;
    }

    return 0;
}

// 将str类型的标签转换为INT8U数组
inline static int strToINT8U(CString str, INT8U *data)
{
    // 主要为将CString类型的EPC转换为长度为16的INT8U的数组
    int i, j, t;
    int length;
    INT8U value;
    // 首先获得标签的长度，并根据标签长度开辟空间
    length = WideCharToMultiByte(CP_OEMCP, 0, str.GetBuffer(str.GetLength()), -1, NULL, 0, NULL, 0);
    if (length > 64)
    {
        length = 64;
    }
    char *pbuffer = (char *)malloc((length + 1) * sizeof(char));
    WideCharToMultiByte(CP_OEMCP, 0, str, -1, pbuffer, length, NULL, 0);
    for (i = 0; i < length / 2; i++) // 段位置
    {
        value = 0;
        for (j = 0; j < 2; j++) // INT8U，j初始值为8/4=2；INT16U初始值为16/4=4；
        {
            t = i * 2 + j; // 转换的字符字符的索引号
            value = value * 16 + ConvertHexChar(pbuffer[t]);
        }
        data[i] = value; // 将转换结果存入数组
    }
    free(pbuffer);
    return (length / 2); // 转换成功时，返回实际产生的INT8U字符数
}

inline static CString INT8U2HexString(INT8U ch)
{
    std::string hexString(2, _T('0'));
    int value = static_cast<int>(ch);
    hexString[1] = value % 16 < 10 ? _T('0') + value % 16 : _T('A') + value % 16 - 10;
    value /= 16;
    hexString[0] = value < 10 ? _T('0') + value : _T('A') + value - 10;
    return CString(hexString.c_str());
};

inline static CString BinaryStringToHexString(CString BinaryString)
{
    CString hexstring, substr;
    const static CString BinStr[16] = {
        _T("0000"),
        _T("0001"),
        _T("0010"),
        _T("0011"),
        _T("0100"),
        _T("0101"),
        _T("0110"),
        _T("0111"),
        _T("1000"),
        _T("1001"),
        _T("1010"),
        _T("1011"),
        _T("1100"),
        _T("1101"),
        _T("1110"),
        _T("1111")};
    const static CString HexStr[16] = {
        _T("0"),
        _T("1"),
        _T("2"),
        _T("3"),
        _T("4"),
        _T("5"),
        _T("6"),
        _T("7"),
        _T("8"),
        _T("9"),
        _T("A"),
        _T("B"),
        _T("C"),
        _T("D"),
        _T("E"),
        _T("F")};
    int hexlen = BinaryString.GetLength() / 4;
    for (int i = 0; i < hexlen; ++i)
    {
        substr = BinaryString.Mid(i * 4, 4);
        for (int k = 0; k < 16; k++)
        {
            if (substr == BinStr[i])
            {
                hexstring += HexStr[i];
            }
        }
    }
    return hexstring;
}

// 二进制CString转为十进制
inline static INT32U CStringBinToDecimal(const CString str)
{
    int strLen = str.GetLength();
    INT32U temp = 0;
    CString temp1(_T("0"));
    for (INT16U i = 0; i < strLen; ++i)
    {
        if (temp1 != str.GetAt(i))
            temp = temp * 2 + 1;
        else
            temp = temp * 2;
    }
    return temp;
}

// 十六进制CString转为十进制
inline static INT32U CStringHexToDecimal(const CString str)
{
    INT8U tempBuffer[128];

    int strLen = str.GetLength();
    if ((strLen & 1) == 1)
    {
        strLen += 1;
        strToINT8U(_T("0") + str, tempBuffer);
    }
    else
    {
        strToINT8U(str, tempBuffer);
    }
    INT32U temp = 0;
    for (INT16U i = 0; i < strLen / 2; ++i)
    {
        temp = temp * 256 + tempBuffer[i];
    }
    return temp;
}

// 将宽字节wchar_t*转换为单字节char*
// 该函数new完之后的内存没有释放掉
inline static char *UnicodeToAnsi(const wchar_t *szStr)
{
    int nLen = WideCharToMultiByte(CP_ACP, 0, szStr, -1, NULL, 0, NULL, NULL);
    if (nLen == 0)
    {
        return NULL;
    }
    char *pResult = new char[nLen];
    WideCharToMultiByte(CP_ACP, 0, szStr, -1, pResult, nLen, NULL, NULL);
    return pResult;
}

// CRC-16-CCITT-FALSE with polynomial x^16 + x^12 + x^5 + 1
const uint16_t POLYNOMIAL = 0x1021;
const uint16_t INITIAL_VALUE = 0xFFFF;

union U16_U8
{
    uint16_t u16;
    uint8_t u8[2];
};

inline static INT16U CalculateCRC16(const INT8U *data, int len)
{
    uint16_t crc = INITIAL_VALUE;

    for (size_t i = 0; i < len; ++i)
    {
        crc ^= (data[i] << 8); // Move byte to the high byte of crc
        for (int j = 0; j < 8; ++j)
        {
            if (crc & 0x8000)
            {
                crc = (crc << 1) ^ POLYNOMIAL; // Polynomial division
            }
            else
            {
                crc <<= 1;
            }
        }
    }
    return crc;
}