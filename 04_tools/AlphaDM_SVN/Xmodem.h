// Xmodem.h: interface for the CXmodem class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_XMODEM_H__745CFFC5_93A2_4679_A36A_793AA3F27DB7__INCLUDED_)
#define AFX_XMODEM_H__745CFFC5_93A2_4679_A36A_793AA3F27DB7__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define XMODEM_PACKET_SIZE		1024
#define XMODEM_SOH				0x01
#define XMODEM_STX				0x02
#define XMODEM_NAK				0x15
#define XMODEM_ACK				0x06
#define XMODEM_EOT				0x04
#define XMODEM_CAN				0x18
#define XMODEM_REQ_SEND			'C'
#define XMODEM_CTRLZ			0x1A

class CXmodem  
{
public:
	CXmodem();
	virtual ~CXmodem();

    static UINT XmodemThread (LPVOID param);
    void    XModemMain (void);
    UINT16  CalcCRC16 (UINT8 *data, UINT32 size);
    BOOL    WaitByte (UINT8 code, UINT32 timeOut);
    BOOL    WaitString (char *str, UINT32 timeOut);
    void    StartFirmwareDownload (char *xmodemCmd, UINT8 *buff, UINT8 *buff2, UINT32 size, UINT32 size2);

    UINT8       *m_pFwBuff;
    UINT8       *m_pFwBuff2;    
    char        m_xmodemCmd[128];
    UINT32      m_fwSize, m_fwSize2;
    CWinThread  *m_hThread;
};

#endif // !defined(AFX_XMODEM_H__745CFFC5_93A2_4679_A36A_793AA3F27DB7__INCLUDED_)
