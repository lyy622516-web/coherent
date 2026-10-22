#pragma once

//#include<iostream>


// CInitReader dialog
#include "..\Domestic_BoardDLL\Domestic_BoardDll.h"


class CInitReader : public CDialogEx
{
	DECLARE_DYNAMIC(CInitReader)

public:
	CInitReader(int devtype, CWnd* pParent = NULL);   // standard constructor
	virtual ~CInitReader();

// Dialog Data
	enum { IDD = IDD_INITIAL };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
public:
	virtual BOOL OnInitDialog();
	afx_msg void OnBnClickedRunInitCmd();
	afx_msg void OnBnClickedOk();
	HICON m_hIcon1;
	afx_msg void OnBnClickedOpenSerial();
	static bool openFlag1;
	afx_msg void OnBnClickedCloseSerial();
	afx_msg void OnBnClickedOpenSocket();
    afx_msg void OnBnClickedBuildGtrp();
	// 初始化m值
	int m_mvalue;
	// 前向速率
	int m_txrate;
	// 反向速率
	int m_rxrate;
	afx_msg void OnCbnSelchangeCombotx();
	afx_msg void OnCbnSelchangeCombo4();
    afx_msg void OnCbnSelchangeBuildGrp();
	// ASK调制模式
	int m_askmode;
	// VGA增益
	CString m_vga;

private:
	int mDevtype;
    int m_GrpCount;
    FDM_BuildBrp_Cmd mBuildGtpCmd[8];
};
