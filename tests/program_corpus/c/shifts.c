/* v1.36.0 (R-29): il tipo di uno scorrimento e' quello dell'operando sinistro. */
#include <stdio.h>
unsigned v = 7u, u = 3000000000u;
int main(void) {
    int c = 2100000011, n = 30;
    unsigned short s = 65535;
    unsigned char b = 200;
    printf("%u %x\n", v << n, v << 30);
    printf("%x\n", (v << (c & 31)) * (u - v));
    printf("%u %u\n", u >> 3, (u << 4) >> 4);
    printf("%d %d\n", s << 4, b << 25 >> 25);
    printf("%d\n", 1 << (long long)20);
    unsigned w = u;
    w <<= 3;
    printf("%u\n", w);
    unsigned long long k = 1ull << 40;
    printf("%llu %u\n", k, (unsigned)k);
    return 0;
}
