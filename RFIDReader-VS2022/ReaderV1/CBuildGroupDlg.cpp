// CBuildGroupDlg.cpp: 实现文件
//

#include "stdafx.h"
#include "resource.h"
#include "afxdialogex.h"
#include "CBuildGroupDlg.h"

struct BuildGrpIDCs
{
    UINT idcFrq;
    UINT idcPwr;
    UINT idcStn;
    UINT idcAnt;
};

BuildGrpIDCs _idBuildGrp[8]{
    {IDC_COMBO_FRQ1, IDC_COMBO_PWR1, IDC_COMBO_STATIONID1, IDC_COMBO_ANT1},
    {IDC_COMBO_FRQ2, IDC_COMBO_PWR2, IDC_COMBO_STATIONID2, IDC_COMBO_ANT2},
    {IDC_COMBO_FRQ3, IDC_COMBO_PWR3, IDC_COMBO_STATIONID3, IDC_COMBO_ANT3},
    {IDC_COMBO_FRQ4, IDC_COMBO_PWR4, IDC_COMBO_STATIONID4, IDC_COMBO_ANT4},
    {IDC_COMBO_FRQ5, IDC_COMBO_PWR5, IDC_COMBO_STATIONID5, IDC_COMBO_ANT5},
    {IDC_COMBO_FRQ6, IDC_COMBO_PWR6, IDC_COMBO_STATIONID6, IDC_COMBO_ANT6},
    {IDC_COMBO_FRQ7, IDC_COMBO_PWR7, IDC_COMBO_STATIONID7, IDC_COMBO_ANT7},
    {IDC_COMBO_FRQ8, IDC_COMBO_PWR8, IDC_COMBO_STATIONID8, IDC_COMBO_ANT8},
};

// CBuildGroupDlg 对话框

IMPLEMENT_DYNAMIC(CBuildGroupDlg, CDialogEx)

CBuildGroupDlg::CBuildGroupDlg(int grpcount,FDM_BuildBrp_Cmd pCmd[], CWnd *pParent /*=nullptr*/)
    : CDialogEx(IDD_DIALOG_BUILDGRP, pParent),
    mGrpCount(grpcount),
    mpCmd(pCmd)
{
}

CBuildGroupDlg::~CBuildGroupDlg()
{
}

BOOL CBuildGroupDlg::OnInitDialog()
{
    const CString strFrq[20] = {_T("920.125"), _T("920.375"), _T("920.625"), _T("920.875"),
                                _T("921.125"), _T("921.375"), _T("921.625"), _T("921.875"),
                                _T("922.125"), _T("922.375"), _T("922.625"), _T("922.875"),
                                _T("923.125"), _T("923.375"), _T("923.625"), _T("923.875"),
                                _T("924.125"), _T("924.375"), _T("924.625"), _T("924.875")};

    const CString strPwr[11] = {_T("-10"), _T("-9"), _T("-8"), _T("-7"), _T("-6"),
                                _T("-5"), _T("-4"), _T("-3"), _T("-2"), _T("-1"),
                                _T("0")};
    const CString strStn[8] = {
        _T("辅助基站1"),
        _T("辅助基站2"),
        _T("辅助基站3"),
        _T("辅助基站4"),
        _T("辅助基站5"),
        _T("辅助基站6"),
        _T("辅助基站7"),
        _T("辅助基站8"),
    };

    const CString strAnt[4]={_T("天线1"),_T("天线2"),_T("天线3"),_T("天线4")};

    for (auto ids : _idBuildGrp)
    {
        for (int i = 19; i >= 0; i--)
        {
            ((CComboBox *)(GetDlgItem(ids.idcFrq)))->InsertString(0, strFrq[i]);
        }
        for (int i = 10; i >= 0; i--)
        {
            ((CComboBox *)(GetDlgItem(ids.idcPwr)))->InsertString(0, strPwr[i]);
        }
        for (int i = 7; i >= 0; i--)
        {
            ((CComboBox *)(GetDlgItem(ids.idcStn)))->InsertString(0, strStn[i]);
        }
        for (int i = 3; i >= 0; i--)
        {
            ((CComboBox *)(GetDlgItem(ids.idcAnt)))->InsertString(0, strAnt[i]);
        }
    }

    for (auto ids : _idBuildGrp)
    {
        GetDlgItem(ids.idcFrq)->ShowWindow(FALSE);
        GetDlgItem(ids.idcPwr)->ShowWindow(FALSE);
        GetDlgItem(ids.idcStn)->ShowWindow(FALSE);
        GetDlgItem(ids.idcAnt)->ShowWindow(FALSE);
    }

    for (int i = 0; i < mGrpCount; ++i)
    {
        GetDlgItem(_idBuildGrp[i].idcFrq)->ShowWindow(TRUE);
        GetDlgItem(_idBuildGrp[i].idcPwr)->ShowWindow(TRUE);
        GetDlgItem(_idBuildGrp[i].idcStn)->ShowWindow(TRUE);
        GetDlgItem(_idBuildGrp[i].idcAnt)->ShowWindow(TRUE);
    }
    return TRUE;
}

void CBuildGroupDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CBuildGroupDlg, CDialogEx)
    ON_BN_CLICKED(IDOK, &CBuildGroupDlg::OnBnClickedOk)
END_MESSAGE_MAP()

// CBuildGroupDlg 消息处理程序


void CBuildGroupDlg::OnBnClickedOk()
{
    for (int i = 0; i < mGrpCount; ++i)
    {
        mpCmd[i].frq = ((CComboBox*)(GetDlgItem(_idBuildGrp[i].idcFrq)))->GetCurSel();
        mpCmd[i].pwr = ((CComboBox*)(GetDlgItem(_idBuildGrp[i].idcPwr)))->GetCurSel();
        mpCmd[i].stn = ((CComboBox*)(GetDlgItem(_idBuildGrp[i].idcStn)))->GetCurSel();
        mpCmd[i].ant = ((CComboBox*)(GetDlgItem(_idBuildGrp[i].idcAnt)))->GetCurSel();

    }
    CDialogEx::OnOK();
}
