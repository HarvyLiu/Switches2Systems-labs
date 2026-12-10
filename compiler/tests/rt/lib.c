/*
 * lib.c: putchar for the test programs (course code; given). It stores
 * the byte to CONSOLE_OUT, the course machine's console. A program that
 * s2cc compiles declares it as
 *     int putchar(int c);
 */
int putchar(int c);

int putchar(int c)
{
    *(volatile unsigned char *)0xffff0000u = (unsigned char)c;
    return c;
}
