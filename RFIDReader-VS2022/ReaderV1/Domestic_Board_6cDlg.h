
// Domestic_Board_6cDlg.h : header file
//

#pragma once


// CDomestic_Board_6cDlg dialog
class CDomestic_Board_6cDlg : public CDialogEx
{
// Construction
public:
	CDomestic_Board_6cDlg(CWnd* pParent = NULL);	// standard constructor

// Dialog Data
	enum { IDD = IDD_SELPROT };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support


// Implementation
protected:
	HICON m_hIcon;

	// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnBnClickedButton1();
	HICON m_hIcon1;
	afx_msg void OnBnClickedOk();
};
