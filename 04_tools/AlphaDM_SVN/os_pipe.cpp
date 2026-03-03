/*--------------------------------------------------------------------------
/	Project name	: ACE WIFI
/	Copyright		: I&C Tech, All rights reserved.
/   File name       : os_pipe.cpp
/   Description     :
/
/    
/    
/     
/   Name        Date            Action
---------------------------------------------------------------------------*/

#include <stdafx.h>
#include "R2D.H"
#include "os_pipe.h"

#define PIPE_NAMES2C    TEXT("\\\\.\\pipe\\inc_dm_pipeS2C")
#define PIPE_NAMEC2S    TEXT("\\\\.\\pipe\\inc_dm_pipeC2S")

HANDLE  pipe_handle_c2s[PIPR_MAX_PORT] = { INVALID_HANDLE_VALUE, INVALID_HANDLE_VALUE };
HANDLE  pipe_handle_s2c[PIPR_MAX_PORT] = { INVALID_HANDLE_VALUE, INVALID_HANDLE_VALUE };

BOOL os_pipe_is_activated (int port)
{
    return  pipe_handle_c2s[port] != INVALID_HANDLE_VALUE;
}

 
 void ERR (char *fmt,...)
 {    
     va_list             ap;
     char                str[1024];
     int                 size;
     
     va_start(ap, fmt);
     
     size = _vsnprintf(str, sizeof(str)-1, fmt, ap);
     AfxMessageBox  (str);
     
     va_end (ap);
}

BOOL os_pipe_server_create (int port)
{ 
    BOOL fConnected; 
    char ppName[256];

    if (port == 0)
    {
        sprintf (ppName, "%s", PIPE_NAMEC2S);
    }
    else
    {
        sprintf (ppName, "%s%d", PIPE_NAMEC2S, port);
    }
    
    pipe_handle_c2s[port] = CreateNamedPipe ( 
                            ppName,                  // pipe name 
                            PIPE_ACCESS_DUPLEX,      // read/write access 
                            PIPE_TYPE_BYTE |         // message type pipe 
                            PIPE_READMODE_BYTE |     // message-read mode 
                            PIPE_WAIT,               // blocking mode 
                            PIPE_UNLIMITED_INSTANCES,// max. instances  
                            PIPE_BUF_SIZE,           // output buffer size 
                            PIPE_BUF_SIZE,           // input buffer size 
                            0,                       // client time-out 
                            NULL);                   // default security attribute 
 
    if (pipe_handle_c2s[port] == INVALID_HANDLE_VALUE) 
    {
        return FALSE;
    }

    fConnected = ConnectNamedPipe (pipe_handle_c2s[port], NULL) ? 
                   TRUE : (GetLastError() == ERROR_PIPE_CONNECTED); 
 
    if (!fConnected) 
    { 
        CloseHandle (pipe_handle_c2s[port]); 
        return FALSE;
    }

    if (port == 0)
    {
        sprintf (ppName, "%s", PIPE_NAMES2C);
    }
    else
    {
        sprintf (ppName, "%s%d", PIPE_NAMES2C, port);
    }

    pipe_handle_s2c[port] = CreateNamedPipe ( 
                            ppName,                  // pipe name 
                            PIPE_ACCESS_DUPLEX,      // read/write access 
                            PIPE_TYPE_BYTE |         // message type pipe 
                            PIPE_READMODE_BYTE |     // message-read mode 
                            PIPE_WAIT,               // blocking mode 
                            PIPE_UNLIMITED_INSTANCES,// max. instances  
                            PIPE_BUF_SIZE,           // output buffer size 
                            PIPE_BUF_SIZE,           // input buffer size 
                            0,                       // client time-out 
                            NULL);                   // default security attribute 
 
    if (pipe_handle_s2c[port] == INVALID_HANDLE_VALUE) 
    {
        CloseHandle (pipe_handle_c2s[port]); 
        return FALSE;
    }
 
 
   fConnected = ConnectNamedPipe (pipe_handle_s2c[port], NULL) ? 
                  TRUE : (GetLastError() == ERROR_PIPE_CONNECTED); 
 
   if (!fConnected) 
   { 
       CloseHandle (pipe_handle_s2c[port]); 
       CloseHandle (pipe_handle_c2s[port]); 
       return FALSE;
   }   
      
   return TRUE; 
} 


void os_pipe_server_close (int port)
{
    if (pipe_handle_c2s[port] != INVALID_HANDLE_VALUE)
    {
        DisconnectNamedPipe (pipe_handle_c2s[port]); 
        DisconnectNamedPipe (pipe_handle_s2c[port]);         
        CloseHandle (pipe_handle_c2s[port]); 
        CloseHandle (pipe_handle_s2c[port]); 
        pipe_handle_c2s[port] = INVALID_HANDLE_VALUE;
        pipe_handle_s2c[port] = INVALID_HANDLE_VALUE;
    }    
}

BOOL os_pipe_client_create (int port)
{ 
    BOOL    ret;
    DWORD   dwMode;
    char    ppName[256];

    if (port == 0)
    {
        sprintf (ppName, "%s", PIPE_NAMEC2S);
    }
    else
    {
        sprintf (ppName, "%s%d", PIPE_NAMEC2S, port);
    }

    pipe_handle_c2s[port] = CreateFile( 
                            ppName,         // pipe name 
                            GENERIC_READ |  // read and write access 
                            GENERIC_WRITE, 
                            0,              // no sharing 
                            NULL,           // default security attributes
                            OPEN_EXISTING,  // opens existing pipe 
                            0,              // default attributes 
                            NULL);          // no template file 
 
    if (pipe_handle_c2s[port] == INVALID_HANDLE_VALUE) 
    {
        return FALSE;
    }
    
    if (GetLastError() == ERROR_PIPE_BUSY) 
    {        
        if (!WaitNamedPipe (ppName, 2000)) 
        { 
            CloseHandle (pipe_handle_c2s);
            return FALSE;
        } 
    } 
 
    dwMode = PIPE_READMODE_BYTE; 
    
    ret  = SetNamedPipeHandleState ( 
                    pipe_handle_c2s[port], // pipe handle 
                    &dwMode,          // new pipe mode 
                    NULL,             // don't set maximum bytes 
                    NULL);            // don't set maximum time 
                  
    if (!ret) 
    {
        CloseHandle (pipe_handle_c2s[port]);
        return FALSE;
    }

    Sleep (100);


    if (port == 0)
    {
        sprintf (ppName, "%s", PIPE_NAMES2C);
    }
    else
    {
        sprintf (ppName, "%s%d", PIPE_NAMES2C, port);
    }

    pipe_handle_s2c[port] = CreateFile( 
                            ppName,         // pipe name 
                            GENERIC_READ |  // read and write access 
                            GENERIC_WRITE, 
                            0,              // no sharing 
                            NULL,           // default security attributes
                            OPEN_EXISTING,  // opens existing pipe 
                            0,              // default attributes 
                            NULL);          // no template file 
 
    if (pipe_handle_s2c[port] == INVALID_HANDLE_VALUE) 
    {
        CloseHandle (pipe_handle_c2s[port]);
        return FALSE;
    }
    
    if (GetLastError() == ERROR_PIPE_BUSY) 
    {        
        if (!WaitNamedPipe (ppName, 2000)) 
        { 
            CloseHandle (pipe_handle_c2s[port]);
            CloseHandle (pipe_handle_s2c[port]);
            return FALSE;
        } 
    } 
 
    dwMode = PIPE_READMODE_BYTE; 
    
    ret  = SetNamedPipeHandleState ( 
                    pipe_handle_s2c[port], // pipe handle 
                    &dwMode,          // new pipe mode 
                    NULL,             // don't set maximum bytes 
                    NULL);            // don't set maximum time 
                  
    if (!ret) 
    {
        CloseHandle (pipe_handle_c2s[port]);
        CloseHandle (pipe_handle_s2c[port]);
        return FALSE;
    }    

    return TRUE;
}


void os_pipe_client_close (int port)
{
    if (pipe_handle_c2s[port] != INVALID_HANDLE_VALUE)
    {
        CloseHandle (pipe_handle_s2c[port]);
        CloseHandle (pipe_handle_c2s[port]);
        pipe_handle_c2s[port] = INVALID_HANDLE_VALUE;        
        pipe_handle_s2c[port] = INVALID_HANDLE_VALUE;
    }
}

BOOL os_pipe_read (int port, PIPE_DIR dir, char *buff, int *size)
{
    BOOL    ret; 
    HANDLE  pipe_handle;
    DWORD   dwAvail = 0;
    
    pipe_handle = (dir==S_READ) ? pipe_handle_c2s[port] : pipe_handle_s2c[port];

    if (pipe_handle == INVALID_HANDLE_VALUE)
    {
        *size = 0;
        return FALSE;
    }


    if (!PeekNamedPipe (pipe_handle, NULL, 0, NULL, &dwAvail, NULL))
    {
        *size = 0;
        return FALSE;
    }

    if (!dwAvail)
    {
        *size = 0;
        return TRUE;
    }
    
    ret = ReadFile ( 
            pipe_handle,    // handle to pipe 
            buff,           // buffer to receive data 
            *size,          // size of buffer 
            (DWORD*)size,   // number of bytes read 
            NULL);          // not overlapped I/O 

    if (GetLastError () == ERROR_BROKEN_PIPE)
    {
        *size = 0;
        return FALSE;
    }

    if (!ret) 
    {
        *size = 0;
    }

    return TRUE;
}


BOOL os_pipe_write (int port, PIPE_DIR dir, char *buff, int size)
{ 
    HANDLE  pipe_handle;

    pipe_handle = (dir==C_WRITE) ? pipe_handle_c2s[port] : pipe_handle_s2c[port];

    if (pipe_handle == INVALID_HANDLE_VALUE)
    {
        return FALSE;
    }
        
    if (pipe_handle == INVALID_HANDLE_VALUE)
    {
        return FALSE;
    }
 
    WriteFile( 
            pipe_handle,        // handle to pipe 
            buff,               // buffer to write from 
            size,               // number of bytes to write 
            (DWORD*)&size,      // number of bytes written 
            NULL);              // not overlapped I/O 

    if (GetLastError () == ERROR_BROKEN_PIPE)
    {
        return FALSE;
    }
    
    FlushFileBuffers (pipe_handle); 
    return TRUE;
}

