import java.util.Random;

// Tabelle del JDK (QJ28): java.util.Random per molti semi e limiti
public class RefCasuali {
    public static void main(String[] args) {
        StringBuilder sb = new StringBuilder();
        int[] limiti = {1, 2, 3, 7, 10, 16, 100, 1000, 1 << 20, 1_000_000_007, Integer.MAX_VALUE};
        for (long seme = -5; seme < 60; seme++) {
            Random r = new Random(seme * 7919 + 13);
            sb.append(r.nextInt()).append(' ').append(r.nextLong()).append(' ').append(r.nextBoolean()).append(' ').append(r.nextDouble()).append(' ').append(r.nextFloat()).append(' ').append(r.nextGaussian());
            for (int b : limiti) sb.append(' ').append(r.nextInt(b));
            sb.append(' ').append(r.nextInt(-50, 50)).append(' ').append(r.nextLong()).append(' ').append(r.nextGaussian());
            sb.append('\n'); System.out.print(sb); sb.setLength(0);
        }
        Random r = new Random(0);
        long acc = 0;
        for (int i = 0; i < 20000; i++) acc = acc * 31 + r.nextInt(1000);
        sb.append(acc).append('\n');
        System.out.print(sb);
    }
}
