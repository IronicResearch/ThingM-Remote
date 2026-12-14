
#include <stdio.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

#define EX_OK               0
#define EX_IOERR            EIO
#define EX_UNAVAILABLE      ENOENT

#define MAXPATHLEN          255

int InitSio(char* portname);
int OutSio(char* outbuf);
int InSio(char* inbuf);
int ExitSio(void);

int main(int argc, char *argv[])
{
    int			fileDescriptor;
    char		bsdPath[ MAXPATHLEN ] = "COM2";
    
    char		ch;
    char		chbuf[255];
    char		inbuf[255];
    int			c = 0;
 
    if (argc > 1)
        strcpy(bsdPath, argv[1]);

    fileDescriptor = InitSio(bsdPath);
    if (EX_OK != fileDescriptor) {
        printf("Serial Device %s could not be opened.\n", bsdPath);
        return EX_IOERR;
    }
    printf("Serial Device %s opened.\n", bsdPath);
            
    // Added Terminal-style dialog (DaveM)
    printf("Serial Terminal Dialog (Escape key quits):\n");
    while  (InSio(inbuf))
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
            OutSio(chbuf);
            // Wait for ThingM response, if any
            while (InSio(inbuf))
                printf("%s\n", inbuf); 
            c = 0;
        }
    }
    while (ch != 0x1b);
    printf("Escape detected.\n");
        
    ExitSio();
    printf("Serial port closed.\n");
        
    return EX_OK;
}
