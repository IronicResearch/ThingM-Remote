#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <stdlib.h>
#include <stdbool.h>

#include "SerialPortIO.h"

#define EX_OK               0
#define EX_IOERR            EIO
#define EX_UNAVAILABLE      ENOENT

#define MAXPATHLEN          _MAX_PATH

int main(int argc, char *argv[])
{
    int			fileDescriptor;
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
    bool		toggle = false;
    
    printf("SerialScript.exe <script filename> [<COM port>]\n");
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
    
    // Get COM port too if 2nd argument
    if (argc > 2) {
        strcpy(bsdPath, argv[2]);
    }

    // Now open the serial port we found, and initialize the serial device if available
    fileDescriptor = InitSio(bsdPath);
    if (EX_OK != fileDescriptor) {
        printf("Serial Device %s could not be opened.\n", bsdPath);
        return EX_IOERR;
    }
    printf("Serial Device %s opened.\n", bsdPath);
    
    // Empty the input buffer prior to command dialog
    while (InSio(inbuf));
    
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
            OutSio(chbuf);
            while (InSio(inbuf))
                printf("Reply:   %s\n", inbuf);
            // Toggle commands need feedback for correct state
            if (toggle) {
                toggle = false;
                if ((value && strstr(inbuf, "-")) || (!value && strstr(inbuf, "+")))
                    sprintf(chbuf, "-\r");
                else
                    sprintf(chbuf, "\r");
                // Output toggle command again for correct state
                OutSio(chbuf);
                while (InSio(inbuf))
                    printf("Reply:   %s\n", inbuf);
                }
            }
        }
    fclose(scriptfile);
    printf("End of file detected.\n");
        
    ExitSio();
    printf("Serial port closed.\n");
        
    return EX_OK;
}
