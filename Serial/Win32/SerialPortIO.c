#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
//#include <paths.h>
//#include <termios.h>
//#include <sysexits.h>
//#include <sys/param.h>
#include <stdbool.h>

typedef bool                Boolean;

#define EX_OK               0
#define EX_IOERR            EIO
#define EX_UNAVAILABLE      ENOENT

#define MAXPATHLEN          255

#define kATCommandString	"P5\r\0\r" /* "AT\r" */
#define kOKResponseString	"OK"

enum {
    kNumRetries = 3
};

// Given the path to a serial device, open the device and configure it.
// Return the file descriptor associated with the device.
static int OpenSerialPort(const char *bsdPath)
{
    int 		fileDescriptor = -1;
    
    fileDescriptor = open(bsdPath, O_RDWR);
    if (fileDescriptor == -1)
    {
        printf("Error opening serial port %s - %s(%d).\n",
               bsdPath, strerror(errno), errno);
        goto error;
    }

    // Success
    return fileDescriptor;
    
    // Failure path
error:
    if (fileDescriptor != -1)
        close(fileDescriptor);
    return -1;
}

// Given the file descriptor for a modem device, attempt to initialize the modem by sending it
// a standard AT command and reading the response. If successful the response is "OK".
// Return true if successful, otherwise false.
static Boolean InitializeSerialDevice(int fileDescriptor)
{
    char	buffer[ 255 ];	// Input buffer
    char	*bufPtr;	// Current char in buffer
    ssize_t	numBytes;	// Number of bytes read or written
    int		tries;		// Number of tries so far
    
    for (tries = 0; tries < kNumRetries; tries++)
    {
        // Send an AT command to the modem
        numBytes = write(fileDescriptor, kATCommandString, strlen(kATCommandString));
        if (numBytes == -1)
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
    ssize_t	numBytes;	// Number of bytes read or written
    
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
    char	buffer[ 255 ];	// Input buffer
    char	*bufPtr;	// Current char in buffer
    ssize_t	numBytes;	// Number of bytes read or written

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

// Given the file descriptor for a serial device, close that device.
void CloseSerialPort(int fileDescriptor)
{
    close(fileDescriptor);
}

/* Serial IO routines based on SerialTerm.c terminal dialog. */

    int			fileDescriptor;

int InitSio(char* portname)
{
    char		bsdPath[ MAXPATHLEN ];
     
    // TODO: Enumerate available serial port devices...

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
