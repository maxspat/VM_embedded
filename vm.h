/*------------------------------------------------------
  VM.h
  Author : Massimo Spataro
  rev.: 2.3.0
  Date 10-02-1985

  source pure ansy "C"

  Description:
    Virtual Memory manager for embedded system

  By Massimo Spataro
--------------------------------------------------------*/

#define NO    0
#define YES   1

#define TRUE  1
#define FALSE 0
#define true  1
#define false 0

#define MAXSLOTS     1024
#define PAGESIZE     4096
#define EMM_PAGESIZE 16384
#define MAXPATHLEN   65

typedef unsigned PAGEID;
typedef unsigned long HANDLE;

/* page header */

typedef struct page {
  struct page *next;
  char far * memaddr;
  unsigned long diskaddr;
  PAGEID   id;
  unsigned long LRUcount;
  unsigned pagesize;
  unsigned bytesfree;
  unsigned freebyte;
  unsigned maxcontigfree;
  unsigned flags;
  } PAGE;

#define PAGE_IN_MEM    0x0001
#define PAGE_ON_DISK   0x0002
#define IS_DIRTY       0x0004
#define SET_PAGE_DIRTY(p) ((p)->flags |= IS_DIRTY)
#define NON_SWAPPABLE  0x0008
#define PAGE_IN_EMM    0x0010

#define UnLockHANDLE(p) (((p & 0xffff0000L )>> 16)->flag |= NON_SWAPPABLE)
#define LockHANDLE(p)   (((p & 0xffff0000L )>> 16)->flag &= ~NON_SWAPPABLE)

typedef struct disktable {
  PAGE *page;
  } PAGE_DISK_ENTRY;

#define SECTOR_FREE ((PAGE *) NULL)

typedef struct freeinfo {
  unsigned nextfree;
  unsigned bytesfree;
  } FREEINFO;

#define FREELIST_END 0xFFFF

typedef struct vmfile {
  char filename[MAXPATHLEN];
  int fd;
  PAGE_DISK_ENTRY slottable[MAXSLOTS];
  } VMFILE;

/* dichiarazioni estrene al programma */

extern char     VMInitalized;
extern unsigned TotalPages;
extern PAGE     *PageList;
extern VMFILE   VMfile;
extern unsigned VMPageSize;

/* global define */

int  VMInit(void);
int  VMTerminate(void);
char *AllocPageText( struct page *, unsigned int);
PAGE *AllocatePage( void);
int  ReadPage( struct page *);
int  WritePage( struct page *);
void SwapoutPage( struct page *, int);
void SwapinPage(struct page *);
PAGE *FindLRUPage(void);
int  FindSlotFree(void);
PAGE *FindNBytesFree(unsigned int);
PAGE *FindContigBytesFree(unsigned int);
void CompactifyPage(PAGE * );
char far *MemDeref( HANDLE );
PAGE *PageDeref( HANDLE );
char *mymalloc(unsigned);
void my_free(char far * );
void SetVMPageSize( int );
void MyFree( HANDLE );
HANDLE MyAlloc(unsigned int);
void VMmsg( char * );

// ens source vm.h */

