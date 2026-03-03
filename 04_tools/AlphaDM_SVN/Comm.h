// Comm.h: interface for the CComm class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_COMM_H__1AB652AF_812F_11D5_85EA_0004766ECA78__INCLUDED_)
#define AFX_COMM_H__1AB652AF_812F_11D5_85EA_0004766ECA78__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define IN_BUFFER_SIZE 40960

typedef enum
{
    PM_TEXT,
    PM_BIN
}
PARSE_MODE;

typedef enum
{
    OM_DM,
    OM_TERM
}
OP_MODE;

typedef enum
{
    CM_SERIAL,
    CM_PIPE,
    CM_TCP
}
COM_MODE;

class CComm  
{
public:
    int         m_portnum;
    UINT32      m_baudrate;
	HANDLE	    m_hComm;
	BOOL        m_bThreadFlag;
    COM_MODE    m_comMode;
	HWND	    m_hMessagedWnd;
    PARSE_MODE  m_parseMode;
    BYTE        m_startCode;
	CWinThread *m_thread;
	BYTE	    InQUE[IN_BUFFER_SIZE];
    OP_MODE     m_opMode;
    
	static	UINT WatchCommThread(LPVOID lparam);
    static  void DataProc (char *buff, UINT32 size);
    
public:
	DWORD	m_EOS_position;
	DWORD	m_QueTail;
	BYTE	m_EOS;
	CComm();
	virtual ~CComm();

	bool	PortOpen(int port, int brate);
	void	PortClose(BOOL bSendClose);
	bool	SetCommPort(DWORD Baudrate, DWORD Timeout);
	DWORD 	WriteData(BYTE *data,int len);
	bool	WriteBYTE(BYTE data);
	void	StopMonitoring(void);
	void	StartMonitoring(OP_MODE mode, COM_MODE comMode);
	void	SetEOS(BYTE bEOS);
	void	SetMessagedWnd(HWND hwnd);
	DWORD	GetDataALL(BYTE *data);
	DWORD	GetDataToEOS(BYTE *data);
	DWORD	isInEOS(void);
    void    SetParseMode (PARSE_MODE pm);    
    BOOL    ReadByte (BYTE *data);
    void    Flush (void);
    DWORD   WriteDataNoDelay (BYTE *data,int len);
    bool    ChangeBaudRate (int baud);
    int     GetPortNum();
    UINT32  GetBaudRate();
};

#endif // !defined(AFX_COMM_H__1AB652AF_812F_11D5_85EA_0004766ECA78__INCLUDED_)
