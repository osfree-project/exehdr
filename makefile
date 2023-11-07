

# uncomment for debug version
!ifdef %DEBUG
DEBUG = 1
!endif

# Machine type see ow docs
MACHINE= -6r

#Optimization Fastest possible -otexan
OPT = -otexan

CC = wcc386
LD = wlink

SRCDIR = .\src

INCLUDE = $(SRCDIR);$(%watcom)\h;$(%watcom)\h\os2

DESC='Operating System/2 EXE File Header Utility Clone'

#DEBUG = 1
!ifdef DEBUG
CFLAGS  = -i=$(INCLUDE) -za99 -d3 -wx -od -DDEBUG $(MACHINE) -bm -bt=OS2
LDFLAGS = d all op map,symf,de $(DESC)
!else
CFLAGS  = -i=$(INCLUDE) -za99 -d0 -wx -zq $(OPT) $(MACHINE) -bm -bt=OS2
LDFLAGS = op map,symf,de $(DESC)
!endif

.c:$(SRCDIR)

.c.obj:
  $(CC) $(CFLAGS) $(MACHINE) $<

OBJS = exehdr.obj lxdisplay.obj lxutils.obj dumprawlx.obj

all: exehdr.exe

exehdr.exe: $(OBJS) exh.msg
  $(LD) NAME exehdr SYS os2v2 $(LDFLAGS) FILE {$(OBJS)}
#!ifndef DEBUG
#  -@lxlite mkmsgf.exe
#!endif

exh.msg:
  mkmsgf -q -P 850 -L 9,1 msg/exh.txt 

debug:  .SYMBOLIC
  @set DEBUG=1
  @wmake

clean:  .SYMBOLIC
CLEANEXTS   = obj exe err lst map sym msg
  @for %a in ($(CLEANEXTS))  do -@rm *.%a

release:  .SYMBOLIC
RELEXTS   = obj err lst map sym msg
  @for %a in ($(RELEXTS))  do -@rm *.%a
