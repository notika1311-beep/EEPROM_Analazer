// Xmodem.cpp: implementation of the CXmodem class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "R2D.h"
#include "Xmodem.h"
#include "mmsystem.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
extern CR2DDlg *pMainDlg;

CXmodem::CXmodem()
{
    m_fwSize = 0;
    m_pFwBuff = NULL;
    m_hThread = NULL;
    m_xmodemCmd[0] = 0;
}

CXmodem::~CXmodem()
{
    if (m_hThread)
    {
        DWORD dwExitCode;
        
        GetExitCodeThread (m_hThread->m_hThread, &dwExitCode);
        if (dwExitCode == STILL_ACTIVE)
        {            
            TerminateThread (m_hThread->m_hThread, dwExitCode);
        }
        m_hThread = NULL;
    }
}

void CXmodem::StartFirmwareDownload (char *xmodemCmd, UINT8 *buff, UINT8 *buff2, UINT32 size, UINT32 size2)
{
    m_fwSize = size;
    m_pFwBuff = buff;
    m_fwSize2 = size2;
    m_pFwBuff2 = buff2;
    strcpy (m_xmodemCmd, xmodemCmd);
    pMainDlg->m_dlgProgress.m_progress.SetPos (0);
    m_hThread = AfxBeginThread (XmodemThread, this, THREAD_PRIORITY_NORMAL);
}

BOOL CXmodem::WaitByte (UINT8 code, UINT32 timeOut)
{
	UINT32 preTime = timeGetTime();
	UINT8  data[1500];

	while (1)
	{
		if (pMainDlg->m_sockRemote.m_bConnect)
		{
			int		noOfRead = 1500;
			memset(data, 0x00, noOfRead);

			os_pipe_receive(&pMainDlg->m_fifo, &data[0], (UINT32*)&noOfRead);

			for (int i = 0; i < noOfRead; i++)
			{
				if (data[i] == code)
				{
					return TRUE;
				}
			}

			if (timeGetTime() - preTime > timeOut)
			{
				return FALSE;
			}

		}
		else
		{
			if (pMainDlg->m_comm.ReadByte(&data[0]))
			{
				if (data[0] == code)	return TRUE;
			}
			if (timeGetTime() - preTime > timeOut)
			{
				return FALSE;
			}
		}
		Sleep (1); // Sleep (10);
	}
    return FALSE;
}

BOOL CXmodem::WaitString (char *str, UINT32 timeOut)
{
	UINT32 preTime = timeGetTime();
	UINT8  data;
    char   buff[1500];
    UINT32 ptr = 0, i;

    memset (buff, 0x00, sizeof (buff));
    
	while (ptr < 1500)
	{

		if (pMainDlg->m_sockRemote.m_bConnect)
		{
			int		noOfRead;
			noOfRead = 1; //sizeof(buff);
			os_pipe_receive(&pMainDlg->m_fifo, &buff[ptr++], (UINT32*)&noOfRead);
			for (i = 0; i < ptr; i++)
			{
				if (!strcmp(str, &buff[i]))
				{
					return TRUE;
				}
			}
		}
		else
		{
			if (pMainDlg->m_comm.ReadByte(&data))
			{
				buff[ptr++] = data;
				for (i = 0; i < ptr; i++)
				{
					if (!strcmp(str, &buff[i]))
					{
						return TRUE;
					}
				}
			}
		}

		if (timeGetTime() - preTime > timeOut)
		{
			return FALSE;
		}
 
		Sleep (1);
	}
    return FALSE;
}


UINT16 CXmodem::CalcCRC16 (UINT8 *data, UINT32 size)
{
	UINT16 crc = 0;

	while (size--)
	{
		crc  = (UINT8)(crc >> 8) | (crc << 8);
		crc ^= *data++;
		crc ^= (UINT8)(crc & 0xff) >> 4;
		crc ^= (crc << 8) << 4;			
		crc ^= ((crc & 0xff) << 4) << 1;	
	}
    
	return crc;
}

UINT CXmodem::XmodemThread (LPVOID param)
{
    CXmodem *pX = (CXmodem*)param;
    
    pX->XModemMain ();
    
    return 0;
}

void CXmodem::XModemMain (void)
{
	UINT32	remSize = m_fwSize;
	UINT8	blkNo = 1;
	UINT8	*pData = m_pFwBuff;
	UINT32	percent, prePer = 0;
	UINT16  crc;
    UINT32  loop = 1;
    UINT8   buff[1024+32], *ptr;
    UINT32  pTime, cTime;
    UINT8   error = 0, retry = 0;
    UINT32  xfer_rate = 3686400;
    
    if (!m_pFwBuff)
    {        
        pMainDlg->m_dlgProgress.m_progress.SetPos (100);
        AfxMessageBox ("Firmware is NULL !!");
        return;
    }

    pMainDlg->m_bXmodemRun = TRUE;
    pMainDlg->m_dlgProgress.ShowWindow (SW_SHOW);
    pMainDlg->m_dlgProgress.m_progress.SetPos (0);
    pMainDlg->m_dlgProgress.SetInfoString ("Firmware Download Start !!\n");
    pMainDlg->m_comm.StopMonitoring ();
    
    //Sleep (100);

    goto try_xfer; // warning C4102: 'try_xfer': unreferenced label
try_xfer:

    if (!pMainDlg->m_bFwUpNoPreset && !pMainDlg->m_bFwUpLteRfic)
    {
        #define FDP_OFF "debug fdp mask 80000000"    
        pMainDlg->SendString (FDP_OFF, sizeof(FDP_OFF)-1);
        Sleep (100);

       // #define FLASH_DELAY_1 "flash xdelay 1"
       // pMainDlg->SendString (FLASH_DELAY_1, sizeof(FLASH_DELAY_1)-1);    

        //Sleep (100);

        if (pMainDlg->m_comm.m_baudrate > xfer_rate)
        {
            CString cmd;
            cmd.Format(_T("uart baud %u"), xfer_rate); //#define UART_BAUDRATE_3M "uart baud 3686400"
            pMainDlg->SendString ((char *)(LPCTSTR)cmd, cmd.GetLength()); //(UART_BAUDRATE_3M, sizeof (UART_BAUDRATE_3M)-1);
            Sleep (200);
            pMainDlg->m_comm.SetCommPort (xfer_rate, 1);
            Sleep (200);
        }
    }

    if (!pMainDlg->m_bFwUpLteRfic)
    {
        #define FLASH_XMODEM "flash xmodem"
        if (!m_xmodemCmd[0])
        {
            strcpy (m_xmodemCmd, FLASH_XMODEM);
        }
        pMainDlg->SendString (m_xmodemCmd, strlen (m_xmodemCmd));
    }
    else
    {
        #define IMGL_SEL_DAT        "imgdl select data 3ffc0000"
        #define FLASH_XMODEM_LTE    "imgdl xmodem"
        pMainDlg->SendString (IMGL_SEL_DAT, sizeof(IMGL_SEL_DAT)-1);    
        pMainDlg->SendString (FLASH_XMODEM_LTE, sizeof(FLASH_XMODEM_LTE)-1); 
        loop = 2;
    }


    while (loop--)      
    {        
        Sleep (200); // Sleep (2000);
        pMainDlg->m_comm.Flush ();    

    	if (!WaitString ("C", 2000)) // if (!WaitString ("CC", 2000))
    	{
    		pMainDlg->m_dlgProgress.SetInfoString ("Target No Respond !!\n");
    		error = 0xA0;
    		goto complete;
    	}              

        pMainDlg->m_comm.Flush ();      

        pTime = timeGetTime ();

		do
		{
			ptr = buff;

			/* for sync delay */
			//pMainDlg->m_comm.WriteBYTE (XMODEM_STX);
			*ptr++ = XMODEM_STX;
			*ptr++ = blkNo;
			*ptr++ = ~blkNo;

			crc = CalcCRC16(pData, XMODEM_PACKET_SIZE);
			memcpy(ptr, pData, XMODEM_PACKET_SIZE);
			ptr += XMODEM_PACKET_SIZE;

			if (remSize > XMODEM_PACKET_SIZE)
			{
				pData += XMODEM_PACKET_SIZE;
				remSize -= XMODEM_PACKET_SIZE;
			}
			else
			{
				remSize = 0;
			}

			*ptr++ = crc >> 8;
			*ptr++ = crc & 0xFF;

			{
				pMainDlg->m_comm.WriteDataNoDelay(buff, ptr - buff);
				//os_pipe_reset(&pMainDlg->m_fifo);

				if (!WaitByte(XMODEM_ACK, 5000))
				{
					pMainDlg->m_dlgProgress.SetInfoString("Timeout Error.. No ACK1 !!\n");
					error = 0xA1;
					goto complete;
				}
			}

    		percent = (UINT32)(((m_fwSize - remSize) * 100 / m_fwSize));
            cTime = timeGetTime ();
            
    		if (prePer != percent && cTime - pTime > 200)
    		{
                CString str;
                str.Format ("Processing percent = %d\n", percent);
                pMainDlg->m_dlgProgress.SetInfoString (str);
    			pMainDlg->m_dlgProgress.m_progress.SetPos (percent);
    			prePer = percent;
                pTime = cTime;
    		}

    		blkNo++;
    	}
    	while (remSize > 0);
    	
		pMainDlg->m_comm.Flush ();
		pMainDlg->m_comm.WriteBYTE (XMODEM_EOT);

		if (WaitByte (XMODEM_ACK, 1000)) // if (WaitByte (XMODEM_ACK, 10000))
		{
            pMainDlg->m_dlgProgress.SetInfoString ("Firmware download complete !!\n");
		}
        else
        {
			pMainDlg->m_dlgProgress.SetInfoString ("Timeout Error.. No ACK2 !!\n");
			error = 0xA2;
		}        
        
        if (pMainDlg->m_bFwUpLteRfic)
        {
            #define IMGL_SEL_TEXT       "imgdl select text 40000000"
            pMainDlg->SendString (IMGL_SEL_TEXT, sizeof(IMGL_SEL_TEXT)-1);    
            pMainDlg->SendString (FLASH_XMODEM_LTE, sizeof(FLASH_XMODEM_LTE)-1); 

            m_fwSize = m_fwSize2; 
        	remSize = m_fwSize2;
        	pData   = m_pFwBuff2;   
            blkNo   = 1;        	
            prePer  = 0;
        }
    }

complete:
    if (blkNo == 1 && error == 0xA1 && retry == 0)
    {
        memset(buff, XMODEM_CAN, 4);
        memset(&buff[4], ' ', 16);
        buff[20] = '\r';
        pMainDlg->m_comm.WriteDataNoDelay(buff, 21); // dummy data to clear

#if 0 // block temporarily because of not working with eflash protection
        Sleep(200);
        retry++;
        loop++;
		remSize = m_fwSize;
        pData = m_pFwBuff;
        xfer_rate /= 2;
        pMainDlg->m_dlgProgress.SetInfoString ("Firmware Download Retry !!\n");
        Sleep(300);
        goto try_xfer;
#endif
    }

    pMainDlg->m_dlgProgress.m_progress.SetPos (100);    
    free (m_pFwBuff);
    m_pFwBuff = NULL;

    if (m_pFwBuff2) 
    {
        free (m_pFwBuff2);
        m_pFwBuff2 = NULL;    
    }

    if (!pMainDlg->m_bFwUpNoPreset && !pMainDlg->m_bFwUpLteRfic)
    {    
        if (pMainDlg->m_comm.m_baudrate > xfer_rate)
        {
			Sleep(300);
            pMainDlg->OnSelchangeCboSpeed ();
        }
#if defined(INC_FDP_MASK) // [LV]FDP
        Sleep(200);
        pMainDlg->SetFdpMask ();
#endif
    }
    pMainDlg->m_comm.StartMonitoring (OM_DM, pMainDlg->m_comMode);    
    
    pMainDlg->m_dlgProgress.SetInfoString ("");
    pMainDlg->m_dlgProgress.ShowWindow (SW_HIDE);
    pMainDlg->m_bXmodemRun = FALSE;
    m_hThread = NULL;
}

