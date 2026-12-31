// v1.36.0 (R-29): int << long resta un int.
public class ShiftTypes {
    public static void main(String[] args) {
        int a = 1, n = -5;
        long k = 40L, x = 3;
        System.out.println(a << k);
        System.out.println(a << 33);
        System.out.println(x << a);
        System.out.println(x << 62);
        System.out.println(n >>> 28L);
        System.out.println(n >> 1L);
        byte b = (byte) 200;
        System.out.println(b << 2);
        System.out.println(b >>> 28);
        a <<= 35L;
        System.out.println(a);
        System.out.println((char) ('A' + 1) + " " + ('A' << 1));
    }
}
