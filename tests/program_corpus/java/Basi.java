// Tipi, aritmetica di Java, conversioni, operatori, concatenazione
public class Basi {
    static final int N = 5;
    public static void main(String[] args) {
        int a = Integer.MAX_VALUE;
        System.out.println(a + 1);
        long l = 1L << 40;
        System.out.println(l + " " + (l >>> 3) + " " + (-l >> 2) + " " + (-1 >>> 28));
        System.out.println(7 / 2 + " " + (-7 / 2) + " " + (-7 % 3) + " " + 7.0 / 2 + " " + (-7.5 % 2));
        System.out.println(Integer.MIN_VALUE / -1);
        double d = 0.1 + 0.2;
        System.out.println(d + " " + (float) d + " " + 1.0f / 3 + " " + 100.0 + " " + 1e21 + " " + 1e-5 + " " + 123456789.0);
        System.out.println((int) 3.99 + " " + (int) -3.99 + " " + (int) Double.NaN + " " + (int) 1e20 + " " + (long) -1e30);
        System.out.println((char) 65 + " " + (int) 'z' + " " + (char) ('a' + 2) + " " + ('a' + 2));
        byte b = (byte) 200;
        short s = (short) 70000;
        System.out.println(b + " " + s + " " + (b & 0xFF));
        b += 100;
        char c = 'x';
        c += 1;
        System.out.println(b + " " + c);
        System.out.println(1 + 2 + "a" + 1 + 2 + 'c' + null + true + 1.5f);
        System.out.println(0.0 / 0 + " " + 1 / 0.0 + " " + -1 / 0.0 + " " + -0.0 + " " + (0.0 == -0.0));
        System.out.println(Math.sqrt(2) + " " + Math.pow(2, 10) + " " + Math.abs(-5) + " " + Math.max(3, 7L) + " " + Math.round(2.5) + " " + Math.round(-2.5) + " " + Math.floor(-1.1) + " " + Math.ceil(1.1));
        int x = 10;
        x += 5; x -= 3; x *= 2; x /= 5; x %= 3; x <<= 4; x >>= 1; x ^= 0xFF; x |= 1; x &= 0x7F;
        System.out.println(x);
        int i = 5;
        int j = i++ + ++i;
        System.out.println(i + " " + j);
        boolean t = true, f = false;
        System.out.println((t & f) + " " + (t | f) + " " + (t ^ t) + " " + !t + " " + (f || t && f));
        System.out.println(true ? 1 : 2.0);
        System.out.println(N * N + " " + Integer.toBinaryString(42) + " " + Integer.toHexString(-1) + " " + Long.toOctalString(8) + " " + Integer.parseInt("-123") + " " + Double.parseDouble("3.5e2"));
        System.out.println(Integer.MAX_VALUE + " " + Long.MIN_VALUE + " " + Double.MAX_VALUE + " " + Float.MIN_VALUE + " " + Character.MAX_VALUE + 0);
        System.out.printf("%d %5.2f %-6s| %08.3f %x %c %b %e %,d%n", 42, Math.PI, "ab", -3.14159, 255, 'q', true, 12345.678, 1234567);
        System.out.println(String.format("%3d|%-3d|%03d", 7, 7, 7) + String.format(" %.0f %.1f %10.4e", 2.5, 0.05, 6.02e23));
        int[] arr = {3, 1, 2};
        int somma = 0;
        for (int v : arr) somma += v;
        System.out.println("somma=" + somma);
        var lista = new int[N];
        for (int k = 0; k < lista.length; k++) lista[k] = k * k;
        System.out.println(java.util.Arrays.toString(lista));
    }
}
