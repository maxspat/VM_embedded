/*------------------------------------------------------
  VM.c
  Author : Massimo Spataro
  rev.: 2.3.0
  Date 10-02-1985

  source pure ansy "C"

  Description:
    Virtual Memory manager for embedded system

  By Massimo Spataro
--------------------------------------------------------*/

#include <stdio.h>
#include <stdlib.h>
#include <dos.h>
#include <malloc.h>
#include <fcntl.h>
#include <io.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "vm.h"

#define FREEPTR(pg,offset) (FREEINFO *)(pg->memaddr+offset)

unsigned TotalPages = 0;
char VMInitialized   = NO;

PAGE *PageList = NULL;
VMFILE VMFile;

unsigned VMPageSize = PAGESIZE;
unsigned long LRUclock = 0L;
unsigned Emergency = NO;

int VMInit()
{
  char *mktemp();
  char *strend();
  int i;
  char *tempdir;

  VMFile.filename[0] = '\0';
  if ((tempdir = getenv("VMPATH")) != NULL) {
    char *end = strend( strcpy(VMFile.filename, tempdir));
    if ( end[-1] != '\\') {
      *end = '\\';
      *++end = '\0';
    }
  }

  strcat(VMFile.filename, mktemp("VMXXXXXX"));

  if ((VMFile.fd = open( VMFile.filename,
                         O_RDWR|O_TRUNC|O_CREAT|O_BINARY,
                         S_IWRITE, S_IREAD)) < 0) {
    VMmsg("VMM - Non Inizializzato il VM ");
    exit ( 1 );
  }
  for ( i = 0; i < MAXSLOTS; i++)
    VMFile.slottable[i].page =  NULL;
  VMInitialized = YES;
  return ( 0 );
}

int VMTerminate()
{
  if ( VMInitialized ) {
    close( VMFile.fd );
    unlink(VMFile.filename);
    VMInitialized = NO;
  }
}

char * strend( s )
char * s;
{
  while( *s != 0 )
    ;
  return ( s );
}

char far *MemDeref( h )
HANDLE h;
{
  int pid, offset;
  PAGE *p, *prevp;

  pid = (int) ((h >>16) &0x0000ffffL);
  offset = (int) (h & 0x0000ffff);

  for (prevp = p = PageList; p && p->id != pid; prevp = p, p = p->next)
    ;

  if ( !p)
    return( HANDLE) NULL ;

  if (!(p->flags & PAGE_IN_MEM))
    SwapinPage( p );

  p->LRUcount = LRUclock++;
  if ( p != PageList ) {
    prevp->next = p->next;
    p->next = PageList;
    PageList = p;
  }
  return p->memaddr + offset;
}

PAGE *MakePageDirty( HANDLE h )
{
  PAGE *p;

  if ((p = PageDeref(h)) != NULL)
    SET_PAGE_DIRTY(p);
}

PAGE *PageDeref( h )
HANDLE h;
{
  int pid, offset;
  PAGE *p;

  pid = (int) ((h >>16) &0x0000ffffL);
  offset = (int) (h & 0x0000ffff);

  for ( p = PageList; p && p->id; p = p->next)
    ;
  return p;
}

PAGE *AllocPage()
{
  PAGE *p;
  char *s;
  FREEINFO *f;

  if (!VMInitialized)
    VMInit();

  if ((p = (PAGE *) calloc(sizeof(PAGE), 1)) == NULL) 
    return NULL;
 
  if ((s = AllocPageText ( p, VMPageSize)) == NULL)
    return NULL;

  p->memaddr       = s;
  p->flags        |= PAGE_IN_MEM;
  p->id            = ++TotalPages;
  p->LRUcount      = LRUclock++;
  p->pagesize      = VMPageSize;
  p->freebyte      = 0;
  p->bytesfree     = VMPageSize;
  p->maxcontigfree = VMPageSize;

/* update del free node */

  f = (FREEINFO *) s;
  f->bytesfree = VMPageSize;
  f->nextfree  = FREELIST_END;

/* link old page to this page */
  
  p->next = PageList;
  PageList = p;

  return p;
}


char far * AllocPageText( page, size)
PAGE *page;
unsigned size;
{
  PAGE *p;
  char far *s;

  while((s = mymalloc(size)) == NULL /* || test_swap */ ) {

    if ((p = FindLRUPage ()) == NULL) {
      VMmsg("VMM - FindLRUPage() non trovata pagina da scappare");
      return NULL;
    }

    s = p->memaddr;
    SwapoutPage( p, NO);
    memset (s , 0, size);
    break;
  }
  return s;
}

int ReadPage( p )
PAGE *p;
{
  char *s;

  if ( p->flags & PAGE_ON_DISK) {
    if ((s = AllocPageText(p, p->pagesize)) == NULL)
      return -1;

    lseek ( VMFile.fd, (long)(p->pagesize * p->diskaddr), 0);
    if (read(VMFile.fd, p->memaddr = s , p->pagesize) != p->pagesize) {
      VMmsg("VMM - Fatal ERROR read  in ReadPage()");
      exit ( 2 );
    }

    p->flags |= PAGE_IN_MEM;
    p->LRUcount = LRUclock++;
  }
  return 0;
}


int WritePage( p )
PAGE *p;
{
  unsigned sector;

  if (!(p->flags & PAGE_IN_MEM))
    return 0 ;

  if ( (p->flags & PAGE_ON_DISK) &&
      !(p->flags & IS_DIRTY)) 
    return 0 ;

  if ((sector = FindSlotFree()) == 0xffff) {
    VMmsg ("VMM - No slots liberi ");
    return -1;
  }

  lseek(VMFile.fd, (long)(sector * (long) p->pagesize), 0);
  if (write(VMFile.fd, p->memaddr, p->pagesize) != p->pagesize) {
    VMmsg ( "VMM - non write in WritePage()");
    exit( -1);
  }

  VMFile.slottable[sector].page = p;
  p->diskaddr = (long) sector;
  p->flags   |= PAGE_ON_DISK;
  p->flags   &= ~IS_DIRTY;
  p->LRUcount = LRUclock++;
}

void SwapoutAllPages()
{
  PAGE *p;

  for ( p = PageList ; p; p = p->next)
    SwapoutPage(p, YES);
}

void My_Free( s )
char far *s;
{
  _dos_freemem( FP_SEG( s ));
  Emergency = FALSE;
}

void SwapoutPage( PAGE *p , int Free_it)
{
  WritePage(p);
  if (Free_it) {
    if (p->flags & PAGE_IN_MEM)
      My_Free( p->memaddr);
    }
  p->flags &= ~PAGE_IN_MEM;
}

void SwapInAllPages(void)
{
  PAGE *p;

  for ( p = PageList ; p; p = p->next)
    SwapinPage(p);
}

void SwapinPage(PAGE *p)
{
  ReadPage(p);
}

PAGE * FindLRUPage( void )
{
  PAGE *p, *retp = NULL;
  unsigned long minLRU = 0xffffffff;

  for ( p = PageList; p ; p = p->next) {
    if ((p->flags & PAGE_IN_MEM) &&
         p->LRUcount <=  minLRU) {
      retp = p;
      minLRU = p->LRUcount;
    }
  }
  return retp;
}


int FindSlotFree(void)
{
  register int i;

  for ( i = 0 ; i < MAXSLOTS; i++)
    if (VMFile.slottable[i].page == NULL)
     return i;
  return -1;
}

HANDLE MyAlloc(needed)
unsigned needed;
{
  FREEINFO *f, *prevf, *newf;
  PAGE     *p, *FindNBytesFree();
  unsigned offset, bytes_needed, bytes_left;
  unsigned maxcontig, new_offset;
  HANDLE h;

  needed = ( needed + sizeof(FREEINFO));
  if (needed <= 0 || needed > VMPageSize ) 
    return (HANDLE) NULL;

  if (( p = FindContigBytesFree(needed)) == NULL)
    return (HANDLE) NULL;

  maxcontig = 0;
  offset = p->freebyte;

  for ( f = (FREEINFO *) (p->memaddr + p->freebyte);
        f->bytesfree < needed;
        f = (FREEINFO *) (p->memaddr + offset)) {
    prevf = f;
    if (( offset = f->nextfree ) == FREELIST_END)
      return (HANDLE) NULL;
    maxcontig = max (maxcontig, f->bytesfree);
  }

  bytes_left = f->bytesfree - needed;
  if (bytes_left <= sizeof(FREEINFO)) {
    needed = f->bytesfree;
    bytes_left = 0;
  }

  if ( f->bytesfree < p->maxcontigfree)
    maxcontig = p->maxcontigfree;

  if ( bytes_left == 0) {
    if ( offset == p->freebyte)
      p->freebyte = f->nextfree;
    else
      prevf->nextfree = f->nextfree;
    new_offset = f->nextfree;
  }
  else {
    if (offset == p->freebyte)
      p->freebyte = offset + needed;
    else
      prevf->nextfree = offset + needed;
    newf = (FREEINFO *) (p->memaddr + offset + needed);
    newf->nextfree = f->nextfree;
    newf->bytesfree = bytes_left;
    maxcontig = max(maxcontig, newf->bytesfree);
    new_offset = offset + needed;
  }

  if ( maxcontig < p->maxcontigfree &&
       new_offset != FREELIST_END) {
    FREEINFO *f2;

    for ( f2 = (FREEINFO *)(p->memaddr + new_offset);
          f2->bytesfree < p->maxcontigfree;
          f2 = (FREEINFO *)(p->memaddr + new_offset)) 
      if (( new_offset = f2->nextfree) == FREELIST_END)
        break;
      maxcontig = max( maxcontig, f2->bytesfree);    
  }

  p->bytesfree -= needed;
  p->maxcontigfree = maxcontig;
  f->bytesfree = needed;

  memset( p->memaddr + offset + sizeof(FREEINFO) ,
         0 ,
         needed - sizeof(FREEINFO));

  h = (HANDLE) (((long) p->id) << 16 ) |
      (long) (offset + sizeof(FREEINFO));

  return h;
}

PAGE * FindContigBytesFree ( unsigned int needed )
{
  PAGE *diskpage = NULL;
  PAGE *p;

  for (p = PageList ; p ; p = p->next ) {
    if ( p->maxcontigfree >= needed ) {
      if ( p->flags & PAGE_IN_MEM )
        return p;
      else
        if ( p->flags & PAGE_ON_DISK )
          if ( !diskpage )
            diskpage = p;
    }
  }

  if (diskpage) {
    SwapinPage( diskpage );
    CompactifyPage( diskpage );
    return diskpage;
  }
  else {
    return AllocPage();
  }
}


void CompactifyPage(PAGE *p)   // to-DO
{

}

void MyFree( HANDLE h )
{
  char *s;
  int pid;
  PAGE *pg;
  FREEINFO *f, *hFree, *prevf;
  unsigned fOffset, hOffset, prevfOffset;

  if (( s = MemDeref( h )) == NULL )
    return;

  pid = (int) ((h >> 16) & 0x0000ffff);
  hOffset = (int) ( h & 0x0000ffff);
  hOffset -= sizeof( FREEINFO );

  for ( pg = PageList; pg && pg->id != pid; pg = pg->next )
    ;
  SET_PAGE_DIRTY( pg );

  hFree = FREEPTR(pg,hOffset);

  pg->bytesfree += hFree->bytesfree;

  if ( pg->freebyte >= pg->pagesize) {
    pg->freebyte = hOffset;
    pg->maxcontigfree = hFree->bytesfree;
    hFree->nextfree = FREELIST_END;
    return;
  }

  for ( f = FREEPTR(pg,(fOffset = pg->freebyte)) ;
        hOffset > fOffset && f->nextfree != FREELIST_END ;
        prevfOffset = fOffset, prevf = f,
        f = FREEPTR(pg,(fOffset = f->nextfree)))
    ;

  if ( hOffset > fOffset ) {
    if ( fOffset + f->bytesfree == hOffset) {
      f->bytesfree += hFree->bytesfree;
    }
    else {
      hFree->nextfree = FREELIST_END;
      f->nextfree = hOffset;

set_f_to_h:

      f = hFree;
      fOffset = hOffset;
      pg->maxcontigfree = max ( pg->maxcontigfree, hFree->bytesfree );
    }
  }
  else
    if ( pg->freebyte = fOffset) {
      hFree->nextfree = fOffset;
      pg->freebyte = hOffset;
      goto set_f_to_h;
    }
    else {
      if ( prevfOffset + prevf->bytesfree == hOffset) {
        prevf->bytesfree += hFree->bytesfree;
        f = prevf;
        fOffset = prevfOffset;
        pg->maxcontigfree = max( pg->maxcontigfree, prevf-> bytesfree);
      }
      else {
        hFree->nextfree = prevf->nextfree;
        prevf->nextfree = hOffset;
        goto set_f_to_h;
      }
    }

  if ( f->nextfree != FREELIST_END &&
       fOffset + f->bytesfree == f->nextfree ) {
    hFree = FREEPTR(pg,f->nextfree);
    f->nextfree = hFree->nextfree;
    f->bytesfree += hFree->bytesfree;
    pg->maxcontigfree = max( pg->maxcontigfree, f->bytesfree);
  }
}


char far *mymalloc( unsigned int size )
{
  char *s;
  unsigned seg, paras;

  if ( Emergency)
    return NULL;

  paras = (size + 15) >> 4;

  if ( _dos_allocmem( paras, &seg) != 0) {
    Emergency++;
    return NULL;
  }

  FP_SEG( s ) = seg;
  FP_OFF( s ) = 0;
  memset( s, 0 , paras << 4);
  return s;
}


void SetVMPageSize( int Kbyte )
{
  VMPageSize = ( unsigned ) Kbyte * 1024;
}


void VMmsg( char *s )
{
  printf("VMM- %s\n", s);
}

// end source
