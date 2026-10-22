// Dlg6C.cpp : implementation file
//

#include "stdafx.h"
#include <set>

#include "commonfunctions.h"
#include "InitReader.h"
#include "Dlg6C.h"

using namespace std;

bool CDlg6C::invFlag = true;

namespace DLG6C
{
    /*
    0XFF 0x01 0x02 0x31 0X11 0X00 0XDA
    */
    std::map<CString, int> m_map;
    // 提取并转换EPC格式
    INT32S restoreEPC(const INT8U *pBuffer, InventoryInfo *pt)
    {
        INT8U epcLen = pBuffer[0];
        CString str, strTemp;
        for (INT8U i = 0; i < epcLen+1; ++i)
        {
            strTemp.Format(_T("%02X"), pBuffer[i]);
            // X 表示以十六进制形式输出
            // 02 表示不足两位，前面补0输出；超过两位，不影响
            str += strTemp;
        }
        m_map[str] += 1;

        return 0;
    }
};

// 盘存标签线程
UINT CDlg6C::InventoryTagThread(LPVOID pParam)
{
    CDlg6C *UhfDlg = (CDlg6C *)pParam;
    CString str;
    int queryCount = 0;

    INT16U ret = 0;
    invFlag = true;
    inventory_6c invconfig;

    ((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT1)))->GetWindowTextW(str);
    invconfig.select_6c._6c_target = CStringBinToDecimal(str);

    ((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT2)))->GetWindowTextW(str);
    invconfig.select_6c._6c_action = CStringBinToDecimal(str);

    ((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT3)))->GetWindowTextW(str);
    invconfig.select_6c._6c_membank = CStringBinToDecimal(str);

    ((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT4)))->GetWindowTextW(str);
    invconfig.select_6c._6c_ebv = CStringHexToDecimal(str);

    ((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT5)))->GetWindowTextW(str);
    invconfig.select_6c._6c_length = CStringHexToDecimal(str);

    INT8U maskBuffer[64] = {0};
    ((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT6)))->GetWindowTextW(str);
    strToINT8U(str, maskBuffer);
    invconfig.select_6c._6c_maskval = maskBuffer;

    ((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
    invconfig.select_6c._6c_truncate = CStringBinToDecimal(str);

    ((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
    invconfig.query_6c._6c_dr = CStringBinToDecimal(str);

    ((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
    invconfig.query_6c._6c_m = CStringBinToDecimal(str);

    ((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
    invconfig.query_6c._6c_trext = CStringBinToDecimal(str);

    ((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT11)))->GetWindowTextW(str);
    invconfig.query_6c._6c_sel = CStringBinToDecimal(str);

    ((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT12)))->GetWindowTextW(str);
    invconfig.query_6c._6c_session = CStringBinToDecimal(str);

    ((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT13)))->GetWindowTextW(str);
    invconfig.query_6c._6c_target = CStringBinToDecimal(str);

    ((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT14)))->GetWindowTextW(str);
    invconfig.query_6c._6c_q = CStringHexToDecimal(str);

    if (UhfDlg->m_mainListCtrl.GetItemCount() != 0) // 行数
        UhfDlg->m_mainListCtrl.DeleteAllItems();
    DLG6C::m_map.clear();
    {
        std::set<CString> showEPC;
		showEPC.clear();
        while (invFlag)
        {
			Sleep(500);

            PUserCallback pInventoryCallback = DLG6C::restoreEPC;

            ret = InventoryTag_6C(&invconfig, NULL, DLG6C::restoreEPC);

            if (ret)
            {
                str.Format(_T("(错误代码:%d) 盘存命令InventoryTag_6C 执行失败!"), ret);
                UhfDlg->insertString(str);
                continue;
            }

            {	  

                int total_num = 0;
                map<CString, int>::iterator it = DLG6C::m_map.begin();
				CString  strTemp;
				for (map<CString, int>::iterator it = DLG6C::m_map.begin(); it != DLG6C::m_map.end(); ++it)
				{
					int len = (CStringHexToDecimal(it->first.Mid(2, 2)));//.Left(2)));		  //单位：uint8
					if (len > 2)
					{
						int row = UhfDlg->m_mainListCtrl.GetItemCount(); // 获取IDC_LIST1指针后指向GetItemCount()
						strTemp.Format(_T("%4d"), row + 1);
						INT8U tempEPCLen = (len - 2) * 2; //(len - 4) * 2;		//单位：uint8
						CString strepc = it->first.Mid(6, tempEPCLen);

						if (showEPC.find(strepc) != showEPC.end())
						{
							continue;
						}
						showEPC.insert(strepc);

						UhfDlg->m_mainListCtrl.InsertItem(row, strTemp);               // 插入行
						UhfDlg->m_mainListCtrl.SetItemText(row, 1, it->first.Mid(2, 4)); // PC
						UhfDlg->m_mainListCtrl.SetItemText(row, 2, strepc); // EPC
						UhfDlg->m_mainListCtrl.SetItemText(row, 3, it->first.Right(4));           // CRC
						total_num += it->second;
						UhfDlg->m_mainListCtrl.EnsureVisible(row, true);
					}
				}
            }
        }
    }
    int count = DLG6C::m_map.size();

	if (count == 0)
	{
		// str.Format(_T("(错误代码:%d) InventoryTag_6C 执行失败!"), ret);
		// UhfDlg->insertString(str);
		return 1;
	}
   
    UhfDlg->insertString(_T("盘存命令InventoryTag_6C 执行完成!"));
    str.Format(_T("一共盘存到 %d 张标签。"), count);
    // str.Format(_T("%d 次盘存一共盘存到 %d 张标签。"), total_num, count);
    UhfDlg->insertString(str);
    return 0;
}

void CDlg6C::insertString(CString str)
{
    this->m_mainList.SetCurSel(-1); // 取消用户选择的某一行
    this->m_mainList.AddString(str);
    this->m_mainList.SetCaretIndex(this->m_mainList.GetCount() - 1);
    this->m_mainList.UpdateWindow();
}

IMPLEMENT_DYNAMIC(CDlg6C, CDialogEx)

CDlg6C::CDlg6C(CWnd *pParent /*=NULL*/)
    : CDialogEx(CDlg6C::IDD, pParent), m_writeData(_T("")), m_lockPayload(_T("")), m_permalockMask(_T(""))
{
}

CDlg6C::~CDlg6C()
{
}

void CDlg6C::DoDataExchange(CDataExchange *pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_LIST3, m_mainList);
    DDX_Control(pDX, IDC_LIST1, m_mainListCtrl);
    DDX_Text(pDX, IDC_EDIT21, m_writeData);
    DDX_Text(pDX, IDC_EDIT23, m_lockPayload);
    DDX_Text(pDX, IDC_PERMAMASK, m_permalockMask);
}

BEGIN_MESSAGE_MAP(CDlg6C, CDialogEx)
ON_BN_CLICKED(IDC_BUTTON4, &CDlg6C::OnBnClickedButton4)
ON_BN_CLICKED(IDC_BUTTON5, &CDlg6C::OnBnClickedButton5)
ON_BN_CLICKED(IDC_BUTTON6, &CDlg6C::OnBnClickedButton6)
ON_BN_CLICKED(IDC_BUTTON7, &CDlg6C::OnBnClickedButton7)
ON_BN_CLICKED(IDC_BUTTON8, &CDlg6C::OnBnClickedButton8)
ON_BN_CLICKED(IDC_BUTTON9, &CDlg6C::OnBnClickedButton9)
ON_BN_CLICKED(IDC_BUTTON3, &CDlg6C::OnBnClickedButton3)
ON_BN_CLICKED(IDOK, &CDlg6C::OnBnClickedOk)
ON_BN_CLICKED(IDC_CLEARLIST, &CDlg6C::OnBnClickedClearInfo)
ON_CBN_SELCHANGE(IDC_COMBO3, &CDlg6C::OnCbnSelchangeCombo3)
ON_CBN_SELCHANGE(IDC_COMBO5, &CDlg6C::OnSelchangeCombo5)
ON_BN_CLICKED(IDC_BLOCKERASE, &CDlg6C::OnBnClickedBlockerase)
ON_BN_CLICKED(IDC_PERMALOCK, &CDlg6C::OnBnClickedPermalock)
ON_CBN_SELCHANGE(IDC_PERMAMEM, &CDlg6C::OnCbnSelchangePermamem)
ON_BN_CLICKED(IDC_EXPAND, &CDlg6C::OnBnClickedExpand)
END_MESSAGE_MAP()

// CDlg6C message handlers
BOOL CDlg6C::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    m_hIcon1 = AfxGetApp()->LoadIcon(IDI_ICON1);
    SetIcon(m_hIcon1, TRUE);  // 设置大图标
    SetIcon(m_hIcon1, FALSE); // 设置小图标
    SetWindowText(_T("ISO/IEC 18000-6C协议验证实验"));
    // TODO:  Add extra initialization here
    RECT rect;
    ((CListCtrl *)(GetDlgItem(IDC_LIST1)))->SetExtendedStyle(LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);
    ((CListCtrl *)(GetDlgItem(IDC_LIST1)))->GetWindowRect(&rect);
    double wid = (double)(rect.right - rect.left) / 100;
    ((CListCtrl *)(GetDlgItem(IDC_LIST1)))->InsertColumn(0, _T("序号"), LVCFMT_CENTER, wid * 10);
    ((CListCtrl *)(GetDlgItem(IDC_LIST1)))->InsertColumn(1, _T("协议控制位"), LVCFMT_CENTER, wid * 16);
    ((CListCtrl *)(GetDlgItem(IDC_LIST1)))->InsertColumn(2, _T("产品电子编号 (Electronic Product Code)"), LVCFMT_CENTER, wid * 55);
    ((CListCtrl *)(GetDlgItem(IDC_LIST1)))->InsertColumn(3, _T("CRC-16"), LVCFMT_CENTER, wid * 16);

    CRect rectSeparator;

    GetWindowRect(&rectLarge);
    GetDlgItem(IDC_LINE)->GetWindowRect(&rectSeparator);

    rectSmall.left = rectLarge.left;
    rectSmall.top = rectLarge.top;
    rectSmall.right = rectLarge.right;
    rectSmall.bottom = rectSeparator.bottom;
    SetWindowPos(NULL, 0, 0, rectSmall.Width(), rectSmall.Height(), SWP_NOMOVE | SWP_NOZORDER);

    /*****************************************初始化初始化读写器命令参数****************************************/
    int row = 0;
    CString strTemp;
    CString file(_T(".\\config.ini"));

    ::GetPrivateProfileString(_T("SelectData"), _T("Target"), _T("000"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT1)))->SetLimitText(3);
    ((CEdit *)(GetDlgItem(IDC_EDIT1)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("SelectData"), _T("Action"), _T("000"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT2)))->SetLimitText(3);
    ((CEdit *)(GetDlgItem(IDC_EDIT2)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("SelectData"), _T("Membank"), _T("01"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT3)))->SetLimitText(2);
    ((CEdit *)(GetDlgItem(IDC_EDIT3)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("SelectData"), _T("EBV"), _T("0"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT4)))->SetLimitText(8);
    ((CEdit *)(GetDlgItem(IDC_EDIT4)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("SelectData"), _T("Length"), _T("0"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT5)))->SetLimitText(8);
    ((CEdit *)(GetDlgItem(IDC_EDIT5)))->SetWindowTextW(strTemp);

    // Mask
    ::GetPrivateProfileString(_T("SelectData"), _T("Mask"), _T("0000"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT6)))->SetLimitText(24);
    ((CEdit *)(GetDlgItem(IDC_EDIT6)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("SelectData"), _T("Truncate"), _T("0"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT7)))->SetLimitText(1);
    ((CEdit *)(GetDlgItem(IDC_EDIT7)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("QueryData"), _T("DR"), _T("1"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT8)))->SetLimitText(1);
    ((CEdit *)(GetDlgItem(IDC_EDIT8)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("QueryData"), _T("M"), _T("10"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT9)))->SetLimitText(2);
    ((CEdit *)(GetDlgItem(IDC_EDIT9)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("QueryData"), _T("TRext"), _T("1"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT10)))->SetLimitText(1);
    ((CEdit *)(GetDlgItem(IDC_EDIT10)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("QueryData"), _T("Sel"), _T("00"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT11)))->SetLimitText(2);
    ((CEdit *)(GetDlgItem(IDC_EDIT11)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("QueryData"), _T("Session"), _T("00"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT12)))->SetLimitText(2);
    ((CEdit *)(GetDlgItem(IDC_EDIT12)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("QueryData"), _T("Target"), _T("0"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT13)))->SetLimitText(1);
    ((CEdit *)(GetDlgItem(IDC_EDIT13)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("QueryData"), _T("Q"), _T("3"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT14)))->SetLimitText(4);
    ((CEdit *)(GetDlgItem(IDC_EDIT14)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("KillData"), _T("KillPassword"), _T("00000000"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT22)))->SetLimitText(8);
    ((CEdit *)(GetDlgItem(IDC_EDIT22)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("LockData"), _T("Payload"), _T("00000"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT23)))->SetLimitText(5);
    ((CEdit *)(GetDlgItem(IDC_EDIT23)))->SetWindowTextW(strTemp);

    ::GetPrivateProfileString(_T("ReadData"), _T("Membank"), _T("USER"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    row = ((CComboBox *)(GetDlgItem(IDC_COMBO3)))->FindString(0, strTemp);
    ((CComboBox *)(GetDlgItem(IDC_COMBO3)))->SetCurSel(row);

    ::GetPrivateProfileString(_T("ReadData"), _T("WordPtr"), _T("0"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    row = ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->FindString(0, strTemp);
    ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->SetCurSel(row);

    ::GetPrivateProfileString(_T("ReadData"), _T("WordCount"), _T("1"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    row = ((CComboBox *)(GetDlgItem(IDC_COMBO5)))->FindString(0, strTemp);
    ((CComboBox *)(GetDlgItem(IDC_COMBO5)))->SetCurSel(row);

    ::GetPrivateProfileString(_T("WriteData"), _T("Data"), _T("0000"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_EDIT21)))->SetWindowTextW(_T("0000"));

    ::GetPrivateProfileString(_T("PermalockData"), _T("ReadLock"), _T("Lock"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    row = ((CComboBox *)(GetDlgItem(IDC_READLOCK)))->FindString(0, strTemp);
    ((CComboBox *)(GetDlgItem(IDC_READLOCK)))->SetCurSel(row);

    ::GetPrivateProfileString(_T("PermalockData"), _T("Membank"), _T("USER"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    row = ((CComboBox *)(GetDlgItem(IDC_PERMAMEM)))->FindString(0, strTemp);
    ((CComboBox *)(GetDlgItem(IDC_PERMAMEM)))->SetCurSel(row);

    ::GetPrivateProfileString(_T("PermalockData"), _T("BlockPtr"), _T("0"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    row = ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->FindString(0, strTemp);
    ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->SetCurSel(row);

    ::GetPrivateProfileString(_T("PermalockData"), _T("BlockRange"), _T("0"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_PERMARANGE)))->SetWindowTextW(_T("0"));

    ::GetPrivateProfileString(_T("PermalockData"), _T("Mask"), _T("0000"), strTemp.GetBuffer(16), 16, file);
    strTemp.ReleaseBuffer();
    ((CEdit *)(GetDlgItem(IDC_PERMAMASK)))->SetWindowTextW(_T("0000"));

    return TRUE;
    // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}

// 盘存标签按钮
void CDlg6C::OnBnClickedButton4()
{
    UpdateData();
    CWinThread *mythread;
    mythread = AfxBeginThread(InventoryTagThread, this);
    if (mythread == NULL)
        insertString(_T("创建盘存线程错误!"));
    Sleep(200);
}

// 停止盘存按钮
void CDlg6C::OnBnClickedButton5()
{
    invFlag = false;
    return;
}

// 读取按钮
void CDlg6C::OnBnClickedButton6()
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

	if (m_epc.IsEmpty())
	{
		AfxMessageBox(_T("没有选中一个EPC"));
		return;
	}

	//m_epc = _T("2024115B");
    EPC epc;
    INT8U mepc[64] = {0};
	memset(mepc,0,64);
	{
		INT8U tmpepc[64] = { 0 };
		strToINT8U(m_epc, tmpepc);
		int len = m_epc.GetLength() / 2;

		/*for (int i = 0; i < 16 && i < len; ++i)
		{
			mepc[i] = tmpepc[i];
		}*/

		int epclen = 15;
		while ((epclen > -1) && (len > 0))
		{
			mepc[epclen] = tmpepc[len - 1];
			--epclen;
			--len;
		}
	}
    epc.epc = mepc;
	epc.epcLen = 16;

    UpdateData(true);
    read_tag_6c read6cconfig;

    ((CEdit *)(GetDlgItem(IDC_EDIT1)))->GetWindowTextW(str);
    read6cconfig.select_6c._6c_target = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT2)))->GetWindowTextW(str);
    read6cconfig.select_6c._6c_action = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT3)))->GetWindowTextW(str);
    read6cconfig.select_6c._6c_membank = CStringBinToDecimal(str);

    read6cconfig.select_6c._6c_ebv = 0x20;
	read6cconfig.select_6c._6c_length = 0;// epc.epcLen * 8;
    read6cconfig.select_6c._6c_maskval = epc.epc;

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

    //((CEdit *)(GetDlgItem(IDC_EDIT14)))->GetWindowTextW(str);
    read6cconfig.query_6c._6c_q = 1;

    INT8U readData[128] = {0};

    read6cconfig.read_6c._6c_membank = ((CComboBox *)(GetDlgItem(IDC_COMBO3)))->GetCurSel();
    read6cconfig.read_6c._6c_ptr_ebv = ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->GetCurSel(); // 偏移地址为0
    read6cconfig.read_6c._6c_wordcount = ((CComboBox *)(GetDlgItem(IDC_COMBO5)))->GetCurSel() + 1;
    read6cconfig.read_6c._6c_read_dataptr = readData;

    ::GetPrivateProfileString(_T("AccessData"), _T("AccessPassword"), _T("00000000"), str.GetBuffer(16), 16, file);
    strTemp = str;
    str.ReleaseBuffer();
    read6cconfig.access_6c._6c_password = CStringHexToDecimal(strTemp);

    ((CEdit *)(GetDlgItem(IDC_EDIT22)))->GetWindowTextW(str);
    read6cconfig.access_6c._6c_password = CStringHexToDecimal(str);

    ret = ReadTag_6C(&read6cconfig, &epc);
    if (ret)
    {
        str.Format(_T("(错误代码:%d) 读取命令ReadTag_6C 执行失败!"), ret);
        insertString(str);
        return;
    }
    str = _T("");
    for (INT8U i = 0; i < read6cconfig.read_6c._6c_wordcount * 2; ++i)
    {
        strTemp.Format(_T("%02X"), read6cconfig.read_6c._6c_read_dataptr[i]);
        str += strTemp;
    }
    insertString(_T("读取命令ReadTag_6C 执行成功!"));
    str = _T("读取到的数据为：") + str;
    insertString(str);
    UpdateData(true);
}

// 写入按钮
void CDlg6C::OnBnClickedButton7()
{
    CString m_epc, str, strTemp;
    INT8U itemCount = m_mainListCtrl.GetItemCount();
    INT16U ret = 0;
    for (INT8U i = 0; i < itemCount; ++i)
    {
        if (m_mainListCtrl.GetItemState(i, LVIS_SELECTED) == LVIS_SELECTED)
            m_epc = m_mainListCtrl.GetItemText(i, 2);
    }
    if (m_epc.IsEmpty())
    {
        AfxMessageBox(_T("没有选中一个EPC"));
        return;
    }


    EPC mEpc;
    INT8U mepc[64] = {0};
	//
	memset(mepc, 0, 64);
	{
		INT8U tmpepc[64] = { 0 };
		strToINT8U(m_epc, tmpepc);
		int len = m_epc.GetLength() / 2;

		int epclen = 15;
		while ((epclen > -1) && (len > 0))
		{
			mepc[epclen] = tmpepc[len - 1];
			--epclen;
			--len;
		}
	}
	//
    mEpc.epc = mepc;
	mEpc.epcLen = 16;  // m_epc.GetLength() / 2;
    //strToINT8U(m_epc, mEpc.epc);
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
	write6cconfig.select_6c._6c_length = 0; // mEpc.epcLen * 8;
    write6cconfig.select_6c._6c_maskval = mEpc.epc;

    blockwrite6cconfig.select_6c._6c_ebv = 0x20;
	blockwrite6cconfig.select_6c._6c_length = 0; // mEpc.epcLen * 8;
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

    write6cconfig.write_6c._6c_membank = ((CComboBox *)(GetDlgItem(IDC_COMBO3)))->GetCurSel();
    blockwrite6cconfig.blockwrite_6c._6c_membank = ((CComboBox *)(GetDlgItem(IDC_COMBO3)))->GetCurSel();

    write6cconfig.write_6c._6c_ptr_ebv = ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->GetCurSel();
    blockwrite6cconfig.blockwrite_6c._6c_wordptr_ebv = ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->GetCurSel();

    // 要写入的字数
    blockwrite6cconfig.blockwrite_6c._6c_wordcount = ((CComboBox *)(GetDlgItem(IDC_COMBO5)))->GetCurSel() + 1;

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
}

// 锁定按钮
void CDlg6C::OnBnClickedButton9()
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

	if (m_epc.IsEmpty())
	{
		AfxMessageBox(_T("没有选中一个EPC"));
		return;
	}

    EPC mEpc;
    INT8U mepc[64] = {0};

	memset(mepc, 0, 64);
	{
		INT8U tmpepc[64] = { 0 };
		strToINT8U(m_epc, tmpepc);
		int len = m_epc.GetLength() / 2;

		int epclen = 15;
		while ((epclen > -1) && (len > 0))
		{
			mepc[epclen] = tmpepc[len - 1];
			--epclen;
			--len;
		}
	}

    mEpc.epc = mepc;
	mEpc.epcLen = 16; // m_epc.GetLength() / 2;
    //strToINT8U(m_epc, mEpc.epc);
    UpdateData(true);
    lock_tag_6c lock6cconfig;
    ((CEdit *)(GetDlgItem(IDC_EDIT1)))->GetWindowTextW(str);
    lock6cconfig.select_6c._6c_target = CStringBinToDecimal(str);
    ((CEdit *)(GetDlgItem(IDC_EDIT2)))->GetWindowTextW(str);
    lock6cconfig.select_6c._6c_action = CStringBinToDecimal(str);
    ((CEdit *)(GetDlgItem(IDC_EDIT3)))->GetWindowTextW(str);
    lock6cconfig.select_6c._6c_membank = CStringBinToDecimal(str);

    //((CEdit *)(GetDlgItem(IDC_EDIT4)))->GetWindowTextW(str);
    lock6cconfig.select_6c._6c_ebv = 0x20;
	lock6cconfig.select_6c._6c_length = 0; // mEpc.epcLen * 8;
    lock6cconfig.select_6c._6c_maskval = mEpc.epc;

    ((CEdit *)(GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
    lock6cconfig.select_6c._6c_truncate = CStringBinToDecimal(str);
    // 由于总共有5个会话区，因此在读标签的时候默认选定了其中的session1会话区
    ((CEdit *)(GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
    lock6cconfig.query_6c._6c_dr = CStringBinToDecimal(str); // 总共有5个会话标志位，匹配标志位是单独的
    ((CEdit *)(GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
    lock6cconfig.query_6c._6c_m = CStringBinToDecimal(str); // readgbconfig.select_6c.target;
    ((CEdit *)(GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
    lock6cconfig.query_6c._6c_trext = CStringBinToDecimal(str);
    ((CEdit *)(GetDlgItem(IDC_EDIT11)))->GetWindowTextW(str);
    lock6cconfig.query_6c._6c_sel = CStringBinToDecimal(str);
    ((CEdit *)(GetDlgItem(IDC_EDIT12)))->GetWindowTextW(str);
    lock6cconfig.query_6c._6c_session = CStringBinToDecimal(str);
    ((CEdit *)(GetDlgItem(IDC_EDIT13)))->GetWindowTextW(str);
    lock6cconfig.query_6c._6c_target = CStringBinToDecimal(str);
    //((CEdit *)(GetDlgItem(IDC_EDIT14)))->GetWindowTextW(str);
    lock6cconfig.query_6c._6c_q = 1;

    ::GetPrivateProfileString(_T("AccessData"), _T("AccessPassword"), _T("00000000"), str.GetBuffer(16), 16, file);
    strTemp = str;
    str.ReleaseBuffer();
    lock6cconfig.access_6c._6c_password = CStringHexToDecimal(strTemp);

    ((CEdit *)(GetDlgItem(IDC_EDIT22)))->GetWindowTextW(str);
    lock6cconfig.access_6c._6c_password = CStringHexToDecimal(str);

    INT8U temp[3] = {0};
    strToINT8U(m_lockPayload, temp);
    /*lock6cconfig.lock_6c._6c_payload[0] = CStringHexToDecimal(m_lockPayload);*/
    memcpy(lock6cconfig.lock_6c._6c_payload, temp, 3 * sizeof(INT8U));
    ret = LockTag_6C(&lock6cconfig, &mEpc);
    if (ret)
    {
        CString str;
        str.Format(_T("(错误代码:%d) 锁定命令Lock6CTag 执行失败!"), ret);
        insertString(str);
        return;
    }
    insertString(_T("锁定命令Lock6CTag 执行成功!"));
}

// 灭活按钮
void CDlg6C::OnBnClickedButton8()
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

	if (m_epc.IsEmpty())
	{
		AfxMessageBox(_T("没有选中一个EPC"));
		return;
	}

    EPC mEpc;
    INT8U mepc[64] = {0};
	//
	memset(mepc, 0, 64);
	{
		INT8U tmpepc[64] = { 0 };
		strToINT8U(m_epc, tmpepc);
		int len = m_epc.GetLength() / 2;

		int epclen = 15;
		while ((epclen > -1) && (len > 0))
		{
			mepc[epclen] = tmpepc[len - 1];
			--epclen;
			--len;
		}
	}
	//
    mEpc.epc = mepc;
	mEpc.epcLen = 16; // m_epc.GetLength() / 2;
    // strToINT8U(m_epc, mEpc.epc);
    UpdateData(true);
    kill_tag_6c kill6cconfig;
    ((CEdit *)(GetDlgItem(IDC_EDIT1)))->GetWindowTextW(str);
    kill6cconfig.select_6c._6c_target = CStringBinToDecimal(str);
    ((CEdit *)(GetDlgItem(IDC_EDIT2)))->GetWindowTextW(str);
    kill6cconfig.select_6c._6c_action = CStringBinToDecimal(str);
    ((CEdit *)(GetDlgItem(IDC_EDIT3)))->GetWindowTextW(str);
    kill6cconfig.select_6c._6c_membank = CStringBinToDecimal(str);

    //((CEdit *)(GetDlgItem(IDC_EDIT4)))->GetWindowTextW(str);
    kill6cconfig.select_6c._6c_ebv = 0x20;
	kill6cconfig.select_6c._6c_length = 0;// mEpc.epcLen * 8;
    kill6cconfig.select_6c._6c_maskval = mEpc.epc;

    ((CEdit *)(GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
    kill6cconfig.select_6c._6c_truncate = 0x00;
    // 由于总共有5个会话区，因此在读标签的时候默认选定了其中的session1会话区
    ((CEdit *)(GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
    kill6cconfig.query_6c._6c_dr = CStringBinToDecimal(str); // 总共有5个会话标志位，匹配标志位是单独的
    ((CEdit *)(GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
    kill6cconfig.query_6c._6c_m = CStringBinToDecimal(str);
    ((CEdit *)(GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
    kill6cconfig.query_6c._6c_trext = CStringBinToDecimal(str);
    ((CEdit *)(GetDlgItem(IDC_EDIT11)))->GetWindowTextW(str);
    kill6cconfig.query_6c._6c_sel = CStringBinToDecimal(str);
    ((CEdit *)(GetDlgItem(IDC_EDIT12)))->GetWindowTextW(str);
    kill6cconfig.query_6c._6c_session = CStringBinToDecimal(str);
    ((CEdit *)(GetDlgItem(IDC_EDIT13)))->GetWindowTextW(str);
    kill6cconfig.query_6c._6c_target = CStringBinToDecimal(str);
    ((CEdit *)(GetDlgItem(IDC_EDIT14)))->GetWindowTextW(str);
    kill6cconfig.query_6c._6c_q = CStringBinToDecimal(str);

    ::GetPrivateProfileString(_T("KillData"), _T("KillPassword"), _T("0"), str.GetBuffer(16), 16, file);
    strTemp = str;
    str.ReleaseBuffer();
    kill6cconfig.access_6c._6c_password = CStringHexToDecimal(strTemp);

    ((CEdit *)(GetDlgItem(IDC_EDIT22)))->GetWindowTextW(str);
    kill6cconfig.kill_6c._6c_password = CStringHexToDecimal(str);

    ret = KillTag_6C(&kill6cconfig, &mEpc);
    if (ret)
    {
        CString str;
        str.Format(_T("(错误代码:%d) 灭活命令KillTag_6C 执行失败!"), ret);
        insertString(str);
        return;
    }
    insertString(_T("灭活命令KillTag_6C 执行成功!"));
}

// 块擦除
void CDlg6C::OnBnClickedBlockerase()
{
    CString m_epc, str, strTemp;
    INT8U itemCount = m_mainListCtrl.GetItemCount();
    INT16U ret = 0;

    bool bselect = false;
    for (INT8U i = 0; i < itemCount; ++i)
    {
        if (m_mainListCtrl.GetItemState(i, LVIS_SELECTED) == LVIS_SELECTED)
        {
            if (!bselect)
            {
                bselect = true;
            }
            m_epc = m_mainListCtrl.GetItemText(i, 2);
        }
    }

    if (!bselect)
    {
        str.Format(_T("请先选择 EPC !"), ret);
        insertString(str);
        return;
    }

    EPC mEpc;
    INT8U mepc[64] = {0};
	//
	memset(mepc, 0, 64);
	{
		INT8U tmpepc[64] = { 0 };
		strToINT8U(m_epc, tmpepc);
		int len = m_epc.GetLength() / 2;

		int epclen = 15;
		while ((epclen > -1) && (len > 0))
		{
			mepc[epclen] = tmpepc[len - 1];
			--epclen;
			--len;
		}
	}
	//
    mEpc.epc = mepc;
    mEpc.epcLen = 16;   // m_epc.GetLength() / 2;
    //strToINT8U(m_epc, mEpc.epc);
    UpdateData(true);
    block_erase_tag_6c blockerase6cconfig;
    CString file(_T(".\\config.ini"));

    ((CEdit *)(GetDlgItem(IDC_EDIT1)))->GetWindowTextW(str);
    blockerase6cconfig.select_6c._6c_target = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT2)))->GetWindowTextW(str);
    blockerase6cconfig.select_6c._6c_action = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT3)))->GetWindowTextW(str);
    blockerase6cconfig.select_6c._6c_membank = CStringBinToDecimal(str);

    blockerase6cconfig.select_6c._6c_ebv = 0x20;
	blockerase6cconfig.select_6c._6c_length = 0; // mEpc.epcLen * 8;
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

    ::GetPrivateProfileString(_T("AccessData"), _T("AccessPassword"), _T("00000000"), str.GetBuffer(16), 16, file);
    strTemp = str;
    str.ReleaseBuffer();
    blockerase6cconfig.access_6c._6c_password = CStringHexToDecimal(strTemp);

    ((CEdit *)(GetDlgItem(IDC_EDIT22)))->GetWindowTextW(str);
    blockerase6cconfig.access_6c._6c_password = CStringHexToDecimal(str);

    blockerase6cconfig.blockerase_6c._6c_membank = ((CComboBox *)(GetDlgItem(IDC_COMBO3)))->GetCurSel();

    blockerase6cconfig.blockerase_6c._6c_wordptr_ebv = ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->GetCurSel();

    blockerase6cconfig.blockerase_6c._6c_wordcount = ((CComboBox *)(GetDlgItem(IDC_COMBO5)))->GetCurSel() + 1;

    ret = BlockEraseTag_6C(&blockerase6cconfig, &mEpc);

    if (ret) // ret!=50
    {
        str.Format(_T("(错误代码:%d) 块擦除命令BlockEraseTag_6C 执行失败!"), ret);
        insertString(str);
        return;
    }

    insertString(_T("块擦除命令BlockEraseTag_6C 执行成功!"));
}

//	块永久锁定
void CDlg6C::OnBnClickedPermalock()
{
    CString m_epc, str, strTemp;
    INT8U itemCount = m_mainListCtrl.GetItemCount();
    INT16U ret = 0;
    for (INT8U i = 0; i < itemCount; ++i)
    {
        if (m_mainListCtrl.GetItemState(i, LVIS_SELECTED) == LVIS_SELECTED)
            m_epc = m_mainListCtrl.GetItemText(i, 2);
    }

	if (m_epc.IsEmpty())
	{
		AfxMessageBox(_T("没有选中一个EPC"));
		return;
	}

    EPC mEpc;
    INT8U mepc[64] = {0};
	//
	memset(mepc, 0, 64);
	{
		INT8U tmpepc[64] = { 0 };
		strToINT8U(m_epc, tmpepc);
		int len = m_epc.GetLength() / 2;

		int epclen = 15;
		while ((epclen > -1) && (len > 0))
		{
			mepc[epclen] = tmpepc[len - 1];
			--epclen;
			--len;
		}
	}
	//
    mEpc.epc = mepc;
    mEpc.epcLen = 16;   // m_epc.GetLength() / 2;
    // strToINT8U(m_epc, mEpc.epc);
    UpdateData(true);
    block_permalock_tag_6c permalock6cconfig;
    CString file(_T(".\\config.ini"));

    ((CEdit *)(GetDlgItem(IDC_EDIT1)))->GetWindowTextW(str);
    permalock6cconfig.select_6c._6c_target = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT2)))->GetWindowTextW(str);
    permalock6cconfig.select_6c._6c_action = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT3)))->GetWindowTextW(str);
    permalock6cconfig.select_6c._6c_membank = CStringBinToDecimal(str);

    permalock6cconfig.select_6c._6c_ebv = 0x20;
	permalock6cconfig.select_6c._6c_length = 0; // mEpc.epcLen * 8;
    permalock6cconfig.select_6c._6c_maskval = mEpc.epc;

    ((CEdit *)(GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
    permalock6cconfig.select_6c._6c_truncate = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
    permalock6cconfig.query_6c._6c_dr = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
    permalock6cconfig.query_6c._6c_m = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
    permalock6cconfig.query_6c._6c_trext = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT11)))->GetWindowTextW(str);
    permalock6cconfig.query_6c._6c_sel = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT12)))->GetWindowTextW(str);
    permalock6cconfig.query_6c._6c_session = CStringBinToDecimal(str);

    ((CEdit *)(GetDlgItem(IDC_EDIT13)))->GetWindowTextW(str);
    permalock6cconfig.query_6c._6c_target = CStringBinToDecimal(str);

    permalock6cconfig.query_6c._6c_q = 1;

    ::GetPrivateProfileString(_T("AccessData"), _T("AccessPassword"), _T("00000000"), str.GetBuffer(16), 16, file);
    strTemp = str;
    str.ReleaseBuffer();
    permalock6cconfig.access_6c._6c_password = CStringHexToDecimal(strTemp);

    ((CEdit *)(GetDlgItem(IDC_EDIT22)))->GetWindowTextW(str);
    permalock6cconfig.access_6c._6c_password = CStringHexToDecimal(str);

    permalock6cconfig.blockpermalock_6c._6c_readlock = ((CComboBox *)(GetDlgItem(IDC_READLOCK)))->GetCurSel();

    permalock6cconfig.blockpermalock_6c._6c_membank = ((CComboBox *)(GetDlgItem(IDC_PERMAMEM)))->GetCurSel();

    permalock6cconfig.blockpermalock_6c._6c_blockptr_ebv = ((CComboBox *)(GetDlgItem(IDC_PERMAPTR)))->GetCurSel();

    ((CEdit *)(GetDlgItem(IDC_PERMARANGE)))->GetWindowTextW(str);
    permalock6cconfig.blockpermalock_6c._6c_blockrange = CStringHexToDecimal(str);

    INT8U maskData[128] = {0};
    strToINT8U(m_permalockMask, maskData);
    permalock6cconfig.blockpermalock_6c._6c_mask = maskData;

    ret = BlockPermalockTag_6C(&permalock6cconfig, &mEpc);

    if (ret) // ret!=50
    {
        str.Format(_T("(错误代码:%d) 块永久锁定命令BlockPermalockTag_6C 执行失败!"), ret);
        insertString(str);
        return;
    }

    insertString(_T("块永久锁定命令BlockPermalockTag_6C 执行成功!"));
}

// 初始化读写器按钮
void CDlg6C::OnBnClickedButton3()
{
    CInitReader dlg(enDev6c);
    if (dlg.DoModal() == IDOK)
    {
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
    }
}

// 退出按钮
void CDlg6C::OnBnClickedOk()
{
    UpdateData(true);
    CString file(_T(".\\config.ini")), str;

    // Select
    ((CEdit *)(GetDlgItem(IDC_EDIT1)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("SelectData"), _T("Target"), str, file);
    ((CEdit *)(GetDlgItem(IDC_EDIT2)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("SelectData"), _T("Action"), str, file);
    ((CEdit *)(GetDlgItem(IDC_EDIT3)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("SelectData"), _T("Membank"), str, file);
    ((CEdit *)(GetDlgItem(IDC_EDIT4)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("SelectData"), _T("EBV"), str, file);
    ((CEdit *)(GetDlgItem(IDC_EDIT5)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("SelectData"), _T("Length"), str, file);
    ((CEdit *)(GetDlgItem(IDC_EDIT6)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("SelectData"), _T("Mask"), str, file);
    ((CEdit *)(GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("SelectData"), _T("Truncate"), str, file);

    // Query
    ((CEdit *)(GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("QueryData"), _T("DR"), str, file);
    ((CEdit *)(GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("QueryData"), _T("M"), str, file);
    ((CEdit *)(GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("QueryData"), _T("TRext"), str, file);
    ((CEdit *)(GetDlgItem(IDC_EDIT11)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("QueryData"), _T("Sel"), str, file);
    ((CEdit *)(GetDlgItem(IDC_EDIT12)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("QueryData"), _T("Session"), str, file);
    ((CEdit *)(GetDlgItem(IDC_EDIT13)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("QueryData"), _T("Target"), str, file);
    ((CEdit *)(GetDlgItem(IDC_EDIT14)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("QueryData"), _T("Q"), str, file);

    // Kill
    ((CEdit *)(GetDlgItem(IDC_EDIT22)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("KillData"), _T("KillPassword"), str, file);

    // Access
    ::WritePrivateProfileString(_T("AccessData"), _T("AccessPassword"), str, file);

    // Lock
    ((CEdit *)(GetDlgItem(IDC_EDIT23)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("LockData"), _T("Payload"), str, file);

    // Read
    ((CComboBox *)(GetDlgItem(IDC_COMBO3)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("ReadData"), _T("Membank"), str, file);
    ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("ReadData"), _T("WordPtr"), str, file);
    ((CComboBox *)(GetDlgItem(IDC_COMBO5)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("ReadData"), _T("WordCount"), str, file);

    // Write
    ((CComboBox *)(GetDlgItem(IDC_COMBO3)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("WriteData"), _T("Membank"), str, file);
    ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("WriteData"), _T("WordPtr"), str, file);
    ((CComboBox *)(GetDlgItem(IDC_COMBO5)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("WriteData"), _T("WordCount"), str, file);
    ((CEdit *)(GetDlgItem(IDC_EDIT21)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("WriteData"), _T("Data"), str, file);

    // BlockErase
    ((CComboBox *)(GetDlgItem(IDC_COMBO3)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("EraseData"), _T("Membank"), str, file);
    ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->GetWindowTextW(str);
    ::WritePrivateProfileString(_T("EraseData"), _T("WordPtr"), str, file);
    ((CComboBox *)(GetDlgItem(IDC_COMBO5)))->GetWindowTextW(str);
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

    CDialogEx::OnOK();
}

// 清空返回信息列表
void CDlg6C::OnBnClickedClearInfo()
{
    m_mainList.ResetContent();
   ((CListCtrl*)(GetDlgItem(IDC_LIST1)))->DeleteAllItems();
}

// 更新read/write/erase的wordptr
void CDlg6C::OnCbnSelchangeCombo3()
{
    ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->ResetContent();
    int m = ((CComboBox *)(GetDlgItem(IDC_COMBO3)))->GetCurSel();
    // RESERVED;UII;TID;USER;
    switch (m)
    {
    case 0:
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("0"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("1"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("2"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("3"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->SetCurSel(0);
        break;
    case 1:
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("0"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("1"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("2"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("3"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("4"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("5"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("6"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("7"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->SetCurSel(0);
        break;
    case 2:
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("0"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("1"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->SetCurSel(0);
        break;
    case 3:
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("0"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("1"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("2"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("3"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("4"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("5"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("6"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->AddString(_T("7"));
        ((CComboBox *)(GetDlgItem(IDC_COMBO4)))->SetCurSel(0);
        break;
    default:
        break;
    }
}

// 更新blockpermalock的blockptr
void CDlg6C::OnCbnSelchangePermamem()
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

void CDlg6C::OnSelchangeCombo5()
{
    int wordcount = ((CComboBox *)(GetDlgItem(IDC_COMBO5)))->GetCurSel() + 1;
    ((CEdit *)(GetDlgItem(IDC_EDIT21)))->SetLimitText(wordcount * 4);
}

// 扩展界面
void CDlg6C::OnBnClickedExpand()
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
