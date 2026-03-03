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

#include <stdafx.h>
#include "R2D.H"
#include "os_fifo.h"
#include <memory.h>

/*
******************************************************************************
*    Definition
******************************************************************************
*/
#define _D  "[OSP] "

/*
******************************************************************************
*    Local Variables
******************************************************************************
*/

/*
******************************************************************************
*    GLOBAL FUNCTIONS
******************************************************************************
*/
void os_pipe_init (OS_PIPE *p_pipe, UINT8 *p_buff, UINT32 size, const char *p_name)
{
    //Assert (p_pipe && size);

    p_pipe->wr = p_pipe->rd = 0;
    p_pipe->size = size;
    
    p_pipe->buff_alloc_on = !p_buff;
    p_pipe->p_buff = p_buff ? p_buff : (UINT8*)malloc (size);    

    p_pipe->p_name = p_name;
    memset (p_pipe->p_buff, 0x00, p_pipe->size);   
    
    os_cs_init (&p_pipe->cs);    
}

void os_pipe_close (OS_PIPE *p_pipe)
{
    //Assert (p_pipe && p_pipe->p_name);
    if (p_pipe->buff_alloc_on)
    {
        free (p_pipe->p_buff);
    }
}

void os_pipe_reset (OS_PIPE *p_pipe)
{
    //Assert (p_pipe && p_pipe->p_name);

    os_cs_lock (&p_pipe->cs);
    p_pipe->wr = p_pipe->rd = 0;
    os_cs_unlock (&p_pipe->cs);    
}

BOOL os_pipe_is_empty (OS_PIPE *p_pipe)
{
    //Assert (p_pipe && p_pipe->p_name);    
    return p_pipe->rd == p_pipe->wr;
}

UINT32 os_pipe_get_rcv_size (OS_PIPE *p_pipe)
{
    UINT32 used;

    //Assert (p_pipe && p_pipe->p_name);
    
    os_cs_lock (&p_pipe->cs);
    used = (p_pipe->wr - p_pipe->rd + p_pipe->size) % p_pipe->size;
    os_cs_unlock (&p_pipe->cs);

    return used;
}

UINT32 os_pipe_get_avail_size (OS_PIPE *p_pipe)
{
    UINT32 avail, used;

    //Assert (p_pipe && p_pipe->p_name);
    
    os_cs_lock (&p_pipe->cs);
    used = (p_pipe->wr - p_pipe->rd + p_pipe->size) % p_pipe->size;
    avail = p_pipe->size - used - 1;
    os_cs_unlock (&p_pipe->cs);

    return avail;
}

void os_pipe_send (OS_PIPE *p_pipe, void *p_data, UINT32 size)
{
    UINT32 used, avail, upper, lower;

    //Assert (p_pipe && p_pipe->p_name);
    //Assert (p_data && size);
    
    os_cs_lock (&p_pipe->cs);

    used = (p_pipe->wr - p_pipe->rd + p_pipe->size) % p_pipe->size;
    avail = p_pipe->size - used - 1;
    if (avail < size) 
    {
        os_cs_unlock (&p_pipe->cs);
        return;
    }

    upper = p_pipe->size - p_pipe->wr;

    if (upper >= size)
    {
        memcpy ((void*)&p_pipe->p_buff[p_pipe->wr], (void*)p_data, size);
    }
    else
    {
        UINT8 *p_buff = (UINT8*)p_data;
        lower = size - upper;
        memcpy ((void*)&p_pipe->p_buff[p_pipe->wr], (void*)p_data, upper);
        memcpy ((void*)p_pipe->p_buff, (void*)&p_buff[upper], lower);
    }
    
    p_pipe->wr = (p_pipe->wr + size)  % p_pipe->size;    
    os_cs_unlock (&p_pipe->cs);    
}

void os_pipe_peek (OS_PIPE *p_pipe, void *p_data, UINT32 size)
{
    UINT32 used, upper, lower;
        
    //Assert (p_pipe && p_pipe->p_name);
    //Assert (p_data && size);    
    
    os_cs_lock (&p_pipe->cs);

    used = (p_pipe->wr - p_pipe->rd + p_pipe->size) % p_pipe->size;    
    //Assert (used >= size)

    upper = p_pipe->size - p_pipe->wr;

    if (p_pipe->rd <= p_pipe->wr)
    {
        memcpy (p_data, (void*)&p_pipe->p_buff[p_pipe->rd], size);
    }
    else
    {
        upper = p_pipe->size - p_pipe->rd;
        if (upper >= size)
        {
            memcpy (p_data, (void*)&p_pipe->p_buff[p_pipe->rd], size);
        }
        else
        {
            UINT8 *p_buff = (UINT8*)p_data;
            lower = size - upper;
            memcpy (p_data, (void*)&p_pipe->p_buff[p_pipe->rd], upper);
            memcpy ((void*)&p_buff[upper], (void*)p_pipe->p_buff, lower);
        }
    }
    
    os_cs_unlock (&p_pipe->cs);     
}

void os_pipe_receive (OS_PIPE *p_pipe, void *p_data, UINT32 *p_size)
{
    UINT32 used, upper, lower;
        
    //Assert (p_pipe && p_pipe->p_name);
    //Assert (p_data && p_size && *p_size);
        
    os_cs_lock (&p_pipe->cs);

    used = (p_pipe->wr - p_pipe->rd + p_pipe->size) % p_pipe->size;    

    if (!used)
    {
        *p_size = 0;
        os_cs_unlock (&p_pipe->cs);
        return;
    }
    
    if (used < *p_size)
    {
        *p_size = used;
    }

    upper = p_pipe->size - p_pipe->wr;

    if (p_pipe->rd <= p_pipe->wr)
    {
        memcpy (p_data, (void*)&p_pipe->p_buff[p_pipe->rd], *p_size);
    }
    else
    {
        upper = p_pipe->size - p_pipe->rd;
        if (upper >= *p_size)
        {
            memcpy (p_data, (void*)&p_pipe->p_buff[p_pipe->rd], *p_size);
        }
        else
        {
            UINT8 *p_buff = (UINT8*)p_data;
            lower = *p_size - upper;
            memcpy (p_data, (void*)&p_pipe->p_buff[p_pipe->rd], upper);
            memcpy ((void*)&p_buff[upper], (void*)p_pipe->p_buff, lower);
        }
    }
    
    p_pipe->rd = (p_pipe->rd + *p_size)  % p_pipe->size;    
    os_cs_unlock (&p_pipe->cs); 
}

