#include <stdio.h>
#include <ctype.h>
#include <errno.h>
#include <unistd.h>
#include <sys/select.h>
#include <string.h>
#include "input.h"

static int bracketedPasteActive = 0;

int pasteIsActive(void)
{
    return bracketedPasteActive;
}

void pasteSetState(int active)
{
    bracketedPasteActive = active;
}

KeyEvent decodeKeyChar(char c)
{
    KeyEvent event;
    event.key = 0;
    event.modifiers = 0;

    /*
     * Enter / Newline keys:
     * In standard terminals, Enter transmits '\r' (ASCII 13) or '\n' (ASCII 10).
     * These must not be treated as Ctrl+M or Ctrl+J.
     */
    if (c == '\r' || c == '\n')
    {
        event.key = '\r';
        event.modifiers = 0;
        return event;
    }

    /*
     * Tab key:
     * In standard terminals, Tab transmits '\t' (ASCII 9).
     * This must not be treated as Ctrl+I.
     */
    if (c == '\t')
    {
        event.key = '\t';
        event.modifiers = 0;
        return event;
    }

    /*
     * Backspace key:
     * Terminals send 127 (DEL) or 8 (BS).
     * Standardize to 127 with no modifiers.
     */
    if (c == 127 || c == 8)
    {
        event.key = 127;
        event.modifiers = 0;
        return event;
    }

    /*
     * CTRL handling:
     * Ctrl+A ... Ctrl+Z (excluding Enter, Tab, Backspace handled above)
     */
    if (c >= 1 && c <= 26)
    {
        event.key = 'a' + c - 1;
        event.modifiers = MOD_CTRL;
        return event;
    }

    /* Ctrl+` (NUL) for CMD_TERMINAL_TOGGLE; Ctrl+Space uses modifyOtherKeys/CSI u */
    if (c == 0)
    {
        event.key = '`';
        event.modifiers = MOD_CTRL;
        return event;
    }

    if (c == 28)
    {
        event.key = '\\';
        event.modifiers = MOD_CTRL;
        return event;
    }

    /* Ctrl+] (GS) */
    if (c == 29)
    {
        event.key = ']';
        event.modifiers = MOD_CTRL;
        return event;
    }

    if (c == 31)
    {
        event.key = '-';
        event.modifiers = MOD_CTRL;
        return event;
    }

    /*
     * Normal printable / multi-byte character
     */
    event.key = (unsigned char)c;
    return event;
}

static int readByteWithTimeout(char *out, int timeoutMs)
{
    fd_set set;
    struct timeval tv;
    int ready;

    do
    {
        FD_ZERO(&set);
        FD_SET(STDIN_FILENO, &set);
        tv.tv_sec = timeoutMs / 1000;
        tv.tv_usec = (timeoutMs % 1000) * 1000;
        ready = select(STDIN_FILENO + 1, &set, NULL, NULL, &tv);
    } while (ready == -1 && errno == EINTR);

    if (ready <= 0)
        return 0;

    ssize_t n;
    do
    {
        n = read(STDIN_FILENO, out, 1);
    } while (n == -1 && errno == EINTR);

    return (n == 1) ? 1 : 0;
}

static int decodeCsiModifier(int mod)
{
    if (mod < 2)
        return 0;
    int bits = mod - 1;
    int m = 0;
    if (bits & 1) m |= MOD_SHIFT;
    if (bits & 2) m |= MOD_ALT;
    if (bits & 4) m |= MOD_CTRL;
    return m;
}

static KeyEvent withExtraAlt(KeyEvent ev, int extraAlt)
{
    if (extraAlt && ev.key > 0)
        ev.modifiers |= MOD_ALT;
    return ev;
}

static KeyEvent normalizeCodeKey(int code, int m, int extraAlt)
{
    KeyEvent ev = { 0, 0 };
    if (code == '\n')
        code = '\r';
    if (code == 8)
        code = 127;
    if ((m & MOD_SHIFT) && code >= 'A' && code <= 'Z')
        code = tolower((unsigned char)code);
    if (code == '\t' && m == MOD_SHIFT)
    {
        ev.key = BACKTAB;
        ev.modifiers = 0;
    }
    else
    {
        ev.key = code;
        ev.modifiers = m;
    }
    return withExtraAlt(ev, extraAlt);
}

static int mapTildeKey(int num)
{
    switch (num)
    {
        case 1:
        case 7:  return HOME_KEY;
        case 2:  return INSERT_KEY;
        case 3:  return DELETE_KEY;
        case 4:
        case 8:  return END_KEY;
        case 5:  return PAGE_UP;
        case 6:  return PAGE_DOWN;
        case 11: return KEY_F1;
        case 12: return KEY_F2;
        case 13: return KEY_F3;
        case 14: return KEY_F4;
        case 15: return KEY_F5;
        case 17: return KEY_F6;
        case 18: return KEY_F7;
        case 19: return KEY_F8;
        case 20: return KEY_F9;
        case 21: return KEY_F10;
        case 23: return KEY_F11;
        case 24: return KEY_F12;
        default: return 0;
    }
}

static int mapCsiFinalKey(char ch)
{
    switch (ch)
    {
        case 'A': return ARROW_UP;
        case 'B': return ARROW_DOWN;
        case 'C': return ARROW_RIGHT;
        case 'D': return ARROW_LEFT;
        case 'H': return HOME_KEY;
        case 'F': return END_KEY;
        case 'P': return KEY_F1;
        case 'Q': return KEY_F2;
        case 'R': return KEY_F3;
        case 'S': return KEY_F4;
        default:  return 0;
    }
}

KeyEvent readKey(void)
{
    KeyEvent event;
    event.key = 0;
    event.modifiers = 0;

    char c;
    ssize_t n = read(STDIN_FILENO, &c, 1);
    if (n == -1 && errno == EINTR)
    {
        /* Signal wakeup (e.g. SIGWINCH): return no-op so caller can redraw. */
        return event;
    }
    if (n <= 0)
    {
        event.key = -1;
        return event;
    }

    if (c == '\x1b')
    {
        char seq[32];

        if (!readByteWithTimeout(&seq[0], 30))
        {
            event.key = 27;
            return event;
        }

        /* ESC followed by another ESC (e.g. Alt + escape sequence) */
        int extraAlt = 0;
        if (seq[0] == '\x1b')
        {
            extraAlt = 1;
            if (!readByteWithTimeout(&seq[0], 30))
            {
                event.key = 27;
                return event;
            }
        }

        /* SS3 sequence (\033O...) for keypad / function keys */
        if (seq[0] == 'O')
        {
            if (readByteWithTimeout(&seq[1], 30))
            {
                int target = mapCsiFinalKey(seq[1]);
                if (target != 0)
                {
                    event.key = target;
                    return withExtraAlt(event, extraAlt);
                }
                if (seq[1] >= 'a' && seq[1] <= 'd')
                {
                    event.key = mapCsiFinalKey((char)('A' + (seq[1] - 'a')));
                    event.modifiers = MOD_CTRL;
                    return withExtraAlt(event, extraAlt);
                }
            }
            event.key = 'O';
            event.modifiers = MOD_ALT;
            return withExtraAlt(event, extraAlt);
        }

        /* OSC sequence (\033]...) vs Alt+] */
        if (seq[0] == ']')
        {
            char next;
            if (readByteWithTimeout(&next, 10))
            {
                if (next >= '0' && next <= '9')
                {
                    char prev = next;
                    char ch;
                    while (readByteWithTimeout(&ch, 20))
                    {
                        if (ch == '\x07' || (prev == '\x1b' && ch == '\\'))
                            break;
                        prev = ch;
                    }
                    return readKey();
                }
            }
            event.key = ']';
            event.modifiers = MOD_ALT;
            return withExtraAlt(event, extraAlt);
        }

        /* ALT + key */
        if (seq[0] != '[')
        {
            unsigned char uc = (unsigned char)seq[0];
            if (uc >= 'A' && uc <= 'Z')
            {
                event.key = tolower(uc);
                event.modifiers = MOD_ALT | MOD_SHIFT;
                return withExtraAlt(event, extraAlt);
            }
            if ((uc >= 1 && uc <= 26) || uc == 0 || uc == 28 ||
                uc == 29 || uc == 31 || uc == 127 || uc == 8 || uc == '\t')
            {
                event = decodeKeyChar((char)uc);
                event.modifiers |= MOD_ALT;
                return withExtraAlt(event, extraAlt);
            }
            event.key = uc;
            event.modifiers = MOD_ALT;
            return withExtraAlt(event, extraAlt);
        }

        /* CSI sequence (\033[...) */
        if (!readByteWithTimeout(&seq[1], 30))
        {
            event.key = '[';
            event.modifiers = MOD_ALT;
            return withExtraAlt(event, extraAlt);
        }

        /* X10 mouse event (\033[M + 3 payload bytes) */
        if (seq[1] == 'M')
        {
            char mouse[3];
            for (int i = 0; i < 3; i++)
                readByteWithTimeout(&mouse[i], 20);
            return readKey();
        }

        int len = 2;
        if (!(seq[1] >= 0x40 && seq[1] <= 0x7E))
        {
            while (len < (int)sizeof(seq) - 1)
            {
                if (!readByteWithTimeout(&seq[len], 30))
                    break;

                char ch = seq[len++];
                if (ch >= 0x40 && ch <= 0x7E)
                    break;
            }

            /* Drain overlong CSI sequences (>31 bytes) cleanly. */
            if (len == (int)sizeof(seq) - 1 &&
                !(seq[len - 1] >= 0x40 && seq[len - 1] <= 0x7E))
            {
                char dump;
                while (readByteWithTimeout(&dump, 10))
                {
                    if (dump >= 0x40 && dump <= 0x7E)
                        break;
                }
            }
        }

        seq[len] = '\0';

        /* Bracketed paste mode start / end */
        if (strcmp(seq, "[200~") == 0)
        {
            pasteSetState(1);
            return readKey();
        }

        if (strcmp(seq, "[201~") == 0)
        {
            pasteSetState(0);
            return readKey();
        }

        /* SGR mouse event (\033[<...M / m) */
        if (seq[1] == '<' && (seq[len - 1] == 'M' || seq[len - 1] == 'm'))
            return readKey();

        int code = 0, mod = 0, consumed = 0;

        /* CSI 27 ; <mod> ; <code> ~ (modifyOtherKeys) */
        if (sscanf(seq, "[27;%d;%d~%n", &mod, &code, &consumed) == 2 && consumed == len)
            return normalizeCodeKey(code, decodeCsiModifier(mod), extraAlt);

        /* CSI <code> ; <mod> u (kitty / CSI u) */
        if (sscanf(seq, "[%d;%du%n", &code, &mod, &consumed) == 2 && consumed == len)
            return normalizeCodeKey(code, decodeCsiModifier(mod), extraAlt);

        /* CSI <code> u (unmodified CSI u) */
        if (sscanf(seq, "[%du%n", &code, &consumed) == 1 && consumed == len)
            return normalizeCodeKey(code, 0, extraAlt);

        /* CSI 1 ; <mod> I (Tab with modifiers) */
        if (sscanf(seq, "[1;%dI%n", &mod, &consumed) == 1 && consumed == len)
        {
            int m = decodeCsiModifier(mod);
            if (m == MOD_SHIFT)
            {
                event.key = BACKTAB;
                event.modifiers = 0;
            }
            else
            {
                event.key = '\t';
                event.modifiers = m;
            }
            return withExtraAlt(event, extraAlt);
        }

        /* CSI 1 ; <mod> Z (Backtab with modifiers) */
        if (sscanf(seq, "[1;%dZ%n", &mod, &consumed) == 1 && consumed == len)
        {
            int m = decodeCsiModifier(mod) | MOD_SHIFT;
            if (m == MOD_SHIFT)
            {
                event.key = BACKTAB;
                event.modifiers = 0;
            }
            else
            {
                event.key = '\t';
                event.modifiers = m;
            }
            return withExtraAlt(event, extraAlt);
        }

        /* Tilde sequences: CSI <num> ; <mod> ~ or CSI <num> ~ */
        int num = 0;
        mod = 1;
        consumed = 0;
        if ((sscanf(seq, "[%d;%d~%n", &num, &mod, &consumed) == 2 && consumed == len) ||
            (sscanf(seq, "[%d~%n", &num, &consumed) == 1 && consumed == len && (mod = 1)))
        {
            int targetKey = mapTildeKey(num);
            if (targetKey != 0)
            {
                event.key = targetKey;
                event.modifiers = decodeCsiModifier(mod);
                return withExtraAlt(event, extraAlt);
            }
        }

        /* rxvt Ctrl+Arrow: [5A..[5D */
        char ch = '\0';
        consumed = 0;
        if (sscanf(seq, "[5%c%n", &ch, &consumed) == 1 && consumed == len)
        {
            int targetKey = mapCsiFinalKey(ch);
            if (targetKey >= ARROW_LEFT && targetKey <= ARROW_DOWN)
            {
                event.key = targetKey;
                event.modifiers = MOD_CTRL;
                return withExtraAlt(event, extraAlt);
            }
        }

        /* rxvt Shift+Arrow: [a..[d */
        if (len == 2 && seq[1] >= 'a' && seq[1] <= 'd')
        {
            event.key = mapCsiFinalKey((char)('A' + (seq[1] - 'a')));
            event.modifiers = MOD_SHIFT;
            return withExtraAlt(event, extraAlt);
        }

        /* Plain or xterm-modified CSI <final> / CSI 1;<mod><final> */
        mod = 1;
        ch = '\0';
        consumed = 0;
        if (sscanf(seq, "[1;%d%c%n", &mod, &ch, &consumed) == 2 && consumed == len)
        {
            if (ch == 'Z')
            {
                int m = decodeCsiModifier(mod) | MOD_SHIFT;
                event.key = (m == MOD_SHIFT) ? BACKTAB : '\t';
                event.modifiers = (m == MOD_SHIFT) ? 0 : m;
                return withExtraAlt(event, extraAlt);
            }
            int targetKey = mapCsiFinalKey(ch);
            if (targetKey != 0)
            {
                event.key = targetKey;
                event.modifiers = decodeCsiModifier(mod);
                return withExtraAlt(event, extraAlt);
            }
        }
        else if (len == 2)
        {
            if (seq[1] == 'Z')
            {
                event.key = BACKTAB;
                return withExtraAlt(event, extraAlt);
            }
            int targetKey = mapCsiFinalKey(seq[1]);
            if (targetKey != 0)
            {
                event.key = targetKey;
                return withExtraAlt(event, extraAlt);
            }
        }

        return event;
    }

    return decodeKeyChar(c);
}
