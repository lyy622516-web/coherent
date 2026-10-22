
// Domestic_Board_6cDlg.cpp : implementation file
//

#include "stdafx.h"
#include "Domestic_Board_6c.h"
#include "commonfunctions.h"
#include "Domestic_Board_6cDlg.h"
#include "afxdialogex.h"
#include "Dlg6C.h"
#include "DlgGB.h"
#include "DlgFDM.h"
#include "..\Domestic_BoardDLL\Domestic_BoardDll.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#define VERSION "国产超高频RFID读写器-1.2.13"

class CAboutDlg : public CDialogEx
{
public:
    CAboutDlg();
    enum
    {
        IDD = IDD_ABOUTBOX
    };

protected:
    virtual void DoDataExchange(CDataExchange *pDX);

protected:
    DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(CAboutDlg::IDD)
{
}

void CAboutDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()

CDomestic_Board_6cDlg::CDomestic_Board_6cDlg(CWnd *pParent /*=NULL*/)
    : CDialogEx(CDomestic_Board_6cDlg::IDD, pParent)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CDomestic_Board_6cDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CDomestic_Board_6cDlg, CDialogEx)
ON_WM_SYSCOMMAND()
ON_WM_PAINT()
ON_WM_QUERYDRAGICON()
ON_BN_CLICKED(IDC_BUTTON1, &CDomestic_Board_6cDlg::OnBnClickedButton1)
ON_BN_CLICKED(IDOK, &CDomestic_Board_6cDlg::OnBnClickedOk)
END_MESSAGE_MAP()

// CDomestic_Board_6cDlg message handlers

BOOL CDomestic_Board_6cDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    // Add "About..." menu item to system menu.

    // IDM_ABOUTBOX must be in the system command range.
    ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
    ASSERT(IDM_ABOUTBOX < 0xF000);

    CMenu *pSysMenu = GetSystemMenu(FALSE);
    if (pSysMenu != NULL)
    {
        BOOL bNameValid;
        CString strAboutMenu;
        bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
        ASSERT(bNameValid);
        if (!strAboutMenu.IsEmpty())
        {
            pSysMenu->AppendMenu(MF_SEPARATOR);
            pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
        }
    }

    // Set the icon for this dialog.  The framework does this automatically
    //  when the application's main window is not a dialog
    m_hIcon1 = AfxGetApp()->LoadIcon(IDI_ICON1);

    SetIcon(m_hIcon1, TRUE);  // Set big icon
    SetIcon(m_hIcon1, FALSE); // Set small icon
    SetWindowText(_T(VERSION));
    // TODO: Add extra initialization here
    for (int i = DevTypeNum - 1; i >= 0; --i)
    {
        ((CComboBox *)(GetDlgItem(IDC_COMBO1)))->InsertString(0, STDSTR2CSTR(DevTypeNames[i]));
    }

    CFileFind filefind;
    CString file(_T(".\\config.ini")), strTemp;

    ::GetPrivateProfileString(_T("PROT_SELECT"), _T("PORT_FLAG"), _T("1"), strTemp.GetBuffer(16), 16, file);
    // 将这些信息写入INI文件中,程序初始化时再读入.
    strTemp.ReleaseBuffer();
    if (strTemp == _T("1"))
        ((CComboBox *)(GetDlgItem(IDC_COMBO1)))->SetCurSel(0);
    else
        ((CComboBox *)(GetDlgItem(IDC_COMBO1)))->SetCurSel(1);
    return TRUE; // return TRUE  unless you set the focus to a control
}

void CDomestic_Board_6cDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    if ((nID & 0xFFF0) == IDM_ABOUTBOX)
    {
        CAboutDlg dlgAbout;
        dlgAbout.DoModal();
    }
    else
    {
        CDialogEx::OnSysCommand(nID, lParam);
    }
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CDomestic_Board_6cDlg::OnPaint()
{
    if (IsIconic())
    {
        CPaintDC dc(this); // device context for painting

        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

        // Center icon in client rectangle
        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;

        // Draw the icon
        dc.DrawIcon(x, y, m_hIcon);
    }
    else
    {
        CDialogEx::OnPaint();
    }
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CDomestic_Board_6cDlg::OnQueryDragIcon()
{
    return static_cast<HCURSOR>(m_hIcon);
}

void CDomestic_Board_6cDlg::OnBnClickedButton1()
{
    // TODO: Add your control notification handler code here
    CString str;
    ((CComboBox *)(GetDlgItem(IDC_COMBO1)))->GetWindowTextW(str);
    if (str == STDSTR2CSTR(DEVTYPE_NAME1))
    {
        CDlg6C dlg;
        dlg.DoModal();
    }
    else if (str == STDSTR2CSTR(DEVTYPE_NAME2))
    {
        CDlgGB dlg;
        dlg.DoModal();
    }
    else if (str == STDSTR2CSTR(DEVTYPE_NAME3))
    {
        CDlgFDM dlg;
        dlg.DoModal();
    }
}

void CDomestic_Board_6cDlg::OnBnClickedOk()
{
    // TODO: Add your control notification handler code here
    UpdateData(true);
    CString file(_T(".\\config.ini")), str;
    /*************************保存初始化读写器命令参数************************/
    ((CComboBox *)(GetDlgItem(IDC_COMBO1)))->GetWindowTextW(str);
    if (str == STDSTR2CSTR(DEVTYPE_NAME1))
        ::WritePrivateProfileString(_T("PROT_SELECT"), _T("PORT_FLAG"), _T("1"), file);
    else if (str == STDSTR2CSTR(DEVTYPE_NAME2))
        ::WritePrivateProfileString(_T("PROT_SELECT"), _T("PORT_FLAG"), _T("2"), file);
    else if (str == STDSTR2CSTR(DEVTYPE_NAME3))
        ::WritePrivateProfileString(_T("PROT_SELECT"), _T("PORT_FLAG"), _T("3"), file);

    CDialogEx::OnOK();
}
