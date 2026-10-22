#pragma once

#include "..\Domestic_BoardDLL\Domestic_BoardDll.h"

// CBuildGroupDlg 对话框

class CBuildGroupDlg : public CDialogEx
{
	DECLARE_DYNAMIC(CBuildGroupDlg)

public:
	CBuildGroupDlg(int grpcount, FDM_BuildBrp_Cmd pCmd[] , CWnd* pParent = nullptr);   // 标准构造函数
	virtual ~CBuildGroupDlg();

    virtual BOOL OnInitDialog();

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_DIALOG_BUILDGRP };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

	DECLARE_MESSAGE_MAP()
    FDM_BuildBrp_Cmd *mpCmd;
    int mGrpCount;
public:
	afx_msg void OnBnClickedOk();
};
