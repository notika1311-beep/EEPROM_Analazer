// SMCPSocket.cpp : implementation file
//

#include "stdafx.h"
#include "ClientSocket.h"
#include "resource.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

extern CR2DDlg *pMainDlg;

/////////////////////////////////////////////////////////////////////////////
// CClientSocket

CClientSocket::CClientSocket()
{
    m_bConnect = FALSE;
    m_opMode = 0;
}

CClientSocket::~CClientSocket()
{

}


// Do not edit the following lines, which are needed by ClassWizard.
#if 0
BEGIN_MESSAGE_MAP(CClientSocket, CAsyncSocket)
	//{{AFX_MSG_MAP(CClientSocket)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()
#endif	// 0

/////////////////////////////////////////////////////////////////////////////
// CClientSocket member functions

void CClientSocket::setOpMode (int opMode)
{ 
    if (opMode == m_opMode) return;
    m_opMode = opMode;    
};

void CClientSocket::Close (void)
{
    CAsyncSocket::Close ();
    OnClose (0);
}

void CClientSocket::OnClose(int nErrorCode) 
{    
    m_bConnect = FALSE;
    
    if (m_opMode == 1)
    {
        pMainDlg->PostMessage (WM_SOCKET_CONTROL, 4, 0);
    }
	CAsyncSocket::OnClose(nErrorCode);
}

void CClientSocket::OnConnect(int nErrorCode) 
{
	BOOL bTrue;

    bTrue = TRUE;
	SetSockOpt (TCP_NODELAY, &bTrue, sizeof(BOOL), IPPROTO_TCP);    
	m_bConnect = TRUE;
	CAsyncSocket::OnConnect(nErrorCode);
}

void CClientSocket::OnReceive(int nErrorCode) 
{
    char buff[4096];
    
	int nRead = Receive (buff, sizeof(buff)-1);

    switch (nRead) 
	{
	case 0:
		Close ();
		break;
		
	case SOCKET_ERROR:
		if (GetLastError() != WSAEWOULDBLOCK) 
	    {
            m_bConnect = FALSE;            
            Close();
        }
		break;

	default:
        if (pMainDlg)
        {
            if (m_opMode == 0)
            {
                UINT32 sz;
                char tbuf[128], *ptr = buff;

                while (nRead)
                {
                    if (nRead > 127)    sz = 127;
                    else                sz = nRead;
                    
                    memcpy (tbuf, ptr, sz);
                    tbuf[sz] = 0;
                    
        		    pMainDlg->AddMdpMsg (tbuf);
                    nRead -= sz;
                    ptr += sz;
                }
            }
            else if (m_opMode == 1)
            {
                if (nRead)
                {
                    os_pipe_send (&pMainDlg->m_fifo, buff, nRead);
                }
            }
        }
        break;
    }

	CAsyncSocket::OnReceive(nErrorCode);
}

void CClientSocket::printf (char *fmt,...)
{    
	va_list             ap;
    char                str[1024];
    int                 size;
	
    va_start(ap, fmt);
	
    size = _vsnprintf(str, sizeof(str)-3, fmt, ap);
    
	Send (str, size);
	
	va_end (ap);
}

