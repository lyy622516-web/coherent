#pragma once
#include "afxwin.h"
#include "afxcmn.h"
#include <map>

// CDlg6C dialog

class CDlg6C : public CDialogEx
{
	DECLARE_DYNAMIC(CDlg6C)

public:
	CDlg6C(CWnd* pParent = NULL);   // standard constructor
	virtual ~CDlg6C();

// Dialog Data
	enum { IDD = IDD_MAIN6C };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
public:
	virtual BOOL OnInitDialog();
	void insertString(CString str);
	CListBox m_mainList;
	afx_msg void OnBnClickedButton4();
	CListCtrl m_mainListCtrl;

	afx_msg void OnBnClickedButton5();
	afx_msg void OnBnClickedButton6();
	afx_msg void OnBnClickedButton7();
	CString m_writeData;
	afx_msg void OnBnClickedButton8();
	afx_msg void OnBnClickedButton9();
	CString m_lockPayload;
	afx_msg void OnBnClickedButton3();
	afx_msg void OnBnClickedOk();
	HICON m_hIcon1;
	afx_msg void OnBnClickedClearInfo();
	afx_msg void OnCbnSelchangeCombo3();
	afx_msg void OnSelchangeCombo5();
	afx_msg void OnBnClickedBlockerase();
	afx_msg void OnBnClickedPermalock();
	CString m_permalockMask;
	afx_msg void OnCbnSelchangePermamem();
	afx_msg void OnBnClickedExpand();
	CRect rectLarge;
	CRect rectSmall;

    static UINT InventoryTagThread(LPVOID pParam);

    static bool invFlag;
};
