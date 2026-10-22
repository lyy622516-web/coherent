// Dlg6C.cpp : implementation file
//
#include <algorithm>

#include "stdafx.h"
#include "commonfunctions.h"
#include "InitReader.h"
#include "DlgFDM.h"
#include "DlgEditTag.h"
#include "..\Domestic_BoardDLL\Domestic_BoardDll.h"

using namespace std;

bool CDlgFDM::invFlag = true;

namespace DLGFDM
{

    /*
    buffer: 30 (length 48) DF EC 05 1D -> EPC (27 E2) CRC
    buffer: 38 (length 56) DF EC 05 1D 5C -> EPC (27 E2) CRC
    */
    std::map<CString, CDlgFDM::Epcdata> mMap;
    // 提取并转换EPC格式
    INT32S restoreEPC(const INT8U *pBuffer, InventoryInfo *pt)
    {
        CDlgFDM::Epcdata data;
        ZeroMemory(data.EPC, sizeof(data.EPC));
        ZeroMemory(data.CRC, sizeof(data.CRC));
        INT8U dataLen = (pBuffer[0]);
        data.len = dataLen - 2;
        data.bShow = false;
        data.bCFG = false;
        data.bSleep = false;

        CString strTemp;
        for (INT8U i = 0; i < dataLen - 2; ++i)
        {
            data.EPC[i] = pBuffer[1 + i];
            strTemp.Format(_T("%02X"), pBuffer[1 + i]);
            // X 表示以十六进制形式输出
            // 02 表示不足两位，前面补0输出；超过两位，不影响
            data.strEPC += strTemp;
        }
        for (INT8U i = 0; i < 2; ++i)
        {
            data.CRC[i] = pBuffer[1 + data.len + i];
            strTemp.Format(_T("%02X"), pBuffer[1 + data.len + i]);
            // X 表示以十六进制形式输出
            // 02 表示不足两位，前面补0输出；超过两位，不影响
            data.strCRC += strTemp;
        }

        if (mMap.find(data.strEPC) == mMap.end())
        {
			data.count = 1;
            mMap[data.strEPC] = data;
		}
		else {
			++mMap[data.strEPC].count;
		}

        return 0;
    }
};

// 盘存标签线程
UINT CDlgFDM::InventoryTagThread(LPVOID pParam)
{
    CDlgFDM *UhfDlg = (CDlgFDM *)pParam;
    CString str;
    int queryCount = 0;

    INT16U ret = 0;
    invFlag = true;
    inventory_FDM invconfig;
    invconfig.rc._FDM_RC_V = ((CComboBox *)(UhfDlg->GetDlgItem(IDC_COMBO_RCDATA)))->GetCurSel();
    invconfig.ss._FDM_SS_Q = ((CComboBox *)(UhfDlg->GetDlgItem(IDC_COMBO_SSDATA)))->GetCurSel();
    invconfig.sa._FDM_SA_S = ((CComboBox *)(UhfDlg->GetDlgItem(IDC_COMBO_SADATA)))->GetCurSel();

    if (UhfDlg->m_mainListCtrl.GetItemCount() != 0) // 行数
        UhfDlg->m_mainListCtrl.DeleteAllItems();
    DLGFDM::mMap.clear();

    while (invFlag)
    {
        PUserCallback pInventoryCallback = DLGFDM::restoreEPC;
		Sleep(500);
        ret = InventoryTag_FDM(&invconfig, NULL, DLGFDM::restoreEPC);

        if (ret)
        {
            str.Format(_T("(错误代码:%d) 盘存命令InventoryTag_FDM 执行失败!"), ret);
            UhfDlg->insertString(str);
            continue;
        }
        else
        {
            CString strTemp;
            for (std::map<CString, Epcdata>::iterator it = DLGFDM::mMap.begin();
                 it != DLGFDM::mMap.end(); ++it)
            {
                if (it->second.bShow == false)
                {
                    int row = UhfDlg->m_mainListCtrl.GetItemCount(); // 获取IDC_LIST1指针后指向GetItemCount()
                    strTemp.Format(_T("%4d"), row + 1);
                    UhfDlg->m_mainListCtrl.InsertItem(row, strTemp);               // 插入行
                    UhfDlg->m_mainListCtrl.SetItemText(row, 1, it->second.strEPC); // EPC
                    UhfDlg->m_mainListCtrl.SetItemText(row, 2, it->second.strCRC); // CRC
					it->second.rowidx = row;
					UhfDlg->m_mainListCtrl.Invalidate();
                    it->second.bShow = true;
				}
				else {
					CString val;
					val.Format(_T("%d"), it->second.count);
					((CListCtrl *)(UhfDlg->GetDlgItem(IDC_LIST1)))->SetItemText(it->second.rowidx, 5, val);
				}
            }
        }
    }

	if (DLGFDM::mMap.size() == 0 && ret)
	{
	    // str.Format(_T("(错误代码:%d) InventoryTag_6C 执行失败!"), ret);
	    // UhfDlg->insertString(str);
	    return 1;
	}

	int count = DLGFDM::mMap.size();

	UhfDlg->insertString(_T("盘存命令InventoryTag_FDM 执行完成!"));
	str.Format(_T("一共盘存到 %d 张标签。"), count);
   

    if (count < 8)
    {
        UhfDlg->UpdateComboNum(IDC_COMBO_SCNUM, count);
        UhfDlg->UpdateComboNum(IDC_COMBO_PRNUM, count);
    }

    UhfDlg->insertString(str);
    return 0;
}

void CDlgFDM::insertString(CString str)
{
    this->m_mainList.SetCurSel(-1); // 取消用户选择的某一行
    this->m_mainList.AddString(str);
    this->m_mainList.SetCaretIndex(this->m_mainList.GetCount() - 1);
    this->m_mainList.UpdateWindow();
}

void CDlgFDM::UpdateComboNum(UINT ctrlid, int count)
{
    ((CComboBox *)(GetDlgItem(ctrlid)))->ResetContent();

	if (count == 0)
	{
		((CComboBox *)(GetDlgItem(ctrlid)))->ResetContent();
		return;
	}
    for (int i = count; i >= 1; i--)
    {
        ((CComboBox *)(GetDlgItem(ctrlid)))->InsertString(0, Int2CSting(i));
    }
}

/*
5~20：min{8，显示框标签个数}
30：min{5，显示框标签个数}
40：min{4，显示框标签个数}
50：min{3，显示框标签个数}
60~110：min{2，显示框标签个数}
*/
int CDlgFDM::maxTagnum(int rate)
{
    if (rate < 3)
    {
        return 8;
    }
    if (rate == 3)
    {
        return 5;
    }
    if (rate == 4)
    {
        return 4;
    }
    if (rate == 5)
    {
        return 3;
    }
    return 2;
}

IMPLEMENT_DYNAMIC(CDlgFDM, CDialogEx)

CDlgFDM::CDlgFDM(CWnd *pParent /*=NULL*/)
    : CDialogEx(CDlgFDM::IDD, pParent), m_writeData(_T("")), m_lockPayload(_T("")), m_permalockMask(_T(""))
{
}

CDlgFDM::~CDlgFDM()
{
}

void CDlgFDM::DoDataExchange(CDataExchange *pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_LIST2, m_mainList);
    DDX_Control(pDX, IDC_LIST1, m_mainListCtrl);
    DDX_Text(pDX, IDC_EDIT_WRITE, m_writeData);
}

BEGIN_MESSAGE_MAP(CDlgFDM, CDialogEx)
ON_BN_CLICKED(IDC_BUTTON_INIT, &CDlgFDM::OnBnClickedInit)
ON_BN_CLICKED(IDC_CLEARLIST, &CDlgFDM::OnBnClickedClearList)
ON_BN_CLICKED(IDC_CLEAR_INFO, &CDlgFDM::OnBnClickedClearInfo)
ON_BN_CLICKED(IDC_BUTTON_INVTORY, &CDlgFDM::OnBnClickedInvtoryOrStop)

ON_BN_CLICKED(IDC_BUTTON_CONFIG, &CDlgFDM::OnBnClicked_Config)
ON_BN_CLICKED(IDC_BUTTON_SLEEP, &CDlgFDM::OnBnClicked_Sleep)
ON_BN_CLICKED(IDC_BUTTON_SCTAG, &CDlgFDM::OnBnClickedButtonSCTag)
ON_BN_CLICKED(IDC_BUTTON_PRTAG, &CDlgFDM::OnBnClickedButtonPRTag)
ON_BN_CLICKED(IDOK, &CDlgFDM::OnBnClickedOk)
ON_BN_CLICKED(IDC_EXPAND, &CDlgFDM::OnBnClickedExpand)

// ON_BN_CLICKED(IDC_BLOCKERASE, &CDlgFDM::OnBnClickedBlockerase)
ON_BN_CLICKED(IDC_BUTTON_READ, &CDlgFDM::OnBnClickedRead)
ON_BN_CLICKED(IDC_BUTTON_WRITE, &CDlgFDM::OnBnClickedWrite)
ON_CBN_SELCHANGE(IDC_COMBO_SCRATE, &CDlgFDM::OnCbnSelchangeComboScrate)
ON_CBN_SELCHANGE(IDC_COMBO_PRNUM, &CDlgFDM::OnCbnSelchangeComboPrnum)

ON_BN_CLICKED(IDC_BLOCKERASE, &CDlgFDM::OnBnClickedBlockerase)
END_MESSAGE_MAP()

// CDlgFDM message handlers
BOOL CDlgFDM::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    m_hIcon1 = AfxGetApp()->LoadIcon(IDI_ICON1);
    SetIcon(m_hIcon1, TRUE);  // 设置大图标
    SetIcon(m_hIcon1, FALSE); // 设置小图标
    SetWindowText(_T("FDM 协议"));
    // TODO:  Add extra initialization here
    RECT rect;
    ((CListCtrl *)(GetDlgItem(IDC_LIST1)))->SetExtendedStyle(LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);
    ((CListCtrl *)(GetDlgItem(IDC_LIST1)))->GetWindowRect(&rect);
    double wid = (double)(rect.right - rect.left) / 100;
    ((CListCtrl *)(GetDlgItem(IDC_LIST1)))->InsertColumn(0, _T("序号"), LVCFMT_CENTER, wid * 10);
	((CListCtrl *)(GetDlgItem(IDC_LIST1)))->InsertColumn(1, _T("产品电子编号(EPC)"), LVCFMT_CENTER, wid * 32);
    ((CListCtrl *)(GetDlgItem(IDC_LIST1)))->InsertColumn(2, _T("CRC-16"), LVCFMT_CENTER, wid * 13);
    ((CListCtrl *)(GetDlgItem(IDC_LIST1)))->InsertColumn(3, _T("分配状态"), LVCFMT_CENTER, wid * 15);
    ((CListCtrl *)(GetDlgItem(IDC_LIST1)))->InsertColumn(4, _T("休眠状态"), LVCFMT_CENTER, wid * 15);
	((CListCtrl *)(GetDlgItem(IDC_LIST1)))->InsertColumn(5, _T("盘存次数"), LVCFMT_CENTER, wid * 15);

    int row = 0;
    CString strTemp;
    CString file(_T(".\\config.ini"));

    CRect rectSeparator;

    GetWindowRect(&rectLarge);
    GetDlgItem(IDC_LINE)->GetWindowRect(&rectSeparator);

    rectSmall.left = rectLarge.left;
    rectSmall.top = rectLarge.top;
    rectSmall.right = rectLarge.right;
    rectSmall.bottom = rectSeparator.bottom;
    SetWindowPos(NULL, 0, 0, rectSmall.Width(), rectSmall.Height(), SWP_NOMOVE | SWP_NOZORDER);

#pragma region FDM_X

    /*Binary 0000 - 1011 */
    const int rates[12] = {5, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110};
    for (int i = 11; i >= 0; i--)
    {
        ((CComboBox *)(GetDlgItem(IDC_COMBO_SCRATE)))->InsertString(0, Int2CSting(rates[i]));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_RCDATA)))->InsertString(0, Int2CSting(rates[i]));
    }
    /*0 - 15*/
    for (int i = 15; i >= 0; i--)
    {
        ((CComboBox *)(GetDlgItem(IDC_COMBO_SSDATA)))->InsertString(0, Int2CSting(i));
    }
    /*Binary 00 - 11*/
    for (int i = 3; i >= 0; i--)
    {
        ((CComboBox *)(GetDlgItem(IDC_COMBO_SADATA)))->InsertString(0, Int2CSting(i));
    }

    ::GetPrivateProfileString(_T("FDM"), _T("RC"), _T("0"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CComboBox *)(GetDlgItem(IDC_COMBO_RCDATA)))->SetCurSel(CString2Int(strTemp, 0));

    ::GetPrivateProfileString(_T("FDM"), _T("SS"), _T("0"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CComboBox *)(GetDlgItem(IDC_COMBO_SSDATA)))->SetCurSel(CString2Int(strTemp, 0));

    ::GetPrivateProfileString(_T("FDM"), _T("SA"), _T("0"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CComboBox *)(GetDlgItem(IDC_COMBO_SADATA)))->SetCurSel(CString2Int(strTemp, 0));
    ::GetPrivateProfileString(_T("FDM"), _T("RC"), _T("0"), strTemp.GetBuffer(16), 16, file);

#pragma endregion

    strTemp = _T("000");

    ((CEdit*)(GetDlgItem(IDC_EDIT1)))->SetLimitText(3);
    ((CEdit*)(GetDlgItem(IDC_EDIT1)))->SetWindowTextW(strTemp);

    strTemp = _T("0");
    ((CEdit*)(GetDlgItem(IDC_EDIT2)))->SetLimitText(3);
    ((CEdit*)(GetDlgItem(IDC_EDIT2)))->SetWindowTextW(strTemp);

    strTemp = _T("01");
    ((CEdit*)(GetDlgItem(IDC_EDIT3)))->SetLimitText(2);
    ((CEdit*)(GetDlgItem(IDC_EDIT3)))->SetWindowTextW(strTemp);

    strTemp = _T("0");
    ((CEdit*)(GetDlgItem(IDC_EDIT4)))->SetLimitText(8);
    ((CEdit*)(GetDlgItem(IDC_EDIT4)))->SetWindowTextW(strTemp);

    strTemp = _T("0");
    ((CEdit*)(GetDlgItem(IDC_EDIT5)))->SetLimitText(8);
    ((CEdit*)(GetDlgItem(IDC_EDIT5)))->SetWindowTextW(strTemp);

    strTemp = _T("0");
    ((CEdit*)(GetDlgItem(IDC_EDIT6)))->SetLimitText(24);
    ((CEdit*)(GetDlgItem(IDC_EDIT6)))->SetWindowTextW(strTemp);

    strTemp = _T("0");
    ((CEdit*)(GetDlgItem(IDC_EDIT7)))->SetLimitText(1);
    ((CEdit*)(GetDlgItem(IDC_EDIT7)))->SetWindowTextW(strTemp);

    ((CEdit*)(GetDlgItem(IDC_EDIT9)))->SetLimitText(2);
    ((CEdit*)(GetDlgItem(IDC_EDIT9)))->SetWindowTextW(strTemp);

    strTemp = _T("1");
    ((CEdit*)(GetDlgItem(IDC_EDIT10)))->SetLimitText(1);
    ((CEdit*)(GetDlgItem(IDC_EDIT10)))->SetWindowTextW(strTemp);

    strTemp = _T("00");
    ((CEdit*)(GetDlgItem(IDC_EDIT11)))->SetLimitText(2);
    ((CEdit*)(GetDlgItem(IDC_EDIT11)))->SetWindowTextW(strTemp);

    strTemp = _T("00");
    ((CEdit*)(GetDlgItem(IDC_EDIT12)))->SetLimitText(2);
    ((CEdit*)(GetDlgItem(IDC_EDIT12)))->SetWindowTextW(strTemp);

    strTemp = _T("0");
    ((CEdit*)(GetDlgItem(IDC_EDIT13)))->SetLimitText(1);
    ((CEdit*)(GetDlgItem(IDC_EDIT13)))->SetWindowTextW(strTemp);

    strTemp = _T("3");
    ((CEdit*)(GetDlgItem(IDC_EDIT14)))->SetLimitText(4);
    ((CEdit*)(GetDlgItem(IDC_EDIT14)))->SetWindowTextW(strTemp);

    strTemp = _T("1");
    ((CEdit*)(GetDlgItem(IDC_EDIT15)))->SetLimitText(3);
    ((CEdit*)(GetDlgItem(IDC_EDIT15)))->SetWindowTextW(_T("1"));

    return TRUE;
}

// 盘存标签按钮
void CDlgFDM::OnBnClickedInvtoryOrStop()
{
    CButton *pbutton = (CButton *)GetDlgItem(IDC_BUTTON_INVTORY);
    CString strButtonText;
    pbutton->GetWindowText(strButtonText);
    if (strButtonText == _T("开始存盘"))
    {
        UpdateData();
        CWinThread *mythread;
        mythread = AfxBeginThread(CDlgFDM::InventoryTagThread, this);
        if (mythread == NULL)
            insertString(_T("创建盘存线程错误!"));
        Sleep(200);
        pbutton->SetWindowText(_T("结束存盘"));
    }
    else
    {
        invFlag = false;
        Sleep(500);
        pbutton->SetWindowText(_T("开始存盘"));
    }
}

// 读取按钮
void CDlgFDM::OnBnClickedRead()
{
    CString m_epc, str, strTemp;
    CString file(_T(".\\config.ini"));
    INT8U itemCount = m_mainListCtrl.GetItemCount();
    INT16U ret = 0;
    for (INT8U i = 0; i < itemCount; ++i)
    {
        if (m_mainListCtrl.GetItemState(i, LVIS_SELECTED) == LVIS_SELECTED)
            m_epc = m_mainListCtrl.GetItemText(i, 2);
    }
    EPC mEpc;
    INT8U mepc[64] = {0};
    mEpc.epc = mepc;
    mEpc.epcLen = m_epc.GetLength() / 2;
    strToINT8U(m_epc, mEpc.epc);
    UpdateData(true);
    /**
    read_tag_6c read6cconfig;

    ((CEdit *)(GetDlgItem(IDC_EDIT1)))->GetWindowTextW(str);
    read6cconfig.select_6c._6c_target = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT2)))->GetWindowTextW(str);
    read6cconfig.select_6c._6c_action = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT3)))->GetWindowTextW(str);
    read6cconfig.select_6c._6c_membank = CStringBinToDecimal(str);

    read6cconfig.select_6c._6c_ebv = 0x20;
    read6cconfig.select_6c._6c_length = mEpc.epcLen * 8;
    read6cconfig.select_6c._6c_maskval = mEpc.epc;

    ((CEdit *)(GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
    read6cconfig.select_6c._6c_truncate = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
    read6cconfig.query_6c._6c_dr = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
    read6cconfig.query_6c._6c_m = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
    read6cconfig.query_6c._6c_trext = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT11)))->GetWindowTextW(str);
    read6cconfig.query_6c._6c_sel = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT12)))->GetWindowTextW(str);
    read6cconfig.query_6c._6c_session = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT13)))->GetWindowTextW(str);
    read6cconfig.query_6c._6c_target = CStringBinToDecimal(str);

    read6cconfig.query_6c._6c_q = 1;

    INT8U readData[128] = {0};

    read6cconfig.read_6c._6c_membank = ((CComboBox *)(GetDlgItem(IDC_COMBO_OUTPUT)))->GetCurSel();
    read6cconfig.read_6c._6c_ptr_ebv = ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->GetCurSel(); // 偏移地址为0
    read6cconfig.read_6c._6c_wordcount = ((CComboBox *)(GetDlgItem(IDC_COMBO_ANTE)))->GetCurSel() + 1;
    read6cconfig.read_6c._6c_read_dataptr = readData;

    ::GetPrivateProfileString(_T("AccessData"), _T("AccessPassword"), _T("00000000"), str.GetBuffer(16), 16, file);
    strTemp = str;
    str.ReleaseBuffer();
    read6cconfig.access_6c._6c_password = CStringHexToDecimal(strTemp);

    ((CEdit *)(GetDlgItem(IDC_EDIT22)))->GetWindowTextW(str);
    read6cconfig.access_6c._6c_password = CStringHexToDecimal(str);

    ret = ReadTag_6C(&read6cconfig, &mEpc);
    if (ret)
    {
        str.Format(_T("(错误代码:%d) 读取命令ReadTag执行失败!"), ret);
        insertString(str);
        return;
    }
    str = _T("");
    for (INT8U i = 0; i < read6cconfig.read_6c._6c_wordcount * 2; ++i)
    {
        strTemp.Format(_T("%02X"), read6cconfig.read_6c._6c_read_dataptr[i]);
        str += strTemp;
    }
    insertString(_T("读取命令ReadTag 执行成功!"));
    str = _T("读取到的数据为：") + str;
    insertString(str);
    UpdateData(true);
    /**/
}

// 写入按钮
void CDlgFDM::OnBnClickedWrite()
{
    CString m_epc, str, strTemp;
    INT8U itemCount = m_mainListCtrl.GetItemCount();
    INT16U ret = 0;
    for (INT8U i = 0; i < itemCount; ++i)
    {
        if (m_mainListCtrl.GetItemState(i, LVIS_SELECTED) == LVIS_SELECTED)
            m_epc = m_mainListCtrl.GetItemText(i, 2);
    }
    EPC mEpc;
    INT8U mepc[64] = {0};
    mEpc.epc = mepc;
    mEpc.epcLen = m_epc.GetLength() / 2;
    strToINT8U(m_epc, mEpc.epc);
    UpdateData(true);

    write_tag_6c write6cconfig;
    block_write_tag_6c blockwrite6cconfig;
    CString file(_T(".\\config.ini"));

    ((CEdit *)(GetDlgItem(IDC_EDIT1)))->GetWindowTextW(str);
    write6cconfig.select_6c._6c_target = CStringBinToDecimal(str);
    blockwrite6cconfig.select_6c._6c_target = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT2)))->GetWindowTextW(str);
    write6cconfig.select_6c._6c_action = CStringBinToDecimal(str);
    blockwrite6cconfig.select_6c._6c_action = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT3)))->GetWindowTextW(str);
    write6cconfig.select_6c._6c_membank = CStringBinToDecimal(str);
    blockwrite6cconfig.select_6c._6c_membank = CStringBinToDecimal(str);

    write6cconfig.select_6c._6c_ebv = 0x20;
    write6cconfig.select_6c._6c_length = mEpc.epcLen * 8;
    write6cconfig.select_6c._6c_maskval = mEpc.epc;

    blockwrite6cconfig.select_6c._6c_ebv = 0x20;
    blockwrite6cconfig.select_6c._6c_length = mEpc.epcLen * 8;
    blockwrite6cconfig.select_6c._6c_maskval = mEpc.epc;

    ((CEdit *)(GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
    write6cconfig.select_6c._6c_truncate = CStringBinToDecimal(str);
    blockwrite6cconfig.select_6c._6c_truncate = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
    write6cconfig.query_6c._6c_dr = CStringBinToDecimal(str);
    blockwrite6cconfig.query_6c._6c_dr = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
    write6cconfig.query_6c._6c_m = CStringBinToDecimal(str);
    blockwrite6cconfig.query_6c._6c_m = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
    write6cconfig.query_6c._6c_trext = CStringBinToDecimal(str);
    blockwrite6cconfig.query_6c._6c_trext = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT11)))->GetWindowTextW(str);
    write6cconfig.query_6c._6c_sel = CStringBinToDecimal(str);
    blockwrite6cconfig.query_6c._6c_sel = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT12)))->GetWindowTextW(str);
    write6cconfig.query_6c._6c_session = CStringBinToDecimal(str);
    blockwrite6cconfig.query_6c._6c_session = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT13)))->GetWindowTextW(str);
    write6cconfig.query_6c._6c_target = CStringBinToDecimal(str);
    blockwrite6cconfig.query_6c._6c_target = CStringBinToDecimal(str);

    write6cconfig.query_6c._6c_q = 1;
    blockwrite6cconfig.query_6c._6c_q = 1;

    ::GetPrivateProfileString(_T("AccessData"), _T("AccessPassword"), _T("00000000"), str.GetBuffer(16), 16, file);
    strTemp = str;
    str.ReleaseBuffer();
    write6cconfig.access_6c._6c_password = CStringHexToDecimal(strTemp);
    blockwrite6cconfig.access_6c._6c_password = CStringHexToDecimal(strTemp);

    ((CEdit *)(GetDlgItem(IDC_EDIT22)))->GetWindowTextW(str);
    write6cconfig.access_6c._6c_password = CStringHexToDecimal(str);
    blockwrite6cconfig.access_6c._6c_password = CStringHexToDecimal(str);

    write6cconfig.write_6c._6c_membank = ((CComboBox *)(GetDlgItem(IDC_COMBO_OUTPUT)))->GetCurSel();
    blockwrite6cconfig.blockwrite_6c._6c_membank = ((CComboBox *)(GetDlgItem(IDC_COMBO_OUTPUT)))->GetCurSel();

    write6cconfig.write_6c._6c_ptr_ebv = ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->GetCurSel();
    blockwrite6cconfig.blockwrite_6c._6c_wordptr_ebv = ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->GetCurSel();

    // 要写入的字数
    blockwrite6cconfig.blockwrite_6c._6c_wordcount = ((CComboBox *)(GetDlgItem(IDC_COMBO_ANTE)))->GetCurSel() + 1;

    if (blockwrite6cconfig.blockwrite_6c._6c_wordcount == 1)
    {
        // 单字写入
        write6cconfig.write_6c._6c_write_data = CStringHexToDecimal(m_writeData);
        ret = WriteTag_6C(&write6cconfig, &mEpc);
    }
    else
    {
        // 多字写入
        INT8U writeData[128] = {0};
        //((CEdit *)(GetDlgItem(IDC_EDIT21)))->GetWindowTextW(str);
        strToINT8U(m_writeData, writeData);
        blockwrite6cconfig.blockwrite_6c._6c_data = writeData;
        ret = BlockWriteTag_6C(&blockwrite6cconfig, &mEpc);
    }

    if (ret) // ret!=50
    {
        str.Format(_T("(错误代码:%d) 写入命令WriteTag_6C 执行失败!"), ret);
        insertString(str);
        return;
    }

    insertString(_T("写入命令WriteTag_6C 执行成功!"));

    /**/
}

// 初始化读写器按钮
void CDlgFDM::OnBnClickedInit()
{
    CInitReader dlg(enDevFDM);
    if (dlg.DoModal() == IDOK)
    {
        /**
                switch (dlg.m_rxrate)
                {
                case 0:
                case 1:
                    ((CEdit *)(GetDlgItem(IDC_EDIT8)))->SetWindowTextW(_T("0"));
                    break;
                case 2:
                    ((CEdit *)(GetDlgItem(IDC_EDIT8)))->SetWindowTextW(_T("1"));
                    break;
                default:
                    break;
                }
                switch (dlg.m_mvalue)
                {
                case 0:
                    ((CEdit *)(GetDlgItem(IDC_EDIT9)))->SetWindowTextW(_T("00"));
                    break;
                case 1:
                    ((CEdit *)(GetDlgItem(IDC_EDIT9)))->SetWindowTextW(_T("01"));
                    break;
                case 2:
                    ((CEdit *)(GetDlgItem(IDC_EDIT9)))->SetWindowTextW(_T("10"));
                    break;
                case 3:
                    ((CEdit *)(GetDlgItem(IDC_EDIT9)))->SetWindowTextW(_T("11"));
                    break;
                default:
                    break;
                }
        /**/
    }
}

// 退出按钮
void CDlgFDM::OnBnClickedOk()
{
    UpdateData(true);
    CString file(_T(".\\config.ini")), str;
    /*
        // Read
        ((CComboBox *)(GetDlgItem(IDC_COMBO_OUTPUT)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("ReadData"), _T("Membank"), str, file);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("ReadData"), _T("WordPtr"), str, file);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_ANTE)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("ReadData"), _T("WordCount"), str, file);

        // Write
        ((CComboBox *)(GetDlgItem(IDC_COMBO_OUTPUT)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("WriteData"), _T("Membank"), str, file);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("WriteData"), _T("WordPtr"), str, file);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_ANTE)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("WriteData"), _T("WordCount"), str, file);
        ((CEdit *)(GetDlgItem(IDC_EDIT21)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("WriteData"), _T("Data"), str, file);

        // 盘存次数
        ((CEdit *)(GetDlgItem(IDC_EDIT15)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("Inventory"), _T("InventoryCount"), str, file);

        // BlockErase
        ((CComboBox *)(GetDlgItem(IDC_COMBO_OUTPUT)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("EraseData"), _T("Membank"), str, file);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("EraseData"), _T("WordPtr"), str, file);
        ((CComboBox *)(GetDlgItem(IDC_COMBO_ANTE)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("EraseData"), _T("WordCount"), str, file);

        // BlockPermalock
        ((CComboBox *)(GetDlgItem(IDC_READLOCK)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("PermalockData"), _T("ReadLock"), str, file);
        ((CComboBox *)(GetDlgItem(IDC_PERMAMEM)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("PermalockData"), _T("Membank"), str, file);
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("PermalockData"), _T("BlockPtr"), str, file);
        ((CEdit *)(GetDlgItem(IDC_PERMARANGE)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("PermalockData"), _T("BlockRange"), str, file);
        ((CEdit *)(GetDlgItem(IDC_PERMAMASK)))->GetWindowTextW(str);
        ::WritePrivateProfileString(_T("PermalockData"), _T("Mask"), str, file);
    */
    CDialogEx::OnOK();
}

// 清空返回信息列表
void CDlgFDM::OnBnClickedClearInfo()
{
    m_mainList.ResetContent();
}

void CDlgFDM::OnBnClickedClearList()
{
    if (m_mainListCtrl.GetItemCount() != 0)
    {
        m_mainListCtrl.DeleteAllItems();
        DLGFDM::mMap.clear();
    }

    UpdateComboNum(IDC_BUTTON_SCTAG, 0);
    UpdateComboNum(IDC_BUTTON_PRTAG, 0);
}

/**
// 更新read/write/erase的wordptr
void CDlgFDM::OnCbnSelchangeCombo3()
{
    ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->ResetContent();
    int m = ((CComboBox *)(GetDlgItem(IDC_COMBO_OUTPUT)))->GetCurSel();
    // RESERVED;UII;TID;USER;
    switch (m)
    {
    case 0:
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("0"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("1"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("2"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("3"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->SetCurSel(0);
        break;
    case 1:
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("0"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("1"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("2"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("3"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("4"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("5"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("6"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("7"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->SetCurSel(0);
        break;
    case 2:
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("0"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("1"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->SetCurSel(0);
        break;
    case 3:
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("0"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("1"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("2"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("3"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("4"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("5"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("6"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->AddString(_T("7"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO_FRQ)))->SetCurSel(0);
        break;
    default:
        break;
    }
}

// 更新blockpermalock的blockptr
void CDlgFDM::OnCbnSelchangePermamem()
{
    ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->ResetContent();
    int m = ((CComboBox *)(GetDlgItem(IDC_PERMAMEM)))->GetCurSel();
    // RESERVED;UII;TID;USER;
    switch (m)
    {
    case 0:
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("0"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("1"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("2"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("3"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->SetCurSel(0);
        break;
    case 1:
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("0"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("1"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("2"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("3"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("4"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("5"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("6"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("7"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->SetCurSel(0);
        break;
    case 2:
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("0"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("1"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->SetCurSel(0);
        break;
    case 3:
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("0"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("1"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("2"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("3"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("4"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("5"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("6"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->AddString(_T("7"));
        ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->SetCurSel(0);
        break;
    default:
        break;
    }
}

void CDlgFDM::OnSelchangeCombo5()
{
    int wordcount = ((CComboBox *)(GetDlgItem(IDC_COMBO_ANTE)))->GetCurSel() + 1;
    ((CEdit *)(GetDlgItem(IDC_EDIT21)))->SetLimitText(wordcount * 4);
}
/**/

void CDlgFDM::UpdateCtrlList()
{
    int row = 0;
    for (std::map<CString, Epcdata>::iterator it = DLGFDM::mMap.begin();
         it != DLGFDM::mMap.end(); ++it)
    {
        if (it->second.bShow == true)
        {
            ((CListCtrl *)GetDlgItem(IDC_LIST1))->SetItemText(row, 3, it->second.bCFG ? _T("是") : _T(""));
            ((CListCtrl *)GetDlgItem(IDC_LIST1))->SetItemText(row, 4, it->second.bSleep ? _T("是") : _T(""));
        }
    }
    ((CListCtrl *)GetDlgItem(IDC_LIST1))->Invalidate();
}

void CDlgFDM::OnBnClickedButtonSCTag()
{
    int tagnum = ((CComboBox *)GetDlgItem(IDC_COMBO_SCNUM))->GetCurSel() + 1;
    DlgEditTag dlg(tagnum, &DLGFDM::mMap, this);
    if (dlg.DoModal() == IDOK)
    {
        mStrSCTaginfo = dlg.GetTagInfos();
    }
}

void CDlgFDM::OnBnClickedButtonPRTag()
{
    int tagnum = ((CComboBox *)GetDlgItem(IDC_COMBO_PRNUM))->GetCurSel() + 1;
    DlgEditTag dlg(tagnum, &DLGFDM::mMap, this);
    dlg.SetShowBitinfo(false);
    if (dlg.DoModal() == IDOK)
    {
        mStrPRTaginfo = dlg.GetTagInfos();
    }
}

void CDlgFDM::OnBnClicked_Config()
{
    /*
    INT8U _FDM_SC_V;
    INT8U _FDM_SC_N;
    INT8U _FDM_SC_info[8*2]; // (8bit 标签有效数据 + 3 bit 有效位, 最小数据单位是 8bit, 所以是 16bit, 2个int8u )*n MAX n ->8
    INT16U _FDM_SC_CRC16;
    */

    INT8U sccmd[20]; // 1+1+16+2
    int len = 2;
    sccmd[0] = ((CComboBox *)GetDlgItem(IDC_COMBO_SCRATE))->GetCurSel();
    sccmd[1] = ((CComboBox *)GetDlgItem(IDC_COMBO_SCNUM))->GetCurSel();		 //+1
    {
        INT8U info[16];
        int infolen = strToINT8U(mStrSCTaginfo, info);
        for (int i = 0; i < infolen; ++i)
        {
            sccmd[2 + i] = info[i];
        }
        len += infolen;
    }

   /* {
        U16_U8 crcdata;
        crcdata.u16 = CalculateCRC16(sccmd, len);
        for (int i = 0; i < 2; ++i)
        {
            sccmd[len + i] = crcdata.u8[i];
        }
        len += 2;
    }*/

    INT8U recvBuff[1024];
    if (configure_F_FDM(sccmd, len, recvBuff) == RFID_NO_ERROR)
    {
        INT8U dataLen = (recvBuff[0]);
        int len = dataLen - 2;

        CString strTemp,strEPC;
        for (INT8U i = 0; i < dataLen - 2; ++i)
        {
           strTemp.Format(_T("%02X"), recvBuff[1 + i]);
           strEPC += strTemp;
        }

        if (DLGFDM::mMap.find(strEPC) != DLGFDM::mMap.end())
        {
            DLGFDM::mMap[strEPC].bCFG = true;
			UpdateCtrlList();
			insertString(_T("信道分配命令 执行成功!"));
        }
		else 
		{
			UpdateCtrlList();
			insertString(_T("信道分配命令 执行失败!"));
		}
        
    }
}

void CDlgFDM::OnBnClicked_Sleep()
{
    /*
    INT8U _FDM_SC_N;
    INT8U _FDM_SC_info[8*1]; // (8bit 标签有效数据 , 最小数据单位是 8bit, 所以是 8 bit, 1 个int8u )*n MAX n ->8
    INT16U _FDM_SC_CRC16;
    */
    INT8U prcmd[12]; // 1+1+8+2
    int len = 2;
    prcmd[0] = ((CComboBox *)GetDlgItem(IDC_COMBO_PRNUM))->GetCurSel();
    {
        INT8U info[16];
        int infolen = strToINT8U(mStrPRTaginfo, info);
        for (int i = 0; i < infolen; ++i)
        {
            prcmd[1 + i] = info[i];
        }
        len += infolen;
    }

   /* {
        U16_U8 crcdata;
        crcdata.u16 = CalculateCRC16(prcmd, len);
        for (int i = 0; i < 2; ++i)
        {
            prcmd[len + i] = crcdata.u8[i];
        }
        len += 2;
    }*/

    EPC epc;
    if (configure_S_FDM(prcmd, len, &epc) == RFID_NO_ERROR)
    {
        UpdateCtrlList();
		insertString(_T("标签休眠命令 执行成功!"));
    }
}

void CDlgFDM::OnBnClickedExpand()
{
    CString str;
    GetDlgItemText(IDC_EXPAND, str);
    if (str == "实验功能↓")
        SetDlgItemText(IDC_EXPAND, _T("实验功能↑"));
    else
        SetDlgItemText(IDC_EXPAND, _T("实验功能↓"));

    if (str == "实验功能↑")
        // 显示“简化版”对话框
        SetWindowPos(NULL, 0, 0, rectSmall.Width(), rectSmall.Height(), SWP_NOMOVE | SWP_NOZORDER);
    else
        // 显示“完整版”对话框
        SetWindowPos(NULL, 0, 0, rectLarge.Width(), rectLarge.Height(), SWP_NOMOVE | SWP_NOZORDER);
}

void CDlgFDM::OnCbnSelchangeComboScrate()
{
    int maxTags = maxTagnum(
        ((CComboBox *)GetDlgItem(IDC_COMBO_SCNUM))->GetCurSel());

    int count = min(DLGFDM::mMap.size(), maxTagnum(
                                             ((CComboBox *)GetDlgItem(IDC_COMBO_SCNUM))->GetCurSel()));

    if (count < DLGFDM::mMap.size())
    {
        UpdateComboNum(IDC_COMBO_SCNUM, count);
    }
}

void CDlgFDM::OnCbnSelchangeComboPrnum()
{
    int count = min(DLGFDM::mMap.size(), maxTagnum(
                                             ((CComboBox *)GetDlgItem(IDC_COMBO_PRNUM))->GetCurSel()));
    if (count < DLGFDM::mMap.size())
    {
        UpdateComboNum(IDC_COMBO_PRNUM, count);
    }
}

void CDlgFDM::OnBnClickedBlockerase()
{
    CString m_epc, str, strTemp;
    INT8U itemCount = m_mainListCtrl.GetItemCount();
    INT16U ret = 0;
    for (INT8U i = 0; i < itemCount; ++i)
    {
        if (m_mainListCtrl.GetItemState(i, LVIS_SELECTED) == LVIS_SELECTED)
            m_epc = m_mainListCtrl.GetItemText(i, 2);
    }
    EPC mEpc;
    INT8U mepc[64] = {0};
    mEpc.epc = mepc;
    mEpc.epcLen = m_epc.GetLength() / 2;
    strToINT8U(m_epc, mEpc.epc);
    UpdateData(true);
    block_erase_tag_6c blockerase6cconfig;

    ((CEdit *)(GetDlgItem(IDC_EDIT1)))->GetWindowTextW(str);
    blockerase6cconfig.select_6c._6c_target = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT2)))->GetWindowTextW(str);
    blockerase6cconfig.select_6c._6c_action = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT3)))->GetWindowTextW(str);
    blockerase6cconfig.select_6c._6c_membank = CStringBinToDecimal(str);

    blockerase6cconfig.select_6c._6c_ebv = 0x20;
    blockerase6cconfig.select_6c._6c_length = mEpc.epcLen * 8;
    blockerase6cconfig.select_6c._6c_maskval = mEpc.epc;

    ((CEdit *)(GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
    blockerase6cconfig.select_6c._6c_truncate = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
    blockerase6cconfig.query_6c._6c_dr = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
    blockerase6cconfig.query_6c._6c_m = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
    blockerase6cconfig.query_6c._6c_trext = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT11)))->GetWindowTextW(str);
    blockerase6cconfig.query_6c._6c_sel = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT12)))->GetWindowTextW(str);
    blockerase6cconfig.query_6c._6c_session = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT13)))->GetWindowTextW(str);
    blockerase6cconfig.query_6c._6c_target = CStringBinToDecimal(str);

    blockerase6cconfig.query_6c._6c_q = 1;

    blockerase6cconfig.access_6c._6c_password = 0; // CStringHexToDecimal(str);

    blockerase6cconfig.blockerase_6c._6c_membank = ((CComboBox *)(GetDlgItem(IDC_COMBO_MENB)))->GetCurSel();

    blockerase6cconfig.blockerase_6c._6c_wordptr_ebv = ((CComboBox *)(GetDlgItem(IDC_COMBO_WORDPTR)))->GetCurSel();

    blockerase6cconfig.blockerase_6c._6c_wordcount = ((CComboBox *)(GetDlgItem(IDC_COMBO_WORDCOUNT)))->GetCurSel() + 1;

    ret = BlockEraseTag_6C(&blockerase6cconfig, &mEpc);

    if (ret) // ret!=50
    {
        str.Format(_T("(错误代码:%d) 块擦除命令BlockEraseTag_FDM 执行失败!"), ret);
        insertString(str);
        return;
    }

    insertString(_T("块擦除命令BlockEraseTag_FDM 执行成功!"));
}
