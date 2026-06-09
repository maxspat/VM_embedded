/*
   vmtest.c

   Test del Virtual Memory Manager
   auth:  Massimo Spataro

 */

#include <stdio.h>

#include "vm.h"


void main()
{
  HANDLE m;
  char far * s;
  long i;

  VMInit();

  SetVMPageSize( 0xffff ); /* 32Kbytes */

  i = 0L;

  while ( i < 1200 ) {

    if ( ( m = MyAlloc(2031)) ==
      ( HANDLE ) NULL)
      VMmsg(" myalloc !!!! bad ");

    if ( ( s = MemDeref( m )) == NULL)
      VMmsg(" memory defer address bad !!!!");

    sprintf( s, "Numero copiato dentro %d ", i );

    printf(" Test - %s - allocazione %d \015", s , i++ );
  }

  VMTerminate();
}

// ens source
