
#include <stdio.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <conio.h>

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
    char		bsdPath[ MAXPATHLEN ] = "";
    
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
        ch = _getch();
        printf("%c\n", ch);
        chbuf[c] = ch;
        chbuf[++c] = '\0';
        // output ThingM command key immediately
        OutSio(&chbuf[c-1]);
        if (InSio(inbuf))
            printf("%s\n", inbuf);
        if (ch == '\r' || ch == 'R') {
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
