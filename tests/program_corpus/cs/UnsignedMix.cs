// v1.36.0 (R-29, R-30): uint con costanti int e scorrimenti.
using System;
class UnsignedMix {
    static void Main() {
        uint u = 4294967295, v = 7;
        u = u % 15 + 1;
        Console.WriteLine(u);
        uint max = 4294967295;
        Console.WriteLine(max + 1);
        Console.WriteLine(max * 2);
        Console.WriteLine(v << 30);
        Console.WriteLine((v << 30) >> 28);
        Console.WriteLine(max > 0 ? max : 1);
        int i = -1;
        Console.WriteLine(max + i);
        Console.WriteLine(v - 8);
        ulong big = 18446744073709551615;
        Console.WriteLine(big / 2 + 1);
        Console.WriteLine((v & 3) == 3);
        const int five = 5;
        uint w = v * five;
        w += 1;
        w <<= 29;
        Console.WriteLine(w);
    }
}
