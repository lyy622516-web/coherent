#pragma once
#include "afxwin.h"
#include "afxcmn.h"
#include "resource.h"
// CDlg6C dialog

class CDlgFDM : public CDialogEx
{
    DECLARE_DYNAMIC(CDlgFDM)

public:
    CDlgFDM(CWnd *pParent = NULL); // standard constructor
    virtual ~CDlgFDM();

    // Dialog Data
    enum
    {
        IDD = IDD_MAIN_FDM,
    };

protected:
    virtual void DoDataExchange(CDataExchange *pDX); // DDX/DDV support

    DECLARE_MESSAGE_MAP()
public:
    virtual BOOL OnInitDialog();

    CListBox m_mainList;
    CListCtrl m_mainListCtrl;

    void insertString(CString str);
    void UpdateComboNum(UINT ctrlid, int count);
    int maxTagnum(int rate);

    afx_msg void OnBnClickedInit();
    afx_msg void OnBnClickedClearInfo();
    afx_msg void OnBnClickedClearList();

    afx_msg void OnBnClickedInvtoryOrStop();

    
    CString mStrSCTaginfo;
    CString mStrPRTaginfo;
    void UpdateCtrlList();
    afx_msg void OnBnClickedButtonSCTag();
    afx_msg void OnBnClickedButtonPRTag();
    afx_msg void OnBnClicked_Config();
    afx_msg void OnBnClicked_Sleep();

    afx_msg void OnBnClickedExpand();
    CRect rectLarge;
    CRect rectSmall;

    afx_msg void OnBnClickedOk();
    HICON m_hIcon1;

    afx_msg void OnBnClickedRead();
    afx_msg void OnBnClickedWrite();

    /**
    afx_msg void OnCbnSelchangeCombo3();
    afx_msg void OnSelchangeCombo5();
    afx_msg void OnCbnSelchangePermamem();
    /**/
    CString m_lockPayload;
    CString m_permalockMask;
    CString m_writeData;

    static UINT InventoryTagThread(LPVOID pParam);
    static bool invFlag;

    afx_msg void OnCbnSelchangeComboScrate();
    afx_msg void OnCbnSelchangeComboPrnum();

    class Epcdata
    {
    public:
        int len;
        __int8 EPC[65];
        __int8 CRC[2];
        CString strEPC;
        CString strCRC;
        bool bCFG;
        bool bSleep;
        bool bShow;
		int count;
		int rowidx;
    };
    afx_msg void OnBnClickedBlockerase();
};
