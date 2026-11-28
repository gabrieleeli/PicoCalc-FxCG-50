// Integer, Long, Character, Math: conversioni, basi, bit, primi, divisori
public class Numeri {
    static boolean primo(long n) {
        if (n < 2) return false;
        for (long d = 2; d * d <= n; d++) if (n % d == 0) return false;
        return true;
    }
    static String romano(int n) {
        int[] v = {1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1};
        String[] s = {"M", "CM", "D", "CD", "C", "XC", "L", "XL", "X", "IX", "V", "IV", "I"};
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < v.length; i++) while (n >= v[i]) { n -= v[i]; sb.append(s[i]); }
        return sb.toString();
    }
    static int sommaCifre(long n) { int s = 0; for (n = Math.abs(n); n > 0; n /= 10) s += (int) (n % 10); return s; }
    public static void main(String[] args) {
        StringBuilder primi = new StringBuilder();
        int conta = 0;
        for (int i = 2; conta < 15; i++) if (primo(i)) { primi.append(i).append(' '); conta++; }
        System.out.println(primi.toString().trim() + " | " + primo(1_000_000_007L) + " " + primo(1_000_000_001L));
        System.out.println(Integer.toString(255, 2) + " " + Integer.toString(255, 16) + " " + Integer.toString(-255, 7) + " " + Integer.parseInt("ff", 16) + " " + Integer.parseInt("-1010", 2) + " " + Long.parseLong("777", 8));
        System.out.println(Integer.toBinaryString(-8).length() + " " + Integer.toOctalString(64) + " " + Long.toHexString(-1L) + " " + Integer.toHexString(Integer.MIN_VALUE));
        System.out.println(Integer.bitCount(255) + " " + Integer.highestOneBit(100) + " " + Integer.lowestOneBit(100) + " " + Integer.numberOfLeadingZeros(1) + " " + Integer.numberOfTrailingZeros(64) + " " + Integer.reverse(1) + " " + Integer.rotateLeft(1, 33) + " " + Long.bitCount(-1L));
        System.out.println(Integer.compare(3, 7) + " " + Integer.signum(-9) + " " + Integer.max(4, 9) + " " + Integer.sum(2, 3) + " " + Long.compare(5, 5) + " " + Double.compare(0.0, -0.0) + " " + Boolean.compare(true, false) + " " + Character.compare('a', 'b'));
        System.out.println(Math.floorDiv(-7, 2) + " " + Math.floorMod(-7, 2) + " " + (-7 / 2) + " " + (-7 % 2) + " " + Math.abs(Integer.MIN_VALUE) + " " + Math.hypot(3, 4) + " " + Math.cbrt(27) + " " + Math.log10(1000) + " " + Math.exp(0) + " " + Math.toDegrees(Math.PI));
        System.out.println(Math.sin(Math.PI / 6) + " " + Math.cos(0) + " " + Math.atan2(1, 1) + " " + Math.log(Math.E) + " " + Math.signum(-2.5) + " " + Math.rint(2.5) + " " + Math.round(2.4f) + " " + Math.round(-0.5));
        System.out.println(Math.addExact(2, 3) + " " + Math.multiplyExact(4L, 5L) + " " + Math.clamp(15, 0, 10) + " " + Math.min(-0.0, 0.0) + " " + Math.max(Double.NaN, 1));
        try { Math.addExact(Integer.MAX_VALUE, 1); } catch (ArithmeticException e) { System.out.println(e.getMessage()); }
        try { Math.toIntExact(1L << 40); } catch (ArithmeticException e) { System.out.println(e.getMessage()); }
        System.out.println(romano(1994) + " " + romano(2024) + " " + romano(3999) + " " + sommaCifre(-98765L));
        System.out.println(Character.isLetterOrDigit('_') + " " + Character.isAlphabetic('k') + " " + (int) Character.forDigit(11, 16) + " " + Character.digit('7', 8) + " " + Character.toChars(65)[0] + " " + Character.toString(66) + " " + Character.valueOf('z'));
        Integer a = 127, b = 127, c = 128, d = 128;
        Long e = 127L, f = 127L;
        System.out.println((a == b) + " " + (c == d) + " " + c.equals(d) + " " + (e == f) + " " + e.equals(127L) + " " + e.equals(127) + " " + Integer.valueOf(5).hashCode() + " " + Long.valueOf(1L << 32).hashCode() + " " + Double.valueOf(1.5).hashCode() + " " + Boolean.TRUE.hashCode());
        System.out.println(Double.isNaN(0.0 / 0) + " " + Double.isInfinite(1 / 0.0) + " " + Double.MIN_VALUE + " " + Float.MAX_VALUE + " " + (0.1f + 0.2f) + " " + (float) 1 / 3 + " " + 100.0f / 3 + " " + (double) (100.0f / 3));
        long fatt = 1;
        for (int i = 2; i <= 25; i++) fatt *= i;
        System.out.println(fatt + " " + Long.MAX_VALUE + " " + (Long.MAX_VALUE + 1) + " " + (int) 3_000_000_000L + " " + (short) 40000 + " " + (byte) -129 + " " + (char) -1 + 0);
        System.out.println(Integer.valueOf("42") + Integer.parseInt("+7") + " " + Double.valueOf("1e3") + " " + Boolean.parseBoolean("TRUE") + " " + Short.parseShort("-123") + " " + Byte.parseByte("12"));
    }
}
