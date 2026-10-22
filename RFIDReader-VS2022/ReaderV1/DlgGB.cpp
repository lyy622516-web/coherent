// DlgGB.cpp : implementation file
//

#include "stdafx.h"
#include "commonfunctions.h"
#include "InitReader.h"
#include "DlgGB.h"
#include "ConfigDlg.h"

using namespace std;
// CDlgGB dialog
map<CString, int> m_map_gb;
bool invFlag_gb = true;

IMPLEMENT_DYNAMIC(CDlgGB, CDialogEx)

CDlgGB::CDlgGB(CWnd* pParent /*=NULL*/)
	: CDialogEx(CDlgGB::IDD, pParent)
	, m_queryCount1(0)
{

}

CDlgGB::~CDlgGB()
{
}

void CDlgGB::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LIST1, m_mainListCtrl);
	DDX_Control(pDX, IDC_EDIT11, m_queryCount);
	DDX_Text(pDX, IDC_EDIT11, m_queryCount1);
	DDX_Control(pDX, IDC_LIST2, m_mainList);
}


BEGIN_MESSAGE_MAP(CDlgGB, CDialogEx)
	ON_BN_CLICKED(IDC_INITREADER, &CDlgGB::OnBnClickedInitreader)
	ON_BN_CLICKED(IDC_GBINVENTORY, &CDlgGB::OnBnClickedGbinventory)
	ON_BN_CLICKED(IDC_GBSTOPINV, &CDlgGB::OnBnClickedGbstopinv)
	ON_BN_CLICKED(IDC_GBREAD, &CDlgGB::OnBnClickedGbread)
	ON_BN_CLICKED(IDC_GBWRITE, &CDlgGB::OnBnClickedGbwrite)
	ON_BN_CLICKED(IDC_GBERASE, &CDlgGB::OnBnClickedGberase)
	ON_BN_CLICKED(IDC_GBLOCK, &CDlgGB::OnBnClickedGblock)
	ON_BN_CLICKED(IDC_GBKILL, &CDlgGB::OnBnClickedGbkill)
	ON_BN_CLICKED(IDOK, &CDlgGB::OnBnClickedOk)
	ON_BN_CLICKED(IDC_INITTAG, &CDlgGB::OnBnClickedInittag)
END_MESSAGE_MAP()


// CDlgGB message handlers


BOOL CDlgGB::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// TODO:  Add extra initialization here
	m_hIcon1 = AfxGetApp()->LoadIcon(IDI_ICON1);
	SetIcon(m_hIcon1, TRUE);			// 设置大图标
	SetIcon(m_hIcon1, FALSE);		// 设置小图标
	SetWindowText(_T("GB/T 29768协议验证实验"));

	RECT rect;
	((CListCtrl *)(GetDlgItem(IDC_LIST1)))->SetExtendedStyle(LVS_EX_GRIDLINES|LVS_EX_FULLROWSELECT);
	((CListCtrl *)(GetDlgItem(IDC_LIST1)))->GetWindowRect(&rect);
	double wid = (double)(rect.right - rect.left)/100;
	((CListCtrl *)(GetDlgItem(IDC_LIST1)))->InsertColumn(0,_T("序号"),LVCFMT_CENTER,wid*20);
	((CListCtrl *)(GetDlgItem(IDC_LIST1)))->InsertColumn(1,_T("电子标签（编码）"),LVCFMT_CENTER,wid*85);

	int row = 0;
	CString strTemp;
	CString file(_T(".\\config.ini"));
	CString str;
	::GetPrivateProfileString(_T("GB_SORT_CONFIG"),_T("_gb_storefield"),_T("010000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT32)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_SORT_CONFIG"),_T("_gb_target"),_T("0000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT33)))->SetWindowTextW(strTemp);	
	::GetPrivateProfileString(_T("GB_SORT_CONFIG"),_T("_gb_regulation"),_T("00"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT34)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_SORT_CONFIG"),_T("_gb_ptr"),_T("0000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT35)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_SORT_CONFIG"),_T("_gb_matchLength"),_T("00"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT36)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_SORT_CONFIG"),_T("_gb_sortMask"),_T("0000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT37)))->SetWindowTextW(strTemp);

	::GetPrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_condition"),_T("00"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT5)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_session"),_T("00"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT6)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_target"),_T("0"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT7)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_Trext"),_T("0"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT8)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_backLaud"),_T("0011"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT9)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_code"),_T("01"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT10)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_inventory_count"),_T("1"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT11)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_inventory_time"),_T("100"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT12)))->SetWindowTextW(strTemp);

	::GetPrivateProfileString(_T("GB_READ_CONFIG"),_T("_gb_storefield"),_T("010000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT14)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_READ_CONFIG"),_T("_gb_ptr"),_T("0001"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT15)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_READ_CONFIG"),_T("_gb_wordLength"),_T("0001"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT16)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_READ_CONFIG"),_T("_gb_password"),_T("00000000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT17)))->SetWindowTextW(strTemp);

	::GetPrivateProfileString(_T("GB_WRITE_CONFIG"),_T("_gb_storefield"),_T("010000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT18)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_WRITE_CONFIG"),_T("_gb_ptr"),_T("0001"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT19)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_WRITE_CONFIG"),_T("_gb_password"),_T("00000000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT24)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_WRITE_CONFIG"),_T("_gb_wordLength"),_T("0001"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT38)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_WRITE_CONFIG"),_T("_gb_puff"),_T("1111"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT20)))->SetWindowTextW(strTemp);

	::GetPrivateProfileString(_T("GB_ERASE_CONFIG"),_T("_gb_storefield"),_T("010000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT25)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_ERASE_CONFIG"),_T("_gb_ptr"),_T("0001"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT22)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_ERASE_CONFIG"),_T("_gb_wordLength"),_T("0001"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT23)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_ERASE_CONFIG"),_T("_gb_password"),_T("00000000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT26)))->SetWindowTextW(strTemp);

	::GetPrivateProfileString(_T("GB_LOCK_CONFIG"),_T("_gb_storefield"),_T("010000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT29)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_LOCK_CONFIG"),_T("_gb_configAction1"),_T("10"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT30)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_LOCK_CONFIG"),_T("_gb_configAction2"),_T("10"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT31)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_LOCK_CONFIG"),_T("_gb_password"),_T("0000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT28)))->SetWindowTextW(strTemp);

	::GetPrivateProfileString(_T("GB_KILL_CONFIG"),_T("_gb_password"),_T("00000000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT27)))->SetWindowTextW(strTemp);
	return TRUE;  // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}

INT32S restoreEPC_gb(const INT8U* pBuffer, InventoryInfo *pt)
{
		INT8U epcLen = (pBuffer[0]+1)*2;		///<得到EPC的长度
	//INT8U epcLen = ((pBuffer[0]>>3)+1)*2;	//6c标签的EPC长度（修改）
	CString str, strTemp;
	//int row;
	for(INT8U i = 0; i < epcLen; ++i)
	{
		strTemp.Format(_T("%02X"), pBuffer[i]);
		str += strTemp;
	}
	m_map_gb[str] += 1;
	//row = ((CListCtrlCl*)(UHFDlg->GetDlgItem(IDC_LIST2)))->GetItemCount();//获取IDC_LIST2指针后指向GetItemCount()
	//strTemp.Format(_T("%4d"), row+1);
	//((CListCtrl *)(UHFDlg->GetDlgItem(IDC_LIST2)))->InsertItem(row, strTemp);//插入行
	//((CListCtrl *)(UHFDlg->GetDlgItem(IDC_LIST2)))->SetItemText(row, 1, str);//设置所有行一列的文本
	//((CListCtrl *)(UHFDlg->GetDlgItem(IDC_LIST2)))->EnsureVisible(row, true);
	return 0;
}


void CDlgGB::OnBnClickedInitreader()
{
	// TODO: Add your control notification handler code here
	CInitReader dlg(enDevGB);
	dlg.DoModal();
}

UINT InventoryTagThread_gb(LPVOID pParam)
	//unsigned int __stdcall InventoryTagThread(LPVOID pParam)
{
	CDlgGB* UhfDlg = (CDlgGB*)pParam;
	CString str;

	INT8U ret = 0;
	invFlag_gb = true;

	((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT15)))->GetWindowTextW(str);
	if(str<=_T("0") || str>_T("200000"))
	{
		AfxMessageBox(_T("盘存次数参数错误，请重新设置"));
		return 0;
	}

	INVENTORY_GB_CONFIG invgbconfig;
	((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT32)))->GetWindowTextW(str);
	invgbconfig.sortCmd.storeField = CStringBinToDecimal(str);

	((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT33)))->GetWindowTextW(str);
	invgbconfig.sortCmd.target = CStringBinToDecimal(str);

	((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT34)))->GetWindowTextW(str);
	invgbconfig.sortCmd.regulation = CStringBinToDecimal(str);

	((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT35)))->GetWindowTextW(str);
	INT16U pointer = CStringHexToDecimal(str);
	invgbconfig.sortCmd.ptr1 = pointer/8;
	invgbconfig.sortCmd.ptr0 = pointer%8;

	((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT36)))->GetWindowTextW(str);
	invgbconfig.sortCmd.matchLength = CStringHexToDecimal(str);

	INT8U maskBuffer[128] = {0};
	((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT37)))->GetWindowTextW(str);
	strToINT8U(str, maskBuffer);
	invgbconfig.sortCmd.pMask = maskBuffer;


	((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT5)))->GetWindowTextW(str);
	invgbconfig.queryCmd.condition = CStringBinToDecimal(str);
	((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT6)))->GetWindowTextW(str);
	invgbconfig.queryCmd.session = CStringBinToDecimal(str);
	((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
	invgbconfig.queryCmd.target = CStringBinToDecimal(str);
	((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
	invgbconfig.queryCmd.Trext = CStringBinToDecimal(str);
	((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
	invgbconfig.queryCmd.backLaud = CStringBinToDecimal(str);
	((CEdit *)(UhfDlg->GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
	invgbconfig.queryCmd.code = CStringBinToDecimal(str);


	if(UhfDlg->m_mainListCtrl.GetItemCount() != 0)//行数
	{
		UhfDlg->m_mainListCtrl.DeleteAllItems();
	}
	PUserCallback pInventoryCallback = restoreEPC_gb;

	for(INT32U i = 0; i < UhfDlg->m_queryCount1 && invFlag_gb == true; ++i)
	{
		if(UhfDlg->m_mainListCtrl.GetItemCount() != 0)
		{
			UhfDlg->m_mainListCtrl.DeleteAllItems();
		}
		m_map_gb.clear();
		ret = InventoryTag(&invgbconfig, NULL, restoreEPC_gb);	
		if(ret)
		{
			//str.Format(_T("InventoryTag execute failed!!"), ret);
			//UhfDlg->insertString(str);
			//continue;
		}
		//UhfDlg->insertString(_T("InventoryTag execute successfully!!"));
		//break;
	}
	int count = m_map_gb.size();
	int row = 0;
	map<CString, int>::iterator it = m_map_gb.begin();
	CString strTemp;
	for(int i=0; i<count; ++i)
	{
		row = ((CListCtrl*)(UhfDlg->GetDlgItem(IDC_LIST1)))->GetItemCount();//获取IDC_LIST2指针后指向GetItemCount()
		strTemp.Format(_T("%4d"), row+1);
		((CListCtrl *)(UhfDlg->GetDlgItem(IDC_LIST1)))->InsertItem(row, strTemp);//插入行
		((CListCtrl *)(UhfDlg->GetDlgItem(IDC_LIST1)))->SetItemText(row, 1, it->first);//设置所有行一列的文本
		it++;
		((CListCtrl *)(UhfDlg->GetDlgItem(IDC_LIST1)))->EnsureVisible(row, true);
	}
	UhfDlg->insertString(_T("InventoryTag executed finished!"));
	return 0;
}

void CDlgGB::insertString(CString str)
{
	this->m_mainList.SetCurSel(-1);//取消用户选择的某一行
	this->m_mainList.AddString(str);
	this->m_mainList.SetCaretIndex(this->m_mainList.GetCount()-1);
	this->m_mainList.UpdateWindow();
}

void CDlgGB::OnBnClickedGbinventory()
{
	// TODO: Add your control notification handler code here
	UpdateData();
	CWinThread *mythread;
	mythread = AfxBeginThread(InventoryTagThread_gb, this);
	if(mythread == NULL)
	{
		insertString(_T("Create thread error!!"));
	}
	Sleep(200);
}


void CDlgGB::OnBnClickedGbstopinv()
{
	// TODO: Add your control notification handler code here
	invFlag_gb = false;
	return;
}


void CDlgGB::OnBnClickedGbread()
{
	// TODO: Add your control notification handler code here
	CString file(_T(".\\config.ini"));
	CString m_epc, str, strTemp;
	INT8U itemCount = m_mainListCtrl.GetItemCount();
	INT8U ret = 0;
	for(INT8U i = 0; i < itemCount; ++i)
	{
		if(m_mainListCtrl.GetItemState(i, LVIS_SELECTED)==LVIS_SELECTED)
		{
			m_epc = m_mainListCtrl.GetItemText(i, 1);
		}
	}
	EPC mEpc;
	INT8U mepc[256] = {0};
	mEpc.epc = mepc;
	mEpc.epcLen = m_epc.GetLength()/2;
	strToINT8U(m_epc, mEpc.epc);
	UpdateData(true);
	READGBCONFIG readgbconfig;

	((CEdit *)(GetDlgItem(IDC_EDIT32)))->GetWindowTextW(str);
	readgbconfig.sortCmd.storeField = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT33)))->GetWindowTextW(str);
	readgbconfig.sortCmd.target = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT34)))->GetWindowTextW(str);
	readgbconfig.sortCmd.regulation = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT35)))->GetWindowTextW(str);
	INT16U pointer = CStringHexToDecimal(str);
	readgbconfig.sortCmd.ptr1 = pointer/8;
	readgbconfig.sortCmd.ptr0 = pointer%8;
	readgbconfig.sortCmd.matchLength = (mEpc.epcLen)*8;
	readgbconfig.sortCmd.pMask = mEpc.epc;


	((CEdit *)(GetDlgItem(IDC_EDIT5)))->GetWindowTextW(str);
	readgbconfig.queryCmd.condition = CStringBinToDecimal(str);///<总共有5个会话标志位，匹配标志位是单独的
	((CEdit *)(GetDlgItem(IDC_EDIT6)))->GetWindowTextW(str);
	readgbconfig.queryCmd.session = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
	readgbconfig.queryCmd.target = CStringBinToDecimal(str);//readgbconfig.sortCmd.target;
	((CEdit *)(GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
	readgbconfig.queryCmd.Trext = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
	readgbconfig.queryCmd.backLaud = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
	readgbconfig.queryCmd.code = CStringBinToDecimal(str);
	
	///<用于底层区分是否加密、使用哪种算法 
	readgbconfig.comalg = 0x00;

	INT8U readData[10] = {0};
	((CEdit *)(GetDlgItem(IDC_EDIT14)))->GetWindowTextW(str);
	readgbconfig.readCmd.storeField = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT15)))->GetWindowTextW(str);
	readgbconfig.readCmd.ptr = CStringHexToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT16)))->GetWindowTextW(str);
	readgbconfig.readCmd.wordLength = CStringHexToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT17)))->GetWindowTextW(str);
	readgbconfig.readCmd.password = CStringHexToDecimal(str);
	readgbconfig.readCmd.pBuff = readData;
	
	readgbconfig.accessCmd.storeField = readgbconfig.readCmd.storeField;
	///<用于发送Access口令的时候，区别是第一个还是第二个Access口令
	///<可以删除了
	readgbconfig.accessCmd.commandForm = 0x76;

	ret = ReadGBTag(&readgbconfig, &mEpc);
	if(ret)
	{
		str.Format(_T("ReadGBTag execute failed!Error code:%d"), ret);
		insertString(str);
		return;
	}
	str = _T("");
	for(INT8U i = 0; i < readgbconfig.readCmd.wordLength*2; ++i)
	{
		strTemp.Format(_T("%02X"), readgbconfig.readCmd.pBuff[i]);
		str += strTemp;
	}
	insertString(_T("ReadGBTag execute successfully!!"));
	str = _T("读取到的数据为：") + str;
	insertString(str);
	UpdateData(true);
}


void CDlgGB::OnBnClickedGbwrite()
{
	// TODO: Add your control notification handler code here
	CString m_epc, str, strTemp;
	INT8U itemCount = m_mainListCtrl.GetItemCount();
	INT8U ret = 1;
	for(INT8U i = 0; i < itemCount; ++i)
	{
		if(m_mainListCtrl.GetItemState(i, LVIS_SELECTED)==LVIS_SELECTED)
		{
			m_epc = m_mainListCtrl.GetItemText(i, 1);
		}
	}
	EPC mEpc;
	INT8U mepc[128] = {0};
	mEpc.epc = mepc;
	mEpc.epcLen = m_epc.GetLength()/2;
	strToINT8U(m_epc, mEpc.epc);
	UpdateData(true);
	WRITEGBCONFIG writegbconfig;
	((CEdit *)(GetDlgItem(IDC_EDIT32)))->GetWindowTextW(str);
	writegbconfig.sortCmd.storeField = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT33)))->GetWindowTextW(str);
	writegbconfig.sortCmd.target = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT34)))->GetWindowTextW(str);
	writegbconfig.sortCmd.regulation = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT35)))->GetWindowTextW(str);
	INT16U pointer = CStringHexToDecimal(str);
	writegbconfig.sortCmd.ptr1 =  pointer/8;
	writegbconfig.sortCmd.ptr0 =  pointer%8;
	writegbconfig.sortCmd.matchLength = (mEpc.epcLen)*8;
	writegbconfig.sortCmd.pMask = mEpc.epc;


	((CEdit *)(GetDlgItem(IDC_EDIT5)))->GetWindowTextW(str);
	writegbconfig.queryCmd.condition = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT6)))->GetWindowTextW(str);
	writegbconfig.queryCmd.session = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
	writegbconfig.queryCmd.target = CStringBinToDecimal(str);//writegbconfig.sortCmd.target;
	((CEdit *)(GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
	writegbconfig.queryCmd.Trext = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
	writegbconfig.queryCmd.backLaud = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
	writegbconfig.queryCmd.code = CStringBinToDecimal(str);
	///<用于底层区分是否加密、使用哪种算法
	writegbconfig.comalg = 0x00;
	///<处理写入的数据
	///<目前只支持一个字
	INT8U writeData[10];
	((CEdit *)(GetDlgItem(IDC_EDIT20)))->GetWindowTextW(str);
	strToINT8U(str, writeData);
	((CEdit *)(GetDlgItem(IDC_EDIT18)))->GetWindowTextW(str);
	writegbconfig.writeCmd.storeField = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT19)))->GetWindowTextW(str);
	writegbconfig.writeCmd.ptr = CStringHexToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT24)))->GetWindowTextW(str);
	writegbconfig.writeCmd.password = CStringHexToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT38)))->GetWindowTextW(str);
	writegbconfig.writeCmd.wordLength = CStringHexToDecimal(str);
	writegbconfig.writeCmd.pBuff = writeData;

	writegbconfig.accessCmd.storeField = writegbconfig.writeCmd.storeField;
	///<用于发送Access口令的时候，区别是第一个还是第二个Access口令
	///<可以删除了
	writegbconfig.accessCmd.commandForm = 0x98;

	ret = WriteGBTag(&writegbconfig, &mEpc);
	if(ret)
	{
		str.Format(_T("WriteGBTag execute failed!Error code:%d"), ret);
		insertString(str);
		return;
	}
	insertString(_T("WriteGBTag execute successfully!!"));
}


void CDlgGB::OnBnClickedGberase()
{
	// TODO: Add your control notification handler code here
	CString m_epc, str, strTemp;
	INT8U itemCount = m_mainListCtrl.GetItemCount();
	INT8U ret = 0;
	for(INT8U i = 0; i < itemCount; ++i)
	{
		if(m_mainListCtrl.GetItemState(i, LVIS_SELECTED)==LVIS_SELECTED)
		{
			m_epc = m_mainListCtrl.GetItemText(i, 1);
		}
	}
	EPC mEpc;
	INT8U mepc[128] = {0};
	mEpc.epc = mepc;
	mEpc.epcLen = m_epc.GetLength()/2;
	strToINT8U(m_epc, mEpc.epc);
	UpdateData(true);
	ERASEGBCONFIG erasegbconfig;
((CEdit *)(GetDlgItem(IDC_EDIT32)))->GetWindowTextW(str);
	erasegbconfig.sortCmd.storeField = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT33)))->GetWindowTextW(str);
	erasegbconfig.sortCmd.target = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT34)))->GetWindowTextW(str);
	erasegbconfig.sortCmd.regulation = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT35)))->GetWindowTextW(str);
	INT16U pointer = CStringHexToDecimal(str);
	erasegbconfig.sortCmd.ptr1 = pointer/8;
	erasegbconfig.sortCmd.ptr0 = pointer%8;
	erasegbconfig.sortCmd.matchLength = (mEpc.epcLen)*8;
	erasegbconfig.sortCmd.pMask = mEpc.epc;


	((CEdit *)(GetDlgItem(IDC_EDIT5)))->GetWindowTextW(str);
	erasegbconfig.queryCmd.condition = CStringBinToDecimal(str);///<总共有5个会话标志位，匹配标志位是单独的
	((CEdit *)(GetDlgItem(IDC_EDIT6)))->GetWindowTextW(str);
	erasegbconfig.queryCmd.session = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
	erasegbconfig.queryCmd.target = CStringBinToDecimal(str);//readgbconfig.sortCmd.target;
	((CEdit *)(GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
	erasegbconfig.queryCmd.Trext = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
	erasegbconfig.queryCmd.backLaud = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
	erasegbconfig.queryCmd.code = CStringBinToDecimal(str);
	///<用于底层区分是否加密、使用哪种算法
	erasegbconfig.comalg = 0x00;


	((CEdit *)(GetDlgItem(IDC_EDIT25)))->GetWindowTextW(str);
	erasegbconfig.earseCmd.storeField = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT22)))->GetWindowTextW(str);
	erasegbconfig.earseCmd.ptr = CStringHexToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT23)))->GetWindowTextW(str);
	erasegbconfig.earseCmd.wordLength = CStringHexToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT26)))->GetWindowTextW(str);
	erasegbconfig.earseCmd.password = CStringHexToDecimal(str);
	erasegbconfig.accessCmd.storeField = erasegbconfig.earseCmd.storeField;
	///<用于发送Access口令的时候，区别是第一个还是第二个Access口令
	///<可以删除了
	erasegbconfig.accessCmd.commandForm = 0x98;
	
	ret = EraseGBTag(&erasegbconfig, &mEpc);
	if(ret)
	{
		str.Format(_T("EraseGBTag execute failed!Error code:%d"), ret);
		insertString(str);
		return;
	}
	insertString(_T("EraseGBTag execute successfully!!"));
	return;	
}


void CDlgGB::OnBnClickedGblock()
{
	// TODO: Add your control notification handler code here
	CString m_epc, str, strTemp;
	INT8U itemCount = m_mainListCtrl.GetItemCount();
	INT8U ret = 0;
	for(INT8U i = 0; i < itemCount; ++i)
	{
		if(m_mainListCtrl.GetItemState(i, LVIS_SELECTED)==LVIS_SELECTED)
		{
			m_epc = m_mainListCtrl.GetItemText(i, 1);
		}
	}
	EPC mEpc;
	INT8U mepc[128] = {0};
	mEpc.epc = mepc;
	mEpc.epcLen = m_epc.GetLength()/2;
	strToINT8U(m_epc, mEpc.epc);
	UpdateData(true);
	LOCKGBCONFIG lockgbconfig;
	((CEdit *)(GetDlgItem(IDC_EDIT32)))->GetWindowTextW(str);
	lockgbconfig.sortCmd.storeField = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT33)))->GetWindowTextW(str);
	lockgbconfig.sortCmd.target = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT34)))->GetWindowTextW(str);
	lockgbconfig.sortCmd.regulation = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT35)))->GetWindowTextW(str);
	INT16U pointer = CStringHexToDecimal(str);
	lockgbconfig.sortCmd.ptr1 = pointer/8;
	lockgbconfig.sortCmd.ptr0 = pointer%8;
	lockgbconfig.sortCmd.matchLength = (mEpc.epcLen)*8;
	lockgbconfig.sortCmd.pMask = mEpc.epc;


	((CEdit *)(GetDlgItem(IDC_EDIT5)))->GetWindowTextW(str);
	lockgbconfig.queryCmd.condition = CStringBinToDecimal(str);///<总共有5个会话标志位，匹配标志位是单独的
	((CEdit *)(GetDlgItem(IDC_EDIT6)))->GetWindowTextW(str);
	lockgbconfig.queryCmd.session = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
	lockgbconfig.queryCmd.target = CStringBinToDecimal(str);//readgbconfig.sortCmd.target;
	((CEdit *)(GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
	lockgbconfig.queryCmd.Trext = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
	lockgbconfig.queryCmd.backLaud = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
	lockgbconfig.queryCmd.code = CStringBinToDecimal(str);
	///<用于底层区分是否加密、使用哪种算法
	lockgbconfig.comalg = 0x01;


	((CEdit *)(GetDlgItem(IDC_EDIT29)))->GetWindowTextW(str);
	lockgbconfig.lockCmd.storeFiled = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT30)))->GetWindowTextW(str);
	lockgbconfig.lockCmd.configAction = CStringBinToDecimal(str);
	lockgbconfig.lockCmd.configAction <<= 2;
	((CEdit *)(GetDlgItem(IDC_EDIT31)))->GetWindowTextW(str);
	lockgbconfig.lockCmd.configAction += CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT28)))->GetWindowTextW(str);
	lockgbconfig.lockCmd.password = CStringHexToDecimal(str);

	lockgbconfig.accessCmd.storeField = 0x00;//lockgbconfig.lockCmd.storeFiled;
	lockgbconfig.accessCmd.commandForm = 0x32;
	ret = LockTag(&lockgbconfig, &mEpc);
	if(ret)
	{
		str.Format(_T("LockGBTag execute failed!Error code:%d"), ret);
		insertString(str);
		return;
	}
	insertString(_T("LockGBTag execute successfully!!"));
}


void CDlgGB::OnBnClickedGbkill()
{
	// TODO: Add your control notification handler code here
	CString m_epc, str, strTemp;
	INT8U itemCount = m_mainListCtrl.GetItemCount();
	INT8U ret = 0;
	for(INT8U i = 0; i < itemCount; ++i)
	{
		if(m_mainListCtrl.GetItemState(i, LVIS_SELECTED)==LVIS_SELECTED)
		{
			m_epc = m_mainListCtrl.GetItemText(i, 1);
		}
	}
	EPC mEpc;
	INT8U mepc[128] = {0};
	mEpc.epc = mepc;
	mEpc.epcLen = m_epc.GetLength()/2;
	strToINT8U(m_epc, mEpc.epc);
	UpdateData(true);
	KILLGBCONFIG killgbconfig;
	((CEdit *)(GetDlgItem(IDC_EDIT32)))->GetWindowTextW(str);
	killgbconfig.sortCmd.storeField = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT33)))->GetWindowTextW(str);
	killgbconfig.sortCmd.target = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT34)))->GetWindowTextW(str);
	killgbconfig.sortCmd.regulation = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT35)))->GetWindowTextW(str);
	INT16U pointer = CStringHexToDecimal(str);
	killgbconfig.sortCmd.ptr1 = pointer/8;
	killgbconfig.sortCmd.ptr0 = pointer%8;
	killgbconfig.sortCmd.matchLength = (mEpc.epcLen)*8;
	killgbconfig.sortCmd.pMask = mEpc.epc;


	((CEdit *)(GetDlgItem(IDC_EDIT5)))->GetWindowTextW(str);
	killgbconfig.queryCmd.condition = CStringBinToDecimal(str);///<总共有5个会话标志位，匹配标志位是单独的
	((CEdit *)(GetDlgItem(IDC_EDIT6)))->GetWindowTextW(str);
	killgbconfig.queryCmd.session = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
	killgbconfig.queryCmd.target = CStringBinToDecimal(str);//readgbconfig.sortCmd.target;
	((CEdit *)(GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
	killgbconfig.queryCmd.Trext = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
	killgbconfig.queryCmd.backLaud = CStringBinToDecimal(str);
	((CEdit *)(GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
	killgbconfig.queryCmd.code = CStringBinToDecimal(str);
	///<用于底层区分是否加密、使用哪种算法
	killgbconfig.comalg = 0x01;

	killgbconfig.accessCmd.storeField = 0x20;
	killgbconfig.accessCmd.commandForm = 0x10;
	///<灭活命令的灭活口令是固定的
	((CEdit *)(GetDlgItem(IDC_EDIT27)))->GetWindowTextW(str);
	killgbconfig.killCmd.password = CStringHexToDecimal(str);

	ret = KillTag(&killgbconfig, &mEpc);
	if(ret)
	{	
		str.Format(_T("KillGBTag execute failed!Error code:%d"), ret);
		insertString(str);
		return;
	}
	insertString(_T("KillGBTag execute successfully!!"));
}


void CDlgGB::OnBnClickedOk()
{
	// TODO: Add your control notification handler code here
	CString strTemp;
	CString file(_T(".\\config.ini"));
	CString str;

	((CEdit *)(GetDlgItem(IDC_EDIT32)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_SORT_CONFIG"),_T("_gb_storefield"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT33)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_SORT_CONFIG"),_T("_gb_target"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT34)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_SORT_CONFIG"),_T("_gb_regulation"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT35)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_SORT_CONFIG"),_T("_gb_ptr"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT36)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_SORT_CONFIG"),_T("_gb_matchLength"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT37)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_SORT_CONFIG"),_T("_gb_sortMask"),str,file);

	((CEdit *)(GetDlgItem(IDC_EDIT5)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_condition"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT6)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_session"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_target"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT8)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_Trext"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT9)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_backLaud"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT10)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_code"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT11)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_inventory_count"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT12)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_QUERY_CONFIG"),_T("_gb_inventory_time"),str,file);

	((CEdit *)(GetDlgItem(IDC_EDIT14)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_READ_CONFIG"),_T("_gb_storefield"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT15)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_READ_CONFIG"),_T("_gb_ptr"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT16)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_READ_CONFIG"),_T("_gb_wordLength"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT17)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_READ_CONFIG"),_T("_gb_password"),str,file);

	((CEdit *)(GetDlgItem(IDC_EDIT18)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_WRITE_CONFIG"),_T("_gb_storefield"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT19)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_WRITE_CONFIG"),_T("_gb_ptr"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT24)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_WRITE_CONFIG"),_T("_gb_password"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT38)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_WRITE_CONFIG"),_T("_gb_wordLength"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT20)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_WRITE_CONFIG"),_T("_gb_puff"),str,file);

	((CEdit *)(GetDlgItem(IDC_EDIT25)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_ERASE_CONFIG"),_T("_gb_storefield"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT22)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_ERASE_CONFIG"),_T("_gb_ptr"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT23)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_ERASE_CONFIG"),_T("_gb_wordLength"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT26)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_ERASE_CONFIG"),_T("_gb_password"),str,file);

	((CEdit *)(GetDlgItem(IDC_EDIT29)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_LOCK_CONFIG"),_T("_gb_password"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT30)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_LOCK_CONFIG"),_T("_gb_password"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT31)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_LOCK_CONFIG"),_T("_gb_password"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT28)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_LOCK_CONFIG"),_T("_gb_password"),str,file);

	((CEdit *)(GetDlgItem(IDC_EDIT27)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_KILL_CONFIG"),_T("_gb_password"),str,file);
	CDialogEx::OnOK();
}


void CDlgGB::OnBnClickedInittag()
{
	// TODO: Add your control notification handler code here
	CConfigDlg dlg;
	dlg.DoModal();
}
