import java.util.*;

// java.util.Random con il seme: le stesse sequenze del JDK
public class Casuali {
    public static void main(String[] args) {
        Random r = new Random(42);
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < 10; i++) sb.append(r.nextInt(100)).append(' ');
        System.out.println(sb.toString().trim());
        System.out.println(r.nextInt() + " " + r.nextLong() + " " + r.nextBoolean() + " " + r.nextDouble() + " " + r.nextFloat());
        System.out.println(r.nextGaussian() + " " + r.nextGaussian());
        System.out.println(r.nextInt(5, 10) + " " + r.nextInt(1 << 20) + " " + r.nextInt(7));
        Random dado = new Random(2024);
        int[] facce = new int[6];
        for (int i = 0; i < 6000; i++) facce[dado.nextInt(6)]++;
        System.out.println(Arrays.toString(facce));
        List<Integer> mazzo = new ArrayList<>();
        for (int i = 1; i <= 10; i++) mazzo.add(i);
        Collections.shuffle(mazzo, new Random(7));
        System.out.println(mazzo);
        Random a = new Random(123), b = new Random(123);
        boolean uguali = true;
        for (int i = 0; i < 100; i++) if (a.nextDouble() != b.nextDouble()) uguali = false;
        System.out.println(uguali);
        r.setSeed(42);
        System.out.println(r.nextInt(100));
        double s = 0;
        Random m = new Random(99);
        for (int i = 0; i < 1000; i++) s += m.nextDouble();
        System.out.printf("%.6f%n", s / 1000);
        byte[] bytes = new byte[6];
        new Random(5).nextBytes(bytes);
        System.out.println(Arrays.toString(bytes));
    }
}
