#include "stdafx.h"

/* include only picoc.h here - should be able to use it with only the external interfaces, no internals from interpreter.h */
#include "picoc.h"

#define PICOC_STACK_SIZE (4*1024*1024)              /* space for the the stack */

int picoc (char *filename, int argc, char **argv)
{
    int StackSize = PICOC_STACK_SIZE;//getenv("STACKSIZE") ? atoi(getenv("STACKSIZE")) : PICOC_STACK_SIZE;
        
    PicocInitialise(StackSize);
    
    if (PicocPlatformSetExitPoint())
    {
        PicocCleanup();
        return PicocExitValue;
    }
    PicocIncludeAllSystemHeaders ();
    
    PicocPlatformScanFile (filename);
    
    PicocCallMain (argc, argv);
    
    PicocCleanup();
    
    return PicocExitValue;
}

