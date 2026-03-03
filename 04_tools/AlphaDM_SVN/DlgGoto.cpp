// DlgGoto.cpp
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgGoto.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////

extern CR2DDlg *pMainDlg;

// CDlgGoto dialog

IMPLEMENT_DYNAMIC(CDlgGoto, CDialog)

CDlgGoto::CDlgGoto(CWnd* pParent /*=nullptr*/)
    : CDialog(IDD_DLG_GOTO, pParent)
    , m_gotoStr(_T(""))
{
    m_gotoType = GOTO_LINE;
}

CDlgGoto::~CDlgGoto()
{
}

void CDlgGoto::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Text(pDX, IDC_EDIT_GOTO_STR, m_gotoStr);
}

BEGIN_MESSAGE_MAP(CDlgGoto, CDialog)
    ON_BN_CLICKED(IDC_BTN_GOTO_START, &CDlgGoto::OnClickedBtnGotoStart)
    ON_BN_CLICKED(IDC_RDO_GOTO_LINE, &CDlgGoto::OnClickedRdoGotoLine)
    ON_BN_CLICKED(IDC_RDO_GOTO_TIME, &CDlgGoto::OnClickedRdoGotoTime)
    ON_WM_DESTROY()
END_MESSAGE_MAP()

// CDlgGoto message handlers

void CDlgGoto::OnClickedBtnGotoStart()
{
    int             line;

    UpdateData(TRUE);
    if (_T("") == m_gotoStr)
    {
        return;
    }

    switch (m_gotoType)
    {
    case GOTO_LINE:
        line = strtol((LPCTSTR)m_gotoStr, NULL, 10);
        pMainDlg->GotoLine(line);
        break;

    case GOTO_TIME:
        pMainDlg->GotoTime(m_gotoStr);
        break;
    }
}

void CDlgGoto::OnClickedRdoGotoLine()
{
    m_gotoType = GOTO_LINE;
}

void CDlgGoto::OnClickedRdoGotoTime()
{
    m_gotoType = GOTO_TIME;
}

BOOL CDlgGoto::OnInitDialog()
{
    CDialog::OnInitDialog();

    switch (m_gotoType)
    {
    case GOTO_LINE:
        SET_ITEM(IDC_RDO_GOTO_LINE, 1);
        break;
    case GOTO_TIME:
        SET_ITEM(IDC_RDO_GOTO_TIME, 1);
        break;
    }
    GetDlgItem(IDC_EDIT_GOTO_STR)->SetFocus();

    return TRUE;  // return TRUE unless you set the focus to a control
                  // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgGoto::OnCancel()
{
    CDialog::OnCancel();
}

void CDlgGoto::OnDestroy()
{
    GetWindowRect(&pMainDlg->m_wndPosGoto);
    CDialog::OnDestroy();
}

BOOL CDlgGoto::PreTranslateMessage(MSG* pMsg)
{
    switch (pMsg->message)
    {
    case WM_KEYDOWN:
        if (VK_RETURN == pMsg->wParam)
        {
            OnClickedBtnGotoStart();
            return FALSE;
        }
        break;
    }

    return CDialog::PreTranslateMessage(pMsg);
}
