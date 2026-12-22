#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <paths.h>
#include <termios.h>
#include <sysexits.h>
#include <sys/param.h>

/* Include code from original SDK example without main() entry point */
#include "SerialPortIO.c"

int main(int argc, char *argv[])
{
    int			fileDescriptor;
    kern_return_t	kernResult; // on PowerPC this is an int (4 bytes)
/*
 *	error number layout as follows (see mach/error.h):
 *
 *	hi		 		       lo
 *	| system(6) | subsystem(12) | code(14) |
 */

    io_iterator_t	serialPortIterator;
    char		bsdPath[ MAXPATHLEN ];
    
    char		ch;
    char		chbuf[255];
    char		inbuf[255];
    int			c = 0;
 
    // Modified to search for all serial devices, and use the last one found. (DaveM)
    printf("Searching for all Serial Devices...\n");
    kernResult = FindSerialDevices(&serialPortIterator);
    kernResult = GetSerialDevicePath(serialPortIterator, bsdPath, sizeof(bsdPath));
    IOObjectRelease(serialPortIterator);	// Release the iterator.

    // Now open the modem port we found, initialize the modem then close it
    if (!bsdPath[0]) {
        printf("No serial port found.\n");
        return EX_UNAVAILABLE;
    }

    fileDescriptor = OpenSerialPort(bsdPath);
    if (-1 == fileDescriptor) {
        printf("Serial Device %s could not be opened.\n", bsdPath);
        return EX_IOERR;
    }
    printf("Serial Device %s opened.\n", bsdPath);
    
    if (InitializeSerialDevice(fileDescriptor))
        printf("Serial Device %s initialized.\n", bsdPath);
    else
        printf("Serial Device %s could not be initialized.\n", bsdPath);
        
    // Added Terminal-style dialog (DaveM)
    printf("Serial Terminal Dialog (Escape key quits):\n");
    while  (InputSerialDevice(fileDescriptor, inbuf))
            ; //printf("%s\n", inbuf); 
    c = 0;
    do {
        // getchar() is always terminated by End-Of-Line char
        ch = getchar();
        chbuf[c] = ch;
        chbuf[++c] = '\0';
        if (ch == '\n') {
            // ThingM command string is terminated by Enter char only for data entries
            if ((chbuf[0] >= '0' && chbuf[0] <= '9') || chbuf[0] == '-' || chbuf[0] == '\n')
                chbuf[c-1] = '\r';
            else
                chbuf[c-1] = '\0';
            OutputSerialDevice(fileDescriptor, chbuf);
            // Wait for ThingM response, if any
            while (InputSerialDevice(fileDescriptor, inbuf))
                printf("%s\n", inbuf); 
            c = 0;
        }
    }
    while (ch != 0x1b);
    printf("Escape detected.\n");
        
    CloseSerialPort(fileDescriptor);
    printf("Serial port closed.\n");
        
    return EX_OK;
}
