#if !defined(AFX_SMCPSOCKET_H__8BE96D4B_0BD7_41A8_A817_2342FBC147D6__INCLUDED_)
#define AFX_SMCPSOCKET_H__8BE96D4B_0BD7_41A8_A817_2342FBC147D6__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "os_fifo.h"

class CListenSocket;

/////////////////////////////////////////////////////////////////////////////
// CClientSocket command target


#define PACKET_BUFFER_SIZE	4096

class CClientSocket : public CAsyncSocket
{
// Attributes
public:

// Operations
public:
	CClientSocket();
	virtual ~CClientSocket();

    BOOL    m_bConnect;
    char    m_IpAddr[32];
    int     m_rxPort;
    int     m_txPort;
    int     m_opMode; /* 0: line단위 mdp 수신 모드, 1: bulk단위 mdp 수신모드 */

    OS_PIPE m_fifo;
    
    void    printf (char *fmt,...);
    void    setOpMode (int opMode);

// Overrides
public:
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CClientSocket)
	public:
	virtual void OnClose(int nErrorCode);
	virtual void OnReceive(int nErrorCode);
    virtual void OnConnect(int nErrorCode);
    virtual void Close (void);
	//}}AFX_VIRTUAL

	// Generated message map functions
	//{{AFX_MSG(CClientSocket)
		// NOTE - the ClassWizard will add and remove member functions here.
	//}}AFX_MSG

// Implementation
protected:
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SMCPSOCKET_H__8BE96D4B_0BD7_41A8_A817_2342FBC147D6__INCLUDED_)
