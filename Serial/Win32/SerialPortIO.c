#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <stdlib.h>
#include <stdbool.h>

#include <windows.h>

typedef bool                Boolean;

#define EX_OK               0
#define EX_IOERR            EIO
#define EX_UNAVAILABLE      ENOENT

#define MAXPATHLEN          _MAX_PATH

#define kATCommandString	"P.0\r" /* "AT\r" */
#define kOKResponseString	"OK"

enum {
    kNumRetries = 5
};

static    int         fileDescriptor = -1;

// Given the path to a serial device, open the device and configure it.
// Return the file descriptor associated with the device.
static int OpenSerialPort(const char *bsdPath)
{
    HANDLE      handle = INVALID_HANDLE_VALUE;
    BOOL        success;
    DCB         dcb;
    COMMTIMEOUTS cto;
    
    // Open serial port via Win32 device IO
    handle = CreateFile(bsdPath,                      // port name
                        GENERIC_READ | GENERIC_WRITE, // Read/Write
                        0,                            // No Sharing
                        NULL,                         // No Security
                        OPEN_EXISTING,                // Open existing port only
                        0,                            // Non Overlapped I/O
                        NULL);                        // Null for Comm Devices

    if (handle == INVALID_HANDLE_VALUE)
    {
        printf("Error opening serial port %s - %s(%d).\n",
               bsdPath, strerror(errno), errno);
        goto error;
    }

    // Set serial port to 9600 baud
    success = GetCommState(handle, &dcb);
    if (!success) {
        printf("Error getting serial device state for %s\n", bsdPath);
        goto error;
    }
    dcb.BaudRate = 9600;
    dcb.ByteSize = 8;
    dcb.Parity   = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    success = SetCommState(handle, &dcb);
    if (!success) {
        printf("Error setting serial device state for %s\n", bsdPath);
        goto error;
    }

    // Set serial COM port ReadFile() timeouts for non-blocking calls
    success = GetCommTimeouts(handle, &cto);
    if (success) {
        cto.ReadIntervalTimeout         = MAXDWORD;
        cto.ReadTotalTimeoutMultiplier  = MAXDWORD;
        cto.ReadTotalTimeoutConstant    = 1000; // ms
        success = SetCommTimeouts(handle, &cto);
    }

    // Success
    return fileDescriptor = (int)handle;
    
    // Failure path
error:
    if (handle != INVALID_HANDLE_VALUE)
        CloseHandle(handle);
    return -1;
}

// Given the file descriptor for a modem device, attempt to initialize the modem by sending it
// a standard AT command and reading the response. If successful the response is "OK".
// Return true if successful, otherwise false.
static Boolean InitializeSerialDevice(int fileDescriptor)
{
    char	buffer[ 255 ];	// Input buffer
    char	*bufPtr;	// Current char in buffer
    ULONG	numBytes;	// Number of bytes read or written
    int		tries;		// Number of tries so far
    
    for (tries = 0; tries < kNumRetries; tries++)
    {
        // Send an AT command to the modem
        BOOL success = WriteFile((HANDLE)fileDescriptor, kATCommandString, strlen(kATCommandString), &numBytes, NULL);
        if (!success)
        {
            printf("Error writing to serial device - %s(%d).\n",
                   strerror(errno), errno);
            continue;
        }
        else if (numBytes < strlen(kATCommandString)) 
            continue;
            
        // Read characters into our buffer until we get a CR or LF
        bufPtr = buffer;
        do
        {
            success = ReadFile((HANDLE)fileDescriptor, bufPtr, 1, &numBytes, NULL);
            if (!success)
            {
                printf("Error reading from serial device - %s(%d).\n",
                    strerror(errno), errno);
                continue;
            }
            else if (numBytes > 0)
            {
                bufPtr += numBytes;
                if (*(bufPtr - 1) == '\n' || *(bufPtr - 1) == '\r')
                    break;
            }
        } while (numBytes > 0);
        
        // NUL terminate the string and see if we got an OK response
        *bufPtr = '\0';
        
        // See what we got (DaveM)
        printf("Serial Response: %s\n", buffer);
        
        if (strncmp(buffer, kOKResponseString, strlen(kOKResponseString)) == 0)
            return true;
    }
    
    return false;
}

// Return true if successful, otherwise false.
static Boolean OutputSerialDevice(int fileDescriptor, char* outbuf)
{
    char	buffer[ 255 ];	// Input buffer
    char	*bufPtr;	// Current char in buffer
    ULONG	numBytes;	// Number of bytes read or written
    BOOL    success;
    
        // Send output buffer string to serial device.
        strcpy(buffer, outbuf);
        success = WriteFile((HANDLE)fileDescriptor, buffer, strlen(buffer), &numBytes, NULL);
        if (!success)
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
    char	buffer[ 255 ];	// Input buffer
    char	*bufPtr;	// Current char in buffer
    ULONG   numBytes;	// Number of bytes read or written

        // Read characters into our buffer until we get a CR or LF
        bufPtr = buffer;
        do
        {
            BOOL success = ReadFile((HANDLE)fileDescriptor, bufPtr, 1, &numBytes, NULL);
            if (!success)
            {
                printf("Error reading from serial device - %s(%d).\n",
                    strerror(errno), errno);
                return false;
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

// Given the file descriptor for a serial device, close that device.
void CloseSerialPort(int fileDescriptor)
{
    CloseHandle((HANDLE)fileDescriptor);
}

/* Serial IO routines based on SerialTerm.c terminal dialog. */

int InitSio(char* portname)
{
    char		bsdPath[ MAXPATHLEN ] = "COM1";
    char        inbuf[255];

    // TODO: Enumerate available serial port devices...
    if (strlen(portname) > 0)
        strcpy(bsdPath, portname);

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

    if (!InitializeSerialDevice(fileDescriptor)) {
        printf("Serial Device %s could not be initialized.\n", bsdPath);
        CloseSerialPort(fileDescriptor);
        return EX_IOERR;
    }
    // empty serial input buffer from initialized retry attempts
    while (InputSerialDevice(fileDescriptor, inbuf))
        ;
    printf("Serial Device %s initialized.\n", bsdPath);
    return EX_OK;
}

int OutSio(char* outbuf)
{
    if (-1 == fileDescriptor)
        return false;
    return (OutputSerialDevice(fileDescriptor, outbuf));
}

int InSio(char* inbuf)
{
    if (-1 == fileDescriptor)
        return false;
    return (InputSerialDevice(fileDescriptor, inbuf));
}

int ExitSio(void)
{        
    if (-1 == fileDescriptor)
        return EX_IOERR;

    CloseSerialPort(fileDescriptor);
    printf("Serial port closed.\n");
        
    return EX_OK;
}
