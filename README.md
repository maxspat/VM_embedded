 VM_embedded
  Author : Massimo Spataro
  rev.: 2.3.0 
  Born on: 10-02-1985
  Licenza GPL 2.0
  mcmax@lisp.it
  source pure Ansy "C"

  Description:
    Virtual Memory manager for embedded system
    required only access to File system for read and write data block of swaped data

  Simple fast and automanagement Big Data Space in/out 
  Virtual Memory without limit of data space ( depend only of Disk Space )

  History: rev 0.1.4 is Born on 1985 for 386 on image processing of Big data space of Tail 
  solve with minimal standard malloc(..) 
  function work with big dataset on memory first and when fail allocation swap to second level 
  disk parking datablock with priority of low usage block access.

  rev 0.1.4  1985 First stable version on 40Mbyte HD Maxtor reserved
  rev 1.0.1  1986 Write for Ansy C with standard file Calls
  rev 1.0.1  1987 Statistic swap of data with low access
  rev 1.4.3  1987 Increase automatic HEAP and compact data space list block on null task
  rev 2.3    1989 Adapting code for new C compiler style for all Platform.

