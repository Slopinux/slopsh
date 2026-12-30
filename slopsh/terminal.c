#include "shell.h"

#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

int sh_is_terminal(int fd)
{
    struct termios modes;
    return tcgetattr(fd, &modes) == 0;
}

/*
 * Starts a new line if the output on the terminal does not end with one, so that the
 * prompt begins in the first column. The kernel's line discipline counts the column of
 * everything that is written to the terminal, and with ONOCR it drops a carriage return in
 * the first column. OCRNL makes a newline of one that it does not drop. So the terminal
 * itself is not asked, and on an empty line nothing is written (slopsh-003).
 */
void sh_terminal_new_line(void)
{
    static const tcflag_t flags[] = {ONOCR | OCRNL, ONOCR};
    struct termios saved;
    if (tcgetattr(2, &saved) < 0)
        return;
    struct termios mode = saved;
    for (size_t i = 0; i < sizeof flags / sizeof flags[0]; i++) {
        mode.c_oflag = (saved.c_oflag & ~(tcflag_t)OCRNL) | OPOST | flags[i];
        if (tcsetattr(2, TCSANOW, &mode) < 0 || write(2, "\r", 1) < 0)
            break;                     /* writing the prompt reports a lost terminal */
    }
    (void)tcsetattr(2, TCSANOW, &saved);
}

unsigned sh_terminal_columns(void)
{
    struct winsize size;
    if (ioctl(2, TIOCGWINSZ, &size) < 0 || size.ws_col == 0)
        return 80;                    /* serial console with no reported size */
    return size.ws_col;
}
