// DlgEditTag.cpp: 实现文件
//

#include "stdafx.h"
#include "DlgEditTag.h"
#include "afxdialogex.h"
#include "resource.h"
#include "commonfunctions.h"

struct IDCsTag
{
    UINT id_static;
    UINT id_epc;
    UINT id_combox;
    UINT id_info;
};

IDCsTag _idtags[8]{
    {IDC_STATIC_TAG1, IDC_COMBO_EPC1, IDC_COMBO_TAG1, IDC_STATIC_INFO1},
    {IDC_STATIC_TAG2, IDC_COMBO_EPC2, IDC_COMBO_TAG2, IDC_STATIC_INFO2},
    {IDC_STATIC_TAG3, IDC_COMBO_EPC3, IDC_COMBO_TAG3, IDC_STATIC_INFO3},
    {IDC_STATIC_TAG4, IDC_COMBO_EPC4, IDC_COMBO_TAG4, IDC_STATIC_INFO4},
    {IDC_STATIC_TAG5, IDC_COMBO_EPC5, IDC_COMBO_TAG5, IDC_STATIC_INFO5},
    {IDC_STATIC_TAG6, IDC_COMBO_EPC6, IDC_COMBO_TAG6, IDC_STATIC_INFO6},
    {IDC_STATIC_TAG7, IDC_COMBO_EPC7, IDC_COMBO_TAG7, IDC_STATIC_INFO7},
    {IDC_STATIC_TAG8, IDC_COMBO_EPC8, IDC_COMBO_TAG8, IDC_STATIC_INFO8},
};

// DlgEditTag 对话框

IMPLEMENT_DYNAMIC(DlgEditTag, CDialog)

DlgEditTag::DlgEditTag(int tagnum, std::map<CString, CDlgFDM::Epcdata> *pmap, CWnd *pParent /* = nullptr*/)
    : CDialog(IDD_DIALOG_EDITTAG, pParent),
      mTagnum(tagnum),
      mpEPCs(pmap)
{
    if (mTagnum == 0)
    {
        mTagnum = 8;
    }
}

DlgEditTag::~DlgEditTag()
{
}

CString DlgEditTag::GetTagInfos()
{
    CString ret;
    for (int i = 0; i < mTagnum; ++i)
    {
        ret += mTags[i];
    }

    return ret;
}

CString DlgEditTag::getInfo(UINT ctrlidEPC, UINT comboxtag, UINT ctrlinfo)
{
    CString strSelectedText, strout(_T(""));
    ((CComboBox *)(GetDlgItem(ctrlidEPC)))->GetWindowText(strSelectedText);

    std::map<CString, CDlgFDM::Epcdata>::iterator it = mpEPCs->find(strSelectedText);
    if (it != mpEPCs->end())
    {
        __int8 data = (it->second.CRC[1]) ^ (it->second.EPC[it->second.len - 1]);
        CString strinfo = INT8U2HexString(data);
        ((CStatic *)(GetDlgItem(ctrlinfo)))->SetWindowText(strinfo);
        __int8 bitinfo = ((CComboBox *)GetDlgItem(comboxtag))->GetCurSel();
        if (mbShowBitinfo)
        {
            strout = INT8U2HexString(bitinfo) + strinfo;
        }
        else
        {
            strout = strinfo;
            it->second.bSleep = true;
        }
        
    }
    else
    {
        ((CStatic *)(GetDlgItem(ctrlinfo)))->SetWindowText(strout);
    }
    return strout;
}

void DlgEditTag::DoDataExchange(CDataExchange *pDX)
{
    CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(DlgEditTag, CDialog)
ON_BN_CLICKED(IDOK, &DlgEditTag::OnBnClickedOk)
ON_CBN_SELCHANGE(IDC_COMBO_EPC1, &DlgEditTag::OnCbnSelchangeComboEpc1)
ON_CBN_SELCHANGE(IDC_COMBO_EPC2, &DlgEditTag::OnCbnSelchangeComboEpc2)
ON_CBN_SELCHANGE(IDC_COMBO_EPC3, &DlgEditTag::OnCbnSelchangeComboEpc3)
ON_CBN_SELCHANGE(IDC_COMBO_EPC4, &DlgEditTag::OnCbnSelchangeComboEpc4)
ON_CBN_SELCHANGE(IDC_COMBO_EPC5, &DlgEditTag::OnCbnSelchangeComboEpc5)
ON_CBN_SELCHANGE(IDC_COMBO_EPC6, &DlgEditTag::OnCbnSelchangeComboEpc6)
ON_CBN_SELCHANGE(IDC_COMBO_EPC7, &DlgEditTag::OnCbnSelchangeComboEpc7)
ON_CBN_SELCHANGE(IDC_COMBO_EPC8, &DlgEditTag::OnCbnSelchangeComboEpc8)
END_MESSAGE_MAP()

// DlgEditTag 消息处理程序

BOOL DlgEditTag::OnInitDialog()
{
    const CString data[8] = {
        _T("000"),
        _T("001"),
        _T("010"),
        _T("011"),
        _T("100"),
        _T("101"),
        _T("110"),
        _T("111"),
    };

    for (auto ids : _idtags)
    {
        for (int i = 7; i >= 0; i--)
        {
            ((CComboBox *)(GetDlgItem(ids.id_combox)))->InsertString(0, data[i]);
        }
        ((CComboBox *)(GetDlgItem(ids.id_combox)))->SetCurSel(0);
        std::map<CString, CDlgFDM::Epcdata>::iterator it = mpEPCs->begin();
        for (auto data : *mpEPCs)
        {
            ((CComboBox *)(GetDlgItem(ids.id_epc)))->InsertString(0, data.second.strEPC);
        }
    }

    for (auto ids : _idtags)
    {
        GetDlgItem(ids.id_static)->ShowWindow(FALSE);
        GetDlgItem(ids.id_epc)->ShowWindow(FALSE);
        GetDlgItem(ids.id_combox)->ShowWindow(FALSE);
        GetDlgItem(ids.id_info)->ShowWindow(FALSE);
    }

    if (!mbShowBitinfo)
    {
        GetDlgItem(IDC_STATIC_COL2)->ShowWindow(FALSE);
    }

    for (int i = 0; i < mTagnum; ++i)
    {
        GetDlgItem(_idtags[i].id_static)->ShowWindow(TRUE);
        GetDlgItem(_idtags[i].id_epc)->ShowWindow(TRUE);
        if (mbShowBitinfo)
        {
            GetDlgItem(_idtags[i].id_combox)->ShowWindow(TRUE);
        }
        GetDlgItem(_idtags[i].id_info)->ShowWindow(TRUE);
    }
    return TRUE;
}

void DlgEditTag::OnBnClickedOk()
{
    CDialog::OnOK();
}

void DlgEditTag::OnCbnSelchangeComboEpc1() { mTags[0] = getInfo(IDC_COMBO_EPC1, IDC_COMBO_TAG1, IDC_STATIC_INFO1); }
void DlgEditTag::OnCbnSelchangeComboEpc2() { mTags[1] = getInfo(IDC_COMBO_EPC2, IDC_COMBO_TAG2, IDC_STATIC_INFO2); }
void DlgEditTag::OnCbnSelchangeComboEpc3() { mTags[2] = getInfo(IDC_COMBO_EPC3, IDC_COMBO_TAG3, IDC_STATIC_INFO3); }
void DlgEditTag::OnCbnSelchangeComboEpc4() { mTags[3] = getInfo(IDC_COMBO_EPC4, IDC_COMBO_TAG4, IDC_STATIC_INFO4); }
void DlgEditTag::OnCbnSelchangeComboEpc5() { mTags[4] = getInfo(IDC_COMBO_EPC5, IDC_COMBO_TAG5, IDC_STATIC_INFO5); }
void DlgEditTag::OnCbnSelchangeComboEpc6() { mTags[5] = getInfo(IDC_COMBO_EPC6, IDC_COMBO_TAG6, IDC_STATIC_INFO6); }
void DlgEditTag::OnCbnSelchangeComboEpc7() { mTags[6] = getInfo(IDC_COMBO_EPC7, IDC_COMBO_TAG7, IDC_STATIC_INFO7); }
void DlgEditTag::OnCbnSelchangeComboEpc8() { mTags[7] = getInfo(IDC_COMBO_EPC8, IDC_COMBO_TAG8, IDC_STATIC_INFO8); }
