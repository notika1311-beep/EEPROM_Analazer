// DlgTcpServerInfo.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgTcpServerInfo.h"
#include "r2ddlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

// IPV6 TCP Socket
int m_ipv6 = 0;
int m_ipv6_enable = 1;

/////////////////////////////////////////////////////////////////////////////
// CDlgTcpServerInfo dialog

extern CR2DDlg *pMainDlg;

CDlgTcpServerInfo::CDlgTcpServerInfo(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgTcpServerInfo::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgTcpServerInfo)
	m_ipAddr = _T("192.168.70.231");
	m_portNo = 61234;
	//}}AFX_DATA_INIT
}


void CDlgTcpServerInfo::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgTcpServerInfo)
	DDX_Text(pDX, IDC_EDIT_IP_ADDR, m_ipAddr);
	DDX_Text(pDX, IDC_EDIT_PORT_NO, m_portNo);
	DDV_MinMaxInt(pDX, m_portNo, 0, 65536);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgTcpServerInfo, CDialog)
	//{{AFX_MSG_MAP(CDlgTcpServerInfo)
	//}}AFX_MSG_MAP
	ON_BN_CLICKED(IDOK, &CDlgTcpServerInfo::OnBnClickedOk)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgTcpServerInfo message handlers

BOOL CDlgTcpServerInfo::OnInitDialog() 
{
	CDialog::OnInitDialog();

	UpdateData(TRUE);
	if (m_ipAddr.Find(':') != 0xffffffff)
	{ 
		//AfxMessageBox("IPV6");
		m_ipv6 = true;
		m_ipv6_enable = true;
	}
	else
	{
		//AfxMessageBox("IPV4");
		m_ipv6 = false;
	}
	//pMainDlg->m_tcpSvrIpAddr = m_ipAddr;
	//pMainDlg->m_tcpSvrPortNo = m_portNo;

	m_ipAddr = pMainDlg->m_tcpSvrIpAddr;
	m_portNo = pMainDlg->m_tcpSvrPortNo;

    UpdateData (FALSE);
    
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgTcpServerInfo::OnOK() 
{
    UpdateData (TRUE);
    pMainDlg->m_tcpSvrIpAddr = m_ipAddr;
    pMainDlg->m_tcpSvrPortNo = m_portNo;
	
	CDialog::OnOK();
}


void CDlgTcpServerInfo::OnBnClickedOk()
{
	UpdateData(TRUE);

	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	if (m_ipAddr.Find(':') != 0xffffffff)
	{
		//AfxMessageBox("IPV6");
		//AfxMessageBox(m_ipAddr);
		m_ipv6 = true;
		m_ipv6_enable = true;
	}
	else
	{
		//AfxMessageBox("IPV4");
		//AfxMessageBox(m_ipAddr);
		m_ipv6 = false;
	}

	pMainDlg->m_tcpSvrIpAddr = m_ipAddr;
	pMainDlg->m_tcpSvrPortNo = m_portNo;

	CDialog::OnOK();
}
