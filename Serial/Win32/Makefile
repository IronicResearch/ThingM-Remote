# Makefile for Serial Port IO console test apps

CC		= wcl386

OBJS	= SerialPortIO.obj

LIBS	= kernel32.lib user32.lib

EXES	= SerialTerm.exe SerialScript.exe

CFLAGS  += -i..\

LDFLAGS += -bt=nt

#.PHONY:	all
all:	.SYMBOLIC	$(EXES)

SerialPortIO.obj:	SerialPortIO.c
	$(CC) $(CFLAGS) $(LDFLAGS) -c SerialPortIO.c

SerialTerm.exe:		SerialTerm.c $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -fe SerialTerm.exe SerialTerm.c $(OBJS) $(LIBS)

SerialScript.exe:	SerialScript.c $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -fe SerialScript.exe SerialScript.c $(OBJS) $(LIBS)

#.PHONY:	clean
clean:	.SYMBOLIC 
	del $(OBJS) $(EXES) *.obj
