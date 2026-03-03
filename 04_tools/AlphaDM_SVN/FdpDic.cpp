// FdpDic.cpp: implementation of the CFdpDic class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "R2D.h"
#include "FdpDic.h"
#include "r2ddlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CFdpDic::CFdpDic()
{
    memset (m_asciiTable, 0xFF, sizeof (m_asciiTable));
    m_bLoad = FALSE;
}

CFdpDic::~CFdpDic()
{
    if (m_dic.size ())
    {
        m_dic.clear ();
    }
}

int FdpDicCompare (const void *a, const void *b)
{
    FDP_DIC *pA1 = (FDP_DIC*)a, *pA2 = (FDP_DIC*)b;
    
    return strcmp (pA1->symbol, pA2->symbol);
}

char *CFdpDic::GetDescription (char *symbol)
{
    int     idx = m_asciiTable[symbol[0]];
    UINT32  i;
    
    if (idx == -1)
    {
        return 0;
    }

    for (i = idx; i < m_dic.size (); i++)
    {
        if (!strcmp (symbol, m_dic[i].symbol))
        {
            return m_dic[i].description;
        }
    }

    return 0;    
}

void CFdpDic::LoadFdpDicInfo (CString dicFile)
{
    FILE    *fp;
    FDP_DIC item;
    UINT32  i;
    char    ch, *ptr, *sym, *desc;
    char    line[512];

    fp = fopen (dicFile, "r");
    if (!fp)
    {
        CString str;
        str.Format ("[%s] file is not exist !!\n", dicFile);
        AfxMessageBox (str);
        return;
    }

    while (!feof (fp) && fgets (line, sizeof(line), fp))
    {
        ptr = trimLeft (line);            
        if (!ptr || (ptr && !*ptr))
        {
            continue;
        }
        
        sym = strtok (ptr, ",");        
        if (!sym || (sym && !*sym))
        {
            continue;
        }
        trimRight (sym);

        /* if there is no symbol string */
        if (!*sym )
        {
            continue;
        }

        desc = strtok (NULL, ",");
        desc = trimLeft (desc);
        trimRight (desc);

        memset (&item, 0x00, sizeof (item));

        strncpy (item.symbol, sym, sizeof(item.symbol)-1);
        strncpy (item.description, desc, sizeof(item.description)-1);
        
        m_dic.push_back (item);
    }

    fclose (fp);

    qsort (&m_dic[0], m_dic.size(), sizeof(FDP_DIC), FdpDicCompare);
    m_bLoad = TRUE;
        
    for (i = 0; i < m_dic.size (); i++)
    {
        ch = m_dic[i].symbol[0];
        
        if (m_asciiTable[ch] == -1)
        {
            m_asciiTable[ch] = i;
        }
    }
    
    if (0)
    {
        for (i = 0; i < 256; i++)
        {
            DPRINT ("NO %d : %d\n", i, m_asciiTable[i]);
        }

        for (i = 0; i < m_dic.size(); i++)
        {
            DPRINT ("%8s : %s\n", m_dic[i].symbol, m_dic[i].description);
        }
    }
}

