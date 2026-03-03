/*--------------------------------------------------------------------------
/	Project name	: ACE WIFI
/	Copyright		: I&C Tech, All rights reserved.
/   File name       : pipe.h
/   Description     :
/
/    
/    
/     
/   Name        Date            Action
---------------------------------------------------------------------------*/

#ifndef __PIPE_G__
#define __PIPE_H__

typedef enum
{
    C_READ,
    S_READ,
    C_WRITE,
    S_WRITE
}
PIPE_DIR;

typedef enum
{
    PIPE_SIM_PORT,
    PIPE_TOOL_PORT,
    PIPR_MAX_PORT
}
PIPE_NO;

#define PIPE_BUF_SIZE   4096

BOOL os_pipe_is_activated (int port);
BOOL os_pipe_server_create (int port);
void os_pipe_server_close (int port);
BOOL os_pipe_client_create (int port);
void os_pipe_client_close (int port);
BOOL os_pipe_read (int port, PIPE_DIR dir, char *buff, int *size);
BOOL os_pipe_write (int port, PIPE_DIR dir, char *buff, int size);

#endif

