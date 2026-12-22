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
    
    char		scriptname[MAXPATHLEN];
    FILE*		scriptfile = NULL;
    char		scriptline[255];
    char		field[255], field2[255];
    int			value, value2;
    Boolean		toggle = false;
    
    printf("Remote Serial Script Reader\n\n");
    
    // Get script file name from command line, or prompt for one
    if (argc > 1) {
        strcpy(scriptname, argv[1]);
        printf("Script File Name: %s\n", scriptname);
        }
    else {
        printf("Script File Name: ");
        scanf("%s", &scriptname);
        printf("%s\n", scriptname);
        }
        
    // Open script file, or bail if not avaiable
    scriptfile = fopen(scriptname, "rt");
    if (scriptfile == NULL) {
        printf("Script file %s unable to be opened.\n", scriptname);
        return EX_UNAVAILABLE;
        }
    
    // Modified to search for all serial devices, and use the last one found. (DaveM)
    printf("Searching for all Serial Devices...\n");
    kernResult = FindSerialDevices(&serialPortIterator);
    kernResult = GetSerialDevicePath(serialPortIterator, bsdPath, sizeof(bsdPath));
    IOObjectRelease(serialPortIterator);	// Release the iterator.

    // Now open the serial port we found, and initialize the serial device if available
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
        
    // Empty the input buffer prior to command dialog
    while (InputSerialDevice(fileDescriptor, inbuf));
    
    // Read script file line by line and translate fields to ThingM commands
    while  (!feof(scriptfile)) {
        //fscanf(scriptfile, "%s\n", &scriptline);
        fscanf(scriptfile, "%[^\n]\n", &scriptline);
        printf("Script:  %s\n", scriptline);
        if (strlen(scriptline) == 0)
            continue;
        if (scriptline[0] == '*')
            continue;
        //sscanf(scriptline, "%s %s %d %d", &field, &field2, &value, &value2);
        // Parse script line fields incrementally for max format flexibility
        while (sscanf(scriptline, "%s", &field) == 1) {
            // Remove scanned string manually -- not like fscanf() file stream
            char* bufptr = strstr(scriptline, field);
            //strnset(bufptr, " ", strlen(field));
            for (c=0; c<strlen(field); c++) {
                bufptr[c] = ' ';
                }
            chbuf[0] = '\0';
            toggle = false;
            if (strncmp(field, "CAM", 3) == 0)
                sprintf(chbuf, "A");
            else if (strncmp(field, "PRJ", 3) == 0)
                sprintf(chbuf, "B");
            else if (strncmp(field, "SEQ", 3) == 0) {
                sprintf(chbuf, "H");
                sscanf(scriptline, "%s", &field2);
                value = (strstr(field2, "OFF")) ? 0 : 1;
                toggle = true;
                }
            else if (strncmp(field, "SYN", 3) == 0) {
                sprintf(chbuf, "D");
                sscanf(scriptline, "%s", &field2);
                value = (strstr(field2, "OFF")) ? 0 : 1;
                toggle = true;
                }
            else if (strncmp(field, "DIR", 3) == 0) {
                sprintf(chbuf, "-");
                sscanf(scriptline, "%s", &field2);
                value = (strstr(field2, "REV")) ? 0 : 1;
                toggle = true;
                }
            else if (strncmp(field, "FRM", 3) == 0) {
                sscanf(scriptline, "%d", &value);
                sprintf(chbuf, "E%d\rR", value);
                }
            else if (strncmp(field, "OUT", 3) == 0) {
                sscanf(scriptline, "%d", &value);
                sprintf(chbuf, "PE%d\rR", value);
                }
            else if (strncmp(field, "CTR", 3) == 0) {
                sscanf(scriptline, "%d", &value);
                sprintf(chbuf, "F%d\r", value);
                }
            else if (strncmp(field, "ALT", 3) == 0) {
                sscanf(scriptline, "%d %d", &value, &value2);
                sprintf(chbuf, "PG%d\r%d\r", value, value2);
                }
            else if (strncmp(field, "STP", 3) == 0) {
                sscanf(scriptline, "%d %d", &value, &value2);
                sprintf(chbuf, "PF%d\r%d\r", value, value2);
                }
            else if (strncmp(field, "SKP", 3) == 0) {
                sscanf(scriptline, "%d %d", &value, &value2);
                sprintf(chbuf, "PH%d\r%d\r", value, value2);
                }
            else if (strncmp(field, "EXP", 3) == 0) {
                sscanf(scriptline, "%d.%d", &value, &value2);
                sprintf(chbuf, "PA%d.%d\r", value, value2);
                }
            else if (strncmp(field, "SPD", 3) == 0) {
                sscanf(scriptline, "%d.%d", &value, &value2);
                sprintf(chbuf, "PC%d.%d\r", value, value2);
                }
            if (strlen(chbuf) == 0)
                continue;
            // Output command string to ThingM, and wait for response if any
            OutputSerialDevice(fileDescriptor, chbuf);
            while (InputSerialDevice(fileDescriptor, inbuf))
                printf("Reply:   %s\n", inbuf);
            // Toggle commands need feedback for correct state
            if (toggle) {
                toggle = false;
                if ((value && strstr(inbuf, "-")) || (!value && strstr(inbuf, "+")))
                    sprintf(chbuf, "-\r");
                else
                    sprintf(chbuf, "\r");
                // Output toggle command again for correct state
                OutputSerialDevice(fileDescriptor, chbuf);
                while (InputSerialDevice(fileDescriptor, inbuf))
                    printf("Reply:   %s\n", inbuf);
                }
            }
        }
    fclose(scriptfile);
    printf("End of file detected.\n");
        
    CloseSerialPort(fileDescriptor);
    printf("Serial port closed.\n");
        
    return EX_OK;
}
