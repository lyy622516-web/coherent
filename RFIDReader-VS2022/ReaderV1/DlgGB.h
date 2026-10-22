#pragma once
#include "afxcmn.h"
#include "afxwin.h"


// CDlgGB dialog

class CDlgGB : public CDialogEx
{
	DECLARE_DYNAMIC(CDlgGB)

public:
	CDlgGB(CWnd* pParent = NULL);   // standard constructor
	virtual ~CDlgGB();

// Dialog Data
	enum { IDD = IDD_DIALOG3 };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
public:
	virtual BOOL OnInitDialog();
	HICON m_hIcon1;
	afx_msg void OnBnClickedInitreader();
	afx_msg void OnBnClickedGbinventory();
	CListCtrl m_mainListCtrl;
	CEdit m_queryCount;
	int m_queryCount1;
	void insertString(CString str);
	CListBox m_mainList;
	afx_msg void OnBnClickedGbstopinv();
	afx_msg void OnBnClickedGbread();
	afx_msg void OnBnClickedGbwrite();
	afx_msg void OnBnClickedGberase();
	afx_msg void OnBnClickedGblock();
	afx_msg void OnBnClickedGbkill();
	afx_msg void OnBnClickedOk();
	afx_msg void OnBnClickedInittag();
};
