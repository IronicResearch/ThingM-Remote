#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <paths.h>
#include <termios.h>
#include <sysexits.h>
#include <sys/param.h>

#include <CoreFoundation/CoreFoundation.h>

#include <IOKit/IOKitLib.h>
#include <IOKit/serial/IOSerialKeys.h>
#include <IOKit/IOBSD.h>

/* Include code from original SDK example without main() entry point */
#define __NO_MAIN_APP__
#include "SerialPortSample.c"

/* Serial IO routines based on SerialTerm.c terminal dialog. */

static    int			fileDescriptor;

// Return true if successful, otherwise false.
static Boolean OutputSerialDevice(int fileDescriptor, char* outbuf)
{
    char    buffer[ 255 ];  // Input buffer
    char    *bufPtr;    // Current char in buffer
    ssize_t numBytes;   // Number of bytes read or written

        // Send output buffer string to serial device.
        strcpy(buffer, outbuf);
        numBytes = write(fileDescriptor, buffer, strlen(buffer));
        if (numBytes == -1)
        {
            printf("Error writing to serial device - %s(%d).\n",
                   strerror(errno), errno);
            return false;
        }
        else if (numBytes < strlen(buffer)) 
            return false;

        return true;
}

// Return true if successful, otherwise false.
static Boolean InputSerialDevice(int fileDescriptor, char* inbuf)
{
    char    buffer[ 255 ];  // Input buffer
    char    *bufPtr;    // Current char in buffer
    ssize_t numBytes;   // Number of bytes read or written

        // Read characters into our buffer until we get a CR or LF
        bufPtr = buffer;
        do
        {
            numBytes = read(fileDescriptor, bufPtr, &buffer[sizeof(buffer)] - bufPtr - 1);
            if (numBytes == -1)
            {
                printf("Error reading from serial device - %s(%d).\n",
                    strerror(errno), errno);
            }
            else if (numBytes > 0)
            {
                bufPtr += numBytes;
                if (*(bufPtr - 1) == '\n' || *(bufPtr - 1) == '\r')
                    break;
            }
            else if (numBytes == 0)
            {
                return false;
            }

        } while (numBytes > 0);

        // NUL terminate the string and see if we got an OK response
        *bufPtr = '\0';

        // Copy to input buffer
        strcpy(inbuf, buffer);

    return true;
}

int InitSio(char* portname)
{
    kern_return_t	kernResult; // on PowerPC this is an int (4 bytes)
/*
 *	error number layout as follows (see mach/error.h):
 *
 *	hi		 		       lo
 *	| system(6) | subsystem(12) | code(14) |
 */

    io_iterator_t	serialPortIterator;
    char		bsdPath[ MAXPATHLEN ];
     
    if (strlen(portname) > 0)
        strcpy(bsdPath, portname);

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

    return EX_OK;
}

int OutSio(char* outbuf)
{
    return (OutputSerialDevice(fileDescriptor, outbuf));
}

int InSio(char* inbuf)
{
    return (InputSerialDevice(fileDescriptor, inbuf));
}

int ExitSio(void)
{        
    CloseSerialPort(fileDescriptor);
    printf("Serial port closed.\n");
        
    return EX_OK;
}
