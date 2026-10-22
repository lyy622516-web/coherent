// InitReader.cpp : implementation file

#include "stdafx.h"
#include "Domestic_Board_6c.h"
#include "InitReader.h"
#include "afxdialogex.h"
#include "..\Domestic_BoardDLL\Domestic_BoardDll.h"
#include "Dlg6C.h"
#include "CBuildGroupDlg.h"
#include "commonfunctions.h"

InterfaceSel pInterfaceSel1;
IMPLEMENT_DYNAMIC(CInitReader, CDialogEx)

CInitReader::CInitReader(int devtype, CWnd *pParent /*=NULL*/)
    : CDialogEx(CInitReader::IDD, pParent), m_mvalue(2), m_txrate(0), m_rxrate(0), m_askmode(0), m_vga(_T("")), mDevtype(devtype)
{
}

CInitReader::~CInitReader()
{
}

void CInitReader::DoDataExchange(CDataExchange *pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_CBIndex(pDX, IDC_COMBOM, m_mvalue);
    DDX_CBIndex(pDX, IDC_COMBOTX, m_txrate);
    DDX_CBIndex(pDX, IDC_COMBORX, m_rxrate);
    DDX_CBIndex(pDX, IDC_COMBO_ASK, m_askmode);
    DDX_CBString(pDX, IDC_COMBO_VGA, m_vga);
}

BEGIN_MESSAGE_MAP(CInitReader, CDialogEx)
ON_BN_CLICKED(IDC_BUTTON1, &CInitReader::OnBnClickedRunInitCmd)
ON_BN_CLICKED(IDOK, &CInitReader::OnBnClickedOk)
ON_BN_CLICKED(IDC_BUTTON10, &CInitReader::OnBnClickedOpenSerial)
ON_BN_CLICKED(IDC_BUTTON11, &CInitReader::OnBnClickedCloseSerial)
ON_BN_CLICKED(IDC_BUTTON12, &CInitReader::OnBnClickedOpenSocket)
ON_BN_CLICKED(IDC_BUTTON_GRP, &CInitReader::OnBnClickedBuildGtrp)
ON_CBN_SELCHANGE(IDC_COMBOTX, &CInitReader::OnCbnSelchangeCombotx)
ON_CBN_SELCHANGE(IDC_COMBO_FRQ, &CInitReader::OnCbnSelchangeCombo4)
ON_CBN_SELCHANGE(IDC_COMBO_BUILDGRP, &CInitReader::OnCbnSelchangeBuildGrp)
END_MESSAGE_MAP()

// CInitReader message handlers
bool CInitReader::openFlag1 = false;

BOOL CInitReader::OnInitDialog()
{
    CDialogEx::OnInitDialog();
    m_hIcon1 = AfxGetApp()->LoadIcon(IDI_ICON1);
    SetIcon(m_hIcon1, TRUE);  // 设置大图标
    SetIcon(m_hIcon1, FALSE); // 设置小图标
    SetWindowText(_T("初始化读写器"));

    if (mDevtype != enDevFDM)
    {
        GetDlgItem(IDC_STATIC_LOCALFRQ)->ShowWindow(false);
        GetDlgItem(IDC_COMBO_LOCALPWR)->ShowWindow(false);
        GetDlgItem(IDC_STATIC_SELFCANCEL)->ShowWindow(false);
        GetDlgItem(IDC_COMBO_SELFCANCEL)->ShowWindow(false);
    }

    CString str;
    double fre = 920.125;
    int i = 0;
    for (; i < 20; ++i)
    {
        str.Format(_T("%.3f"), fre + i * 0.25);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FIXFRQ)))->AddString(str);
    }

    for (i = 1; i < 25; i++)
    {
        str.Format(_T("Com%d"), i);
        ((CComboBox *)(GetDlgItem(IDC_COMBO8)))->AddString(str);
    }

    for (int i = 0; i < 64; ++i)
    {
        str.Format(_T("%d"), i);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_OUTPUT)))->AddString(str);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_LOCALPWR)))->AddString(str);
    }

    for (int i = 32; i < 65; ++i)
    {
        str.Format(_T("%x"), i);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_VGA)))->AddString(str);
    }

    for (int i = 0; i < 9; ++i)
    {
        str.Format(_T("%d"), i);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_BUILDGRP)))->AddString(str);
    }

    CFileFind filefind;
    CString file(_T(".\\config.ini")), strTemp;
    BOOL bookmark = filefind.FindFile(file);
    int row;
    if (bookmark)
    {
        // com
        ::GetPrivateProfileString(_T("Peripherals"), _T("COM"), _T("Com1"), strTemp.GetBuffer(16), 16, file);
        strTemp.ReleaseBuffer();
        row = ((CComboBox *)(GetDlgItem(IDC_COMBO8)))->FindString(0, strTemp);
        ((CComboBox *)(GetDlgItem(IDC_COMBO8)))->SetCurSel(row);

        // socket
        ::GetPrivateProfileString(_T("Peripherals"), _T("IP"), _T("192.168.1.10"), strTemp.GetBuffer(16), 16, file);
        strTemp.ReleaseBuffer();
        ((CIPAddressCtrl *)(GetDlgItem(IDC_IPADDRESS1)))->SetWindowTextW(strTemp);

        // frequency hopping
        ::GetPrivateProfileString(_T("Others"), _T("FrequencyMode"), _T("定频"), strTemp.GetBuffer(16), 16, file);
        strTemp.ReleaseBuffer();
        row = ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->FindString(0, strTemp);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->SetCurSel(row);

        // frequency selection
        ::GetPrivateProfileString(_T("Others"), _T("Frequency"), _T("920.125"), strTemp.GetBuffer(16), 16, file);
        strTemp.ReleaseBuffer();
        row = ((CComboBox *)(GetDlgItem(IDC_COMBO_FIXFRQ)))->FindString(0, strTemp);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FIXFRQ)))->SetCurSel(row);

        // 输出功率
        ::GetPrivateProfileString(_T("Others"), _T("Output"), _T("20"), strTemp.GetBuffer(16), 16, file);
        strTemp.ReleaseBuffer();
        row = ((CComboBox *)(GetDlgItem(IDC_COMBO_OUTPUT)))->FindString(0, strTemp);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_OUTPUT)))->SetCurSel(row);

        // 天线选择
        ::GetPrivateProfileString(_T("Others"), _T("Antenna"), _T("1"), strTemp.GetBuffer(16), 16, file);
        strTemp.ReleaseBuffer();
        row = ((CComboBox *)(GetDlgItem(IDC_COMBO_ANTE)))->FindString(0, strTemp);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_ANTE)))->SetCurSel(row);

        // VGA
        ::GetPrivateProfileString(_T("Others"), _T("VGA"), _T("28"), strTemp.GetBuffer(16), 16, file);
        strTemp.ReleaseBuffer();
        row = ((CComboBox *)(GetDlgItem(IDC_COMBO_VGA)))->FindString(0, strTemp);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_VGA)))->SetCurSel(row);

        // M值
        ::GetPrivateProfileString(_T("Others"), _T("MValue"), _T("4"), strTemp.GetBuffer(16), 16, file);
        strTemp.ReleaseBuffer();
        row = ((CComboBox *)(GetDlgItem(IDC_COMBOM)))->FindString(0, strTemp);
        ((CComboBox *)(GetDlgItem(IDC_COMBOM)))->SetCurSel(row);

        // TX
        ::GetPrivateProfileString(_T("Others"), _T("TXrate"), _T("40"), strTemp.GetBuffer(16), 16, file);
        strTemp.ReleaseBuffer();
        row = ((CComboBox *)(GetDlgItem(IDC_COMBOTX)))->FindString(0, strTemp);
        ((CComboBox *)(GetDlgItem(IDC_COMBOTX)))->SetCurSel(row);

        // RX
        ::GetPrivateProfileString(_T("Others"), _T("RXrate"), _T("160"), strTemp.GetBuffer(16), 16, file);
        strTemp.ReleaseBuffer();
        row = ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->FindString(0, strTemp);
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->SetCurSel(row);

        // ASK mode
        ::GetPrivateProfileString(_T("Others"), _T("ASKmode"), _T("SSB-ASK"), strTemp.GetBuffer(16), 16, file);
        strTemp.ReleaseBuffer();
        row = ((CComboBox *)(GetDlgItem(IDC_COMBO_ASK)))->FindString(0, strTemp);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_ASK)))->SetCurSel(row);

        UpdateWindow();
    } // if(bookmark)
    else
    {
        ((CComboBox *)(GetDlgItem(IDC_COMBO8)))->SetCurSel(0);        // 串口号
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FIXFRQ)))->SetCurSel(0);  // 频点选择
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->SetCurSel(0);     // 频率模式
        ((CComboBox *)(GetDlgItem(IDC_COMBO_OUTPUT)))->SetCurSel(21); // 输出功率
        ((CComboBox *)(GetDlgItem(IDC_COMBO_ANTE)))->SetCurSel(0);    // 天线选择

        ((CComboBox *)(GetDlgItem(IDC_COMBOM)))->SetCurSel(2);
        ((CComboBox *)(GetDlgItem(IDC_COMBOTX)))->SetCurSel(0);
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->SetCurSel(0);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_VGA)))->SetCurSel(8);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_ASK)))->SetCurSel(0);

        // 保存配置命令参数的配置信息
        // Select
        ::WritePrivateProfileString(_T("SelectData"), _T("Target"), _T("000"), file);
        ::WritePrivateProfileString(_T("SelectData"), _T("Action"), _T("000"), file);
        ::WritePrivateProfileString(_T("SelectData"), _T("Membank"), _T("01"), file);
        ::WritePrivateProfileString(_T("SelectData"), _T("EBV"), _T("00000000"), file);
        ::WritePrivateProfileString(_T("SelectData"), _T("Length"), _T("00000000"), file);
        ::WritePrivateProfileString(_T("SelectData"), _T("Truncate"), _T("0"), file);
        // Query
        ::WritePrivateProfileString(_T("QueryData"), _T("DR"), _T("1"), file);
        ::WritePrivateProfileString(_T("QueryData"), _T("M"), _T("10"), file);
        ::WritePrivateProfileString(_T("QueryData"), _T("TRext"), _T("1"), file);
        ::WritePrivateProfileString(_T("QueryData"), _T("Sel"), _T("00"), file);
        ::WritePrivateProfileString(_T("QueryData"), _T("Session"), _T("00"), file);
        ::WritePrivateProfileString(_T("QueryData"), _T("Target"), _T("0"), file);
        ::WritePrivateProfileString(_T("QueryData"), _T("Q"), _T("2"), file);
        // Access
        ::WritePrivateProfileString(_T("AccessData"), _T("AccessPassword"), _T("00000000"), file);
        // Kill
        ::WritePrivateProfileString(_T("KillData"), _T("KillPassword"), _T("00000000"), file);
        // Lock
        ::WritePrivateProfileString(_T("LockData"), _T("Payload"), _T("00000"), file);
        // Read
        ::WritePrivateProfileString(_T("ReadData"), _T("Membank"), _T("EPC"), file);
        ::WritePrivateProfileString(_T("ReadData"), _T("WordPtr"), _T("0"), file);
        ::WritePrivateProfileString(_T("ReadData"), _T("WordCount"), _T("1"), file);
        // Write
        ::WritePrivateProfileString(_T("WriteData"), _T("Membank"), _T("USER"), file);
        ::WritePrivateProfileString(_T("WriteData"), _T("WordPtr"), _T("0"), file);
        ::WritePrivateProfileString(_T("WriteData"), _T("Data"), _T("0000"), file);
        // 盘存次数
        ::WritePrivateProfileString(_T("Inventory"), _T("InventoryCount"), _T("1"), file);
    } // else(bookmark)

    return TRUE;
    // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}

// 新初始化
void CInitReader::OnBnClickedRunInitCmd()
{
    UpdateData();
    CString str;
    INITGBCONFIG init6cconfig;

    if (m_txrate == 0)
        switch (m_rxrate)
        {
        case 0:
            init6cconfig.config2 = 0x00;
            init6cconfig.config1 = 0xC8 + 2 * m_mvalue;
            break;
        case 1:
            init6cconfig.config2 = 0x04;
            init6cconfig.config1 = 0xC6 + 2 * m_mvalue;
            break;
        case 2:
            init6cconfig.config2 = 0x28;
            init6cconfig.config1 = 0xC4 + 2 * m_mvalue;
            break;
        default:
            init6cconfig.config2 = 0x28;
            init6cconfig.config1 = 0xC8;
            break;
        }

    if (m_txrate == 1)
        switch (m_rxrate)
        {
        case 0:
            init6cconfig.config2 = 0x44;
            init6cconfig.config1 = 0xC6 + 2 * m_mvalue;
            break;
        case 1:
            init6cconfig.config2 = 0x48;
            init6cconfig.config1 = 0xC4 + 2 * m_mvalue;
            break;
        case 2:
            init6cconfig.config2 = 0x78;
            init6cconfig.config1 = 0xC2 + 2 * m_mvalue;
            break;
        default:
            init6cconfig.config2 = 0x48;
            init6cconfig.config1 = 0xC8;
            break;
        }

    if (m_txrate == 2)
        switch (m_rxrate)
        {
        case 0:
            init6cconfig.config2 = 0xC8;
            init6cconfig.config1 = 0xC4 + 2 * m_mvalue;
            break;
        case 1:
            init6cconfig.config2 = 0xD8;
            init6cconfig.config1 = 0xC2 + 2 * m_mvalue;
            break;
        case 2:
            init6cconfig.config2 = 0xFC;
            init6cconfig.config1 = 0xC0 + 2 * m_mvalue;
            break;
        default:
            init6cconfig.config2 = 0xC8;
            init6cconfig.config1 = 0xC8;
            break;
        }

    switch (m_askmode)
    {
    case 1:
        init6cconfig.config2 += 1;
        break;
    case 2:
        init6cconfig.config2 += 2;
    default:
        break;
    }

    switch (m_mvalue)
    {
    case 0:
        init6cconfig.config3 = 0x06;
        break;
    case 1:
        init6cconfig.config3 = 0x46;
        break;
    case 2:
        init6cconfig.config3 = 0x86;
        break;
    case 3:
        init6cconfig.config3 = 0xC6;
        break;
    default:
        init6cconfig.config3 = 0x86;
        break;
    }
    init6cconfig.config4 = 0x50;

    init6cconfig.single_tag = (INT8U)((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->GetCurSel();
    INT8U randFreq = init6cconfig.single_tag;
    // 0表示单标签，1表示多标签
    // 新版本借用此变量：0表示定频，1表示跳频
    INT16U ret = 0;
    ret = InitReader(&init6cconfig);
    if (ret)
    {
        ret = InitReader(&init6cconfig);
        if (ret)
        {
            CString tempstr;
            tempstr.Format(_T("(错误代码:%d) 初始化读写器失败！\n"), ret);
            MessageBox(tempstr, _T("初始化1失败"));
            return;
        }
    }

    // 获取配置控制寄存器5、6、7、8的值
    INT8U configBuffer1 = 0x10;
    INT8U configBuffer2 = 0xA0;
    INT8U configBuffer3 = 0x10;
    INT8U configBuffer4 = 0xA0;

    INT8U configBuffer[12] = {0};
    // 打包发送数据包，第一个字节表示长度，这里写33
    if (mDevtype == enDevFDM)
    {
        configBuffer[0] = 12;
        configBuffer[10] = ((CComboBox *)(GetDlgItem(IDC_COMBO_LOCALPWR)))->GetCurSel();
        configBuffer[11] = ((CComboBox *)(GetDlgItem(IDC_COMBO_SELFCANCEL)))->GetCurSel();
    }
    else
    {
        configBuffer[0] = 10;
    }

    // 先复制配置控制寄存器5、6、7、8的值
    memcpy(configBuffer + 1, (INT8 *)&configBuffer1, 1);
    memcpy(configBuffer + 2, (INT8 *)&configBuffer2, 1);
    memcpy(configBuffer + 3, (INT8 *)&configBuffer3, 1);
    memcpy(configBuffer + 4, (INT8 *)&configBuffer4, 1);

    // 获取配置配置4351命令的参数值
    // 选频
    INT8U index = 0;
    if (randFreq)
        index = rand() % 20;
    else
        index = ((CComboBox *)(GetDlgItem(IDC_COMBO_FIXFRQ)))->GetCurSel();
    configBuffer[5] = index;

    // 本振功率
    configBuffer[6] = 0;
    // 输出功率
    index = ((CComboBox *)(GetDlgItem(IDC_COMBO_OUTPUT)))->GetCurSel();
    configBuffer[7] = index;

    // 增益
    INT8U configBuffer8 = 0;
    // if (m_mvalue == 2 && m_rxrate == 2)
    //	configBuffer8 = 0xFF;
    // else
    configBuffer8 = CStringHexToDecimal(m_vga);
    memcpy(configBuffer + 8, (INT8 *)&configBuffer8, 1);
    // 天线
    index = ((CComboBox *)(GetDlgItem(IDC_COMBO_ANTE)))->GetCurSel();
    configBuffer[9] = index;

    ret = InitConfigReg(configBuffer);
    if (ret)
    {
        ret = InitConfigReg(configBuffer);
        if (ret)
        {
            CString tempstr;
            tempstr.Format(_T("(错误代码:%d) 初始化控制寄存器失败!"), ret);
            MessageBox(tempstr, _T("初始化2失败"));
            return;
        }
    }
    {
        int successnum = 0;
        for (int i = 0; i < m_GrpCount; ++i)
        {
            //INT8U cmd[6];
			INT8U cmd[4];
            cmd[0] = mBuildGtpCmd[i].frq;
            cmd[1] = mBuildGtpCmd[i].pwr;
            cmd[2] = mBuildGtpCmd[i].stn;
            cmd[3] = mBuildGtpCmd[i].ant;
   /*         {
                U16_U8 crcdata;
                crcdata.u16 = CalculateCRC16(cmd, 4);
                for (int i = 0; i < 2; ++i)
                {
                    cmd[4 + i] = crcdata.u8[i];
                }
            }*/

            CString str;
			str.Format(_T("第 %d 个组网失败, 希望重试吗?"), i + 1);

			while (RFID_NO_ERROR != BuildGrp_FDM(cmd))
			{
				if (RFID_NO_ERROR != BuildGrp_FDM(cmd))		
				{
					if (IDCANCEL == MessageBox(str, _T("组网信息"), MB_OKCANCEL))
					{
						break;
					}
				}
			}
			if (RFID_NO_ERROR == BuildGrp_FDM(cmd))
			{
				++successnum;
			}
			//++successnum;
        }

        if (m_GrpCount > 0)
        {
            CString str;
			str.Format(_T("组网:成功 %d 个, 失败 %d 个"), successnum, m_GrpCount - successnum);
            MessageBox(str, _T("组网信息"));
        }
    }
    MessageBox(_T("初始化读写器成功!"), _T("初始化成功"));
}

// 退出按钮，保存配置的参数到文件
void CInitReader::OnBnClickedOk()
{
    UpdateData();
    CString file(_T(".\\config.ini")), str;

    // 单标签，多标签；新版本表示定频还是跳频
    ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("Others"), _T("FrequencyMode"), str, file);
    // 定频频点选择
    ((CComboBox *)(GetDlgItem(IDC_COMBO_FIXFRQ)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("Others"), _T("Frequency"), str, file);
    // 输出功率
    ((CComboBox *)(GetDlgItem(IDC_COMBO_OUTPUT)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("Others"), _T("Output"), str, file);
    // 天线选择
    ((CComboBox *)(GetDlgItem(IDC_COMBO_ANTE)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("Others"), _T("Antenna"), str, file);
    // m
    ((CComboBox *)(GetDlgItem(IDC_COMBOM)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("Others"), _T("MValue"), str, file);
    // tx
    ((CComboBox *)(GetDlgItem(IDC_COMBOTX)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("Others"), _T("TXrate"), str, file);
    // rx
    ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("Others"), _T("RXrate"), str, file);
    // VGA
    ((CComboBox *)(GetDlgItem(IDC_COMBO_VGA)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("Others"), _T("VGA"), str, file);
    // ASK
    ((CComboBox *)(GetDlgItem(IDC_COMBO_ASK)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("Others"), _T("ASKmode"), str, file);
    // 串口
    ((CComboBox *)(GetDlgItem(IDC_COMBO8)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("Peripherals"), _T("COM"), str, file);
    // 网口
    ((CIPAddressCtrl *)(GetDlgItem(IDC_IPADDRESS1)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("Peripherals"), _T("IP"), str, file);

    CDialogEx::OnOK();
}

// 打开串口
void CInitReader::OnBnClickedOpenSerial()
{
    CString com;
    ((CComboBox *)(GetDlgItem(IDC_COMBO8)))->GetWindowTextW(com);
    if (com.GetLength() > 4)
    {
        com = L"\\\\.\\" + com;
    }
    pInterfaceSel1.intSel = 1;
    char *comport;
    comport = UnicodeToAnsi(com.GetBuffer(com.GetLength())); // 将CString转换为CHAR
    for (int i = 0; i < 10; ++i)
        pInterfaceSel1.comPort[i] = comport[i];
    INT16U ret = 0;
    bool test = openFlag1;
    if (openFlag1)
    {
        MessageBox(_T("请先关闭串口!"), _T("提示"));
    }
    else
    {
        ret = OpenRFIDDll(pInterfaceSel1);
        if (ret != RFID_NO_ERROR)
        {
            ret = OpenRFIDDll(pInterfaceSel1);
            if (ret != RFID_NO_ERROR)
            {
                MessageBox(_T("串口打开失败!"), _T("提示"));
                return;
            }
        }
        openFlag1 = true;
        MessageBox(_T("串口打开成功!"), _T("提示"));
    }
    return;
}

// 关闭串口
void CInitReader::OnBnClickedCloseSerial()
{
    INT16U ret = 0;
    if (openFlag1)
    {
        ret = CloseRFIDDll(pInterfaceSel1);
        if (ret != RFID_NO_ERROR)
        {
            MessageBox(_T("关闭串口失败!"), _T("提示"));
            return;
        }
        openFlag1 = false;
        MessageBox(_T("串口关闭成功!"), _T("提示"));
        return;
    }
    else
    {
        MessageBox(_T("串口未打开!"), _T("提示"));
    }
}

// 打开socket
void CInitReader::OnBnClickedOpenSocket()
{
    UpdateData();
    CString sock;
    ((CIPAddressCtrl *)(GetDlgItem(IDC_IPADDRESS1)))->GetWindowTextW(sock);

    pInterfaceSel1.intSel = 0;
    char *ip;
    ip = UnicodeToAnsi(sock.GetBuffer(sock.GetLength())); // 将CString转换为CHAR
    int len = sock.GetLength();
    memset(pInterfaceSel1.ipAddr, '\0', 16);
    for (int i = 0; i < len; ++i)
        pInterfaceSel1.ipAddr[i] = ip[i];

    INT16U ret = 0;
    if (openFlag1)
    {
        MessageBox(_T("请先关闭接口!"), _T("提示"));
    }
    else
    {
        ret = OpenRFIDDll(pInterfaceSel1);
        if (ret != RFID_NO_ERROR)
        {
            ret = OpenRFIDDll(pInterfaceSel1);
            if (ret != RFID_NO_ERROR)
            {
                MessageBox(_T("网口打开失败!"), _T("提示"));
                return;
            }
        }
        openFlag1 = true;
        MessageBox(_T("网口打开成功!"), _T("提示"));
    }
    return;
}

void CInitReader::OnBnClickedBuildGtrp()
{
    if (m_GrpCount > 0)
    {
        CBuildGroupDlg dlg(m_GrpCount, mBuildGtpCmd);
        dlg.DoModal();
    }
}

// 更新rxrate
void CInitReader::OnCbnSelchangeCombotx()
{
    UpdateData();
    ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->ResetContent();
    // 40;80;160;320;640;
    switch (m_txrate)
    {
    case 0:
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->AddString(_T("40"));
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->AddString(_T("80"));
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->AddString(_T("160"));
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->SetCurSel(0);
        break;
    case 1:
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->AddString(_T("80"));
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->AddString(_T("160"));
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->AddString(_T("320"));
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->SetCurSel(0);
        break;
    case 2:
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->AddString(_T("160"));
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->AddString(_T("320"));
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->AddString(_T("640"));
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->SetCurSel(0);
        break;
    default:
        ((CComboBox *)(GetDlgItem(IDC_COMBORX)))->AddString(_T("160"));
        break;
    }
}

// 更新频率选择
void CInitReader::OnCbnSelchangeCombo4()
{
    int m = ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->GetCurSel();
    // 定频;跳频;
    if (m == 0)
        GetDlgItem(IDC_COMBO_FIXFRQ)->EnableWindow(true);
    else
        GetDlgItem(IDC_COMBO_FIXFRQ)->EnableWindow(false);
}

void CInitReader::OnCbnSelchangeBuildGrp()
{
    m_GrpCount = ((CComboBox *)(GetDlgItem(IDC_COMBO_BUILDGRP)))->GetCurSel();
}