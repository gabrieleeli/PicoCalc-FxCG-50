// Panoramica di Scanner (hasNextInt, next, nextLine, nextDouble), classi astratte e Comparable, finally,
// eccezioni dell'utente, multi-catch, array 2D, Arrays.sort di un intervallo e binarySearch, memoizzazione con
// HashMap<Long, Long>, operazioni sui bit, identita' di Integer e String, Files, PrintWriter, generici con
// limiti, Comparator.comparing con un riferimento a metodo; Classe.x() con un campo static x
import java.io.*;
import java.nio.file.*;
import java.util.*;
public class PanoramicaOggetti {
    static abstract class Animale implements Comparable<Animale> {
        protected final String nome; private static int contati = 0;
        Animale(String nome) { this.nome = nome; contati++; }
        abstract String verso();
        public int compareTo(Animale o) { return nome.compareTo(o.nome); }
        @Override public String toString() { return nome + "(" + verso() + ")"; }
        static int contati() { return contati; }
    }
    static class Cane extends Animale { Cane(String n) { super(n); } String verso() { return "bau"; } }
    static class Gatto extends Animale { Gatto(String n) { super(n); } String verso() { return "miao"; } @Override public String toString() { return "Gatto " + super.toString(); } }
    static class Errore extends Exception { final int codice; Errore(String m, int c) { super(m); codice = c; } }
    static class Coppia<K extends Comparable<K>, V> { final K k; final V v; Coppia(K k, V v) { this.k = k; this.v = v; } K chiave() { return k; } public String toString() { return k + "=" + v; } }
    static Map<Long, Long> memo = new HashMap<>();
    static long fib(long n) { if (n < 2) return n; Long m = memo.get(n); if (m != null) return m; long r = fib(n - 1) + fib(n - 2); memo.put(n, r); return r; }
    static int verifica(int x) throws Errore { if (x < 0) throw new Errore("negativo", x); return x * 2; }
    static String prova(int x) {
        StringBuilder s = new StringBuilder();
        try { s.append(verifica(x)); return s.append(" ok").toString(); }
        catch (Errore e) { s.append("errore ").append(e.getMessage()).append(' ').append(e.codice); return s.toString(); }
        finally { s.append(" [finally]"); System.out.println("finally " + x + " " + s); }
    }
    public static void main(String[] args) throws IOException {
        Scanner in = new Scanner(System.in);
        int somma = 0, n = 0;
        while (in.hasNextInt()) { somma += in.nextInt(); n++; }
        String parola = in.hasNext() ? in.next() : "-";
        in.nextLine();
        String riga = in.hasNextLine() ? in.nextLine() : "-";
        double d = in.nextDouble();
        System.out.printf("somma %d di %d, parola %s, riga '%s', d %.3f%n", somma, n, parola, riga, d);
        List<Animale> zoo = new ArrayList<>(List.of(new Gatto("Tom"), new Cane("Rex"), new Cane("Ace")));
        Collections.sort(zoo);
        System.out.println(zoo + " " + Animale.contati());
        System.out.println(prova(5) + " | " + prova(-3));
        try { Object o = "x"; Integer i = (Integer) o; }
        catch (ClassCastException | NullPointerException e) { System.out.println(e.getClass().getSimpleName()); }
        int[][] m = new int[3][4];
        for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) m[i][j] = i * j;
        System.out.println(Arrays.deepToString(m) + " " + m[2].length);
        int[] a = {9, 4, 7, 1, 8, 2};
        Arrays.sort(a, 1, 4);
        System.out.println(Arrays.toString(a) + " " + Arrays.binarySearch(new int[]{1, 3, 5, 7}, 5) + " " + Arrays.binarySearch(new int[]{1, 3, 5, 7}, 4));
        System.out.println(fib(90) + " " + memo.size());
        System.out.println(Integer.bitCount(255) + " " + Integer.toBinaryString(42) + " " + Long.toHexString(-1L) + " " + (5 & 3) + " " + (5 ^ 3) + " " + (~5) + " " + (-8 >> 1) + " " + (-8 >>> 28));
        Integer x1 = 127, x2 = 127, y1 = 128, y2 = 128;
        String s1 = "ab", s2 = "a" + "b", s3 = new String("ab");
        System.out.println((x1 == x2) + " " + (y1 == y2) + " " + y1.equals(y2) + " " + (s1 == s2) + " " + (s1 == s3) + " " + (s1 == s3.intern()));
        Path p = Path.of("prova.txt");
        Files.write(p, List.of("uno", "due", "tre"));
        List<String> righe = Files.readAllLines(p);
        System.out.println(righe + " " + Files.exists(p) + " " + righe.get(1).toUpperCase());
        try (PrintWriter w = new PrintWriter(new FileWriter("b.txt"))) { for (int i = 1; i <= 3; i++) w.printf("%d:%s%n", i, "x".repeat(i)); }
        try (BufferedReader r = new BufferedReader(new FileReader("b.txt"))) { String l; int c = 0; while ((l = r.readLine()) != null) c += l.length(); System.out.println("caratteri " + c); }
        List<Coppia<String, Integer>> cp = new ArrayList<>();
        cp.add(new Coppia<>("pera", 3)); cp.add(new Coppia<>("mela", 5));
        cp.sort(Comparator.comparing(Coppia::chiave));
        System.out.println(cp);
        char[] cs = "dcba".toCharArray(); Arrays.sort(cs);
        System.out.println(new String(cs) + String.valueOf(cs, 1, 2) + " " + Character.getNumericValue('7') + " " + (char) 65 + " " + ('a' + 1) + " " + (char) ('a' + 1));
        long fatt = 1; for (int i = 1; i <= 25; i++) fatt *= i;
        System.out.println(fatt + " " + Long.MAX_VALUE + " " + Math.floorDiv(-7, 2) + " " + (-7 / 2) + " " + 7.0 / 0 + " " + 0.0 / 0 + " " + (0.1 + 0.2) + " " + (float) 0.1 + " " + 1e20 + " " + 100.0 + " " + 1e-5);
    }
}
