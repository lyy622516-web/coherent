// ConfigDlg.cpp : implementation file
//

#include "stdafx.h"	
#include "commonfunctions.h"
#include "ConfigDlg.h"

		   			 		  		  		 
IMPLEMENT_DYNAMIC(CConfigDlg, CDialogEx)

CConfigDlg::CConfigDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(CConfigDlg::IDD, pParent)
{

}

CConfigDlg::~CConfigDlg()
{
}

void CConfigDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(CConfigDlg, CDialogEx)
	ON_BN_CLICKED(IDC_INITTAG2, &CConfigDlg::OnBnClickedInittag2)
	ON_BN_CLICKED(IDC_BUTTON2, &CConfigDlg::OnBnClickedButton2)
	ON_BN_CLICKED(IDC_BUTTON3, &CConfigDlg::OnBnClickedButton3)
	ON_BN_CLICKED(IDOK, &CConfigDlg::OnBnClickedOk)
END_MESSAGE_MAP()


// CConfigDlg message handlers


BOOL CConfigDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// TODO:  Add extra initialization here
	m_hIcon1 = AfxGetApp()->LoadIcon(IDI_ICON1);
	SetIcon(m_hIcon1, TRUE);			// 设置大图标
	SetIcon(m_hIcon1, FALSE);		// 设置小图标
	SetWindowText(_T("专用命令"));
	CString strTemp;
	CString file(_T(".\\config.ini"));
	CString str;
	::GetPrivateProfileString(_T("GB_SPEC_COMMAND"),_T("INITTAG_PASSWORD"),_T("0000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_INITTAGKEY)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_SPEC_COMMAND"),_T("WRITE_SPEC_TID_MEMBANK"),_T("000000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT1)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_SPEC_COMMAND"),_T("WRITE_SPEC_TID_PTR"),_T("0000"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT5)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_SPEC_COMMAND"),_T("WRITE_SPEC_TID_PASSWORD"),_T("1234"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT6)))->SetWindowTextW(strTemp);
	::GetPrivateProfileString(_T("GB_SPEC_COMMAND"),_T("WRITE_SPEC_TID_DATA"),_T("aaaa"),strTemp.GetBuffer(16),16,file);
	strTemp.ReleaseBuffer();
	((CEdit *)(GetDlgItem(IDC_EDIT7)))->SetWindowTextW(strTemp);
	return TRUE;  // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}


void CConfigDlg::OnBnClickedInittag2()
{
	// TODO: Add your control notification handler code here
	CString str;
	((CEdit *)(GetDlgItem(IDC_INITTAGKEY)))->GetWindowTextW(str);
	INT8U initTagKey[6] = {0};
	initTagKey[0] = 5;
	strToINT8U(str, initTagKey+1);
	INT8U ret = InitTag(initTagKey);
	if(ret)
	{
		ret = InitTag(initTagKey);
		if(ret)
		{
			MessageBox(_T("InitTag failed!\n"));
			return;
		}
	}
	MessageBox(_T("InitTag execute successfully!!"));
}


void CConfigDlg::OnBnClickedButton2()
{
	// TODO: Add your control notification handler code here
	SPWRITEGBCONFIG	spWriteGBConfig;
	CString str;
	CString m_epc, strTemp;
	INT8U itemCount = ((CListCtrl *)GetParent()->GetDlgItem(IDC_LIST1))->GetItemCount();
	INT8U ret = 0;
	for(INT8U i = 0; i < itemCount; ++i)
	{
		if(((CListCtrl *)GetParent()->GetDlgItem(IDC_LIST1))->GetItemState(i, LVIS_SELECTED)==LVIS_SELECTED)
		{
			m_epc = ((CListCtrl *)GetParent()->GetDlgItem(IDC_LIST1))->GetItemText(i, 1);
		}
	}
	EPC mEpc;
	INT8U mepc[128] = {0};
	mEpc.epc = mepc;
	mEpc.epcLen = m_epc.GetLength()/2;
	strToINT8U(m_epc, mEpc.epc);
	
	UpdateData(true);
	GetParent()->GetDlgItem(IDC_EDIT32)->GetWindowTextW(str);
	spWriteGBConfig.sortCmd.storeField = CStringBinToDecimal(str);
	GetParent()->GetDlgItem(IDC_EDIT33)->GetWindowTextW(str);
	spWriteGBConfig.sortCmd.target = CStringBinToDecimal(str);
	GetParent()->GetDlgItem(IDC_EDIT34)->GetWindowTextW(str);
	spWriteGBConfig.sortCmd.regulation = CStringBinToDecimal(str);
	GetParent()->GetDlgItem(IDC_EDIT35)->GetWindowTextW(str);
	INT16U pointer = CStringHexToDecimal(str);
	spWriteGBConfig.sortCmd.ptr1 = pointer/8;
	spWriteGBConfig.sortCmd.ptr0 = pointer%8;
	GetParent()->GetDlgItem(IDC_EDIT36)->GetWindowTextW(str);
	spWriteGBConfig.sortCmd.matchLength = CStringHexToDecimal(str);
	spWriteGBConfig.sortCmd.pMask = mEpc.epc;

	GetParent()->GetDlgItem(IDC_EDIT5)->GetWindowTextW(str);
	spWriteGBConfig.queryCmd.condition = CStringBinToDecimal(str);
	GetParent()->GetDlgItem(IDC_EDIT6)->GetWindowTextW(str);
	spWriteGBConfig.queryCmd.session = CStringBinToDecimal(str);
	GetParent()->GetDlgItem(IDC_EDIT7)->GetWindowTextW(str);
	spWriteGBConfig.queryCmd.target = CStringBinToDecimal(str);

	GetParent()->GetDlgItem(IDC_EDIT8)->GetWindowTextW(str);
	spWriteGBConfig.queryCmd.Trext = CStringBinToDecimal(str);
	GetParent()->GetDlgItem(IDC_EDIT9)->GetWindowTextW(str);
	spWriteGBConfig.queryCmd.backLaud = CStringBinToDecimal(str);
	GetParent()->GetDlgItem(IDC_EDIT10)->GetWindowTextW(str);
	spWriteGBConfig.queryCmd.code = CStringBinToDecimal(str);

	GetDlgItem(IDC_EDIT1)->GetWindowTextW(str);
	spWriteGBConfig.writeTidCmd.storeField = CStringBinToDecimal(str);
	GetDlgItem(IDC_EDIT5)->GetWindowTextW(str);
	spWriteGBConfig.writeTidCmd.ptr = CStringHexToDecimal(str);
	INT8U writeData[10];
	GetDlgItem(IDC_EDIT7)->GetWindowTextW(str);
	strToINT8U(str, writeData);
	spWriteGBConfig.writeTidCmd.pBuff = writeData;
	GetDlgItem(IDC_EDIT6)->GetWindowTextW(str);
	spWriteGBConfig.writeTidCmd.password = CStringHexToDecimal(str);
	
	INT8U status = spWriteTID(&spWriteGBConfig, &mEpc);
	if(status)
	{
		MessageBox(_T("专用命令写TID命令执行出错！"));
		return;
	}
	MessageBox(_T("专用命令写TID命令执行成功！"));

}


void CConfigDlg::OnBnClickedButton3()
{
	// TODO: Add your control notification handler code here
	INT8U status = spTimeCollect();
	if(status)
	{
		MessageBox(_T("标签时间按校准命令执行失败！"));
		return ;
	}
	MessageBox(_T("标签时间按校准命令执行成功！"));
}


void CConfigDlg::OnBnClickedOk()
{
	// TODO: Add your control notification handler code here
	CString str;
	CString file(_T(".\\config.ini"));

	((CEdit *)(GetDlgItem(IDC_INITTAGKEY)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_SPEC_COMMAND"),_T("INITTAG_PASSWORD"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT1)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_SPEC_COMMAND"),_T("WRITE_SPEC_TID_MEMBANK"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT5)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_SPEC_COMMAND"),_T("WRITE_SPEC_TID_PTR"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT6)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_SPEC_COMMAND"),_T("WRITE_SPEC_TID_PASSWORD"),str,file);
	((CEdit *)(GetDlgItem(IDC_EDIT7)))->GetWindowTextW(str);
	::WritePrivateProfileString(_T("GB_SPEC_COMMAND"),_T("WRITE_SPEC_TID_DATA"),str,file);
	CDialogEx::OnOK();
}
