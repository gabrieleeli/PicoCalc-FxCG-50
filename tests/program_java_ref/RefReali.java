// Tabelle del JDK (QJ28): Double.toString e Float.toString su valori pseudo-casuali
public class RefReali {
    static long x = 0x9E3779B97F4A7C15L;
    static long next() { x ^= x << 13; x ^= x >>> 7; x ^= x << 17; return x; }
    public static void main(String[] args) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < 1500; i++) {
            long b = next();
            double d = Double.longBitsToDouble(b);
            if (Double.isNaN(d)) continue;
            sb.append(d).append(' ').append((float) d).append('\n');
        }
        for (int i = 0; i < 1500; i++) {
            long m = next() >>> 40;
            int e = (int) ((next() >>> 59) & 31) - 16;
            double d = m * Math.pow(10, e);
            sb.append(d).append(' ').append((float) d).append(' ').append(-d / 3).append('\n');
        }
        for (int k = 0; k <= 30; k++) sb.append(1.0 / (1 << k)).append(' ').append(Math.pow(10, k)).append(' ').append(Math.pow(10, -k)).append(' ').append((float) Math.pow(10, k)).append('\n');
        double[] speciali = {0.0, -0.0, 1.0, 0.1, 0.2, 0.3, 1e-3, 1e-4, 1e7, 1e-7, 123456789.0, 1234567890123.0, Double.MIN_VALUE, Double.MAX_VALUE, Double.MIN_NORMAL, 4.35, 2.675, 1e23, 9007199254740993.0, 1.0 / 3, 2.0 / 3, Math.PI, Math.E};
        for (double d : speciali) sb.append(d).append(' ').append((float) d).append(' ').append(Double.doubleToLongBits(d)).append(' ').append(Float.floatToIntBits((float) d)).append('\n');
        System.out.print(sb);
    }
}
