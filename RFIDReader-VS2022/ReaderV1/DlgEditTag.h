#pragma once

// DlgEditTag 对话框
#include <map>
#include "DlgFDM.h"

class DlgEditTag : public CDialog
{
    DECLARE_DYNAMIC(DlgEditTag)

public:
    DlgEditTag(int tagnum, std::map<CString, CDlgFDM::Epcdata> *pEPCs, CWnd *pParent = nullptr); // 标准构造函数
    virtual ~DlgEditTag();

    void SetShowBitinfo(bool val) { mbShowBitinfo = val; };

    CString GetTagInfos();
    

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum
    {
        IDD = IDD_DIALOG_EDITTAG
    };
#endif
    virtual BOOL OnInitDialog();
    afx_msg void OnBnClickedOk();
    afx_msg void OnCbnSelchangeComboEpc1();
    afx_msg void OnCbnSelchangeComboEpc2();
    afx_msg void OnCbnSelchangeComboEpc3();
    afx_msg void OnCbnSelchangeComboEpc4();
    afx_msg void OnCbnSelchangeComboEpc5();
    afx_msg void OnCbnSelchangeComboEpc6();
    afx_msg void OnCbnSelchangeComboEpc7();
    afx_msg void OnCbnSelchangeComboEpc8();

    CString mTags[8];

protected:

    CString getInfo(UINT ctrlidEPC, UINT comboxtag, UINT ctrlinfo);
    virtual void DoDataExchange(CDataExchange *pDX); // DDX/DDV 支持
    int mTagnum;
    bool mbShowBitinfo;
    std::map<CString, CDlgFDM::Epcdata> *mpEPCs;
    DECLARE_MESSAGE_MAP()
};
