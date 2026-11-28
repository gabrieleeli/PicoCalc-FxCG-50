// Tabelle del JDK (QJ28): String.format (java.util.Formatter) con Locale en_US
public class RefFormati {
    static long x = 0x2545F4914F6CDD1DL;
    static long next() { x ^= x << 13; x ^= x >>> 7; x ^= x << 17; return x; }
    public static void main(String[] args) {
        StringBuilder sb = new StringBuilder();
        String[] interi = {"%d", "%5d", "%-6d|", "%05d", "%,d", "%+d", "% d", "%x", "%X", "%o", "%08X", "%(d", "%,15d"};
        String[] reali = {"%f", "%.0f", "%.1f", "%.2f", "%.3f", "%10.3f", "%-10.2f|", "%+.2f", "%e", "%.3e", "%E", "%g", "%.3g", "%,.2f", "%012.4f", "%(.2f"};
        for (int i = 0; i < 300; i++) {
            long v = next();
            int iv = (int) v;
            long lv = v >> (int) ((next() >>> 58) & 63);
            for (String f : interi) sb.append(String.format(f, iv)).append(' ').append(String.format(f, lv)).append(' ');
            sb.append('\n'); System.out.print(sb); sb.setLength(0);
            double d = (next() >>> 11) * 0x1.0p-53 * Math.pow(10, (int) ((next() >>> 60) & 15) - 6) * (v < 0 ? -1 : 1);
            for (String f : reali) sb.append(String.format(f, d)).append(' ');
            sb.append('\n'); System.out.print(sb); sb.setLength(0);
        }
        double[] casi = {0.5, 1.5, 2.5, -0.5, 0.125, 0.0625, 1.005, 2.675, 1e-10, 123456.789, 9.999, 0.0, -0.0, 1e100, 3.14159};
        for (double d : casi) for (String f : reali) sb.append(String.format(f, d)).append(' ');
        sb.append('\n'); System.out.print(sb); sb.setLength(0);
        sb.append(String.format("%s|%10s|%-10s|%.2s|%S|%c|%b|%B|%%|%n", "testo", "dx", "sx", "tronca", "maiu", 'z', true, false));
        sb.append(String.format("%s %s %s %s", null, 1.5f, new int[0].length, java.util.List.of(1, 2)));
        sb.append(String.format("|%3$s %1$s %2$s|", "a", "b", "c")).append(String.format("%h|%x|", "ciao", -1L));
        System.out.println(sb);
    }
}
