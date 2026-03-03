/*--------------------------------------------------------------------------
/	Project name	: 
/	Copyright		: I&C Technology, All rights reserved.
/	File name		: os_pipe.c
/	Description		: os pipe for byte stream queueing
/
/	
/	
/	
/	Name		Date			Action
/   dhkim       2016.2.14       Create
---------------------------------------------------------------------------*/

/*
******************************************************************************
*    INCLUDE
******************************************************************************
*/
#ifndef __OS_PIPE_H__
#define __OS_PIPE_H__

#define os_cs_init      InitializeCriticalSection
#define os_cs_lock      EnterCriticalSection
#define os_cs_unlock    LeaveCriticalSection
/*
******************************************************************************
*    DATA TYPES
******************************************************************************
*/
typedef struct
{
    const char  *p_name;
    UINT8       *p_buff;
    BOOL        buff_alloc_on;
    UINT32      size;
    UINT32      wr;
    UINT32      rd;
    CRITICAL_SECTION cs;
}
OS_PIPE;

/*
******************************************************************************
*    GLOBAL FUNCTIONS
******************************************************************************
*/
void os_pipe_init (OS_PIPE *p_pipe, UINT8 *p_buff, UINT32 size, const char *p_name);
void os_pipe_close (OS_PIPE *p_pipe);
BOOL os_pipe_is_empty (OS_PIPE *p_pipe);
void os_pipe_send (OS_PIPE *p_pipe, void *p_data, UINT32 size);
void os_pipe_receive (OS_PIPE *p_pipe, void *p_data, UINT32 *p_size);
void os_pipe_peek (OS_PIPE *p_pipe, void *p_data, UINT32 size);
UINT32 os_pipe_get_rcv_size (OS_PIPE *p_pipe);
UINT32 os_pipe_get_avail_size (OS_PIPE *p_pipe);
void os_pipe_reset (OS_PIPE *p_pipe);
void os_pipe_disp_list_info (void);
void os_pipe_check_full (void);
#endif

