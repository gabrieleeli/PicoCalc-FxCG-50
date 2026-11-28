// Panoramica dei punti delicati contro il JDK: ordine dell'inizializzazione (statici, campi, blocchi,
// this(...)), classe interna con Esterna.this, builder, classe anonima, lambda e classe locale con le
// catture, equals/hashCode dell'utente in HashSet e HashMap, wildcard (? extends, ? super) e limiti
// ricorsivi, risoluzione degli overload (int, long, Integer, Object, varargs), narrowing di +=, tipo del
// ternario, messaggi delle eccezioni, Optional.map dedotto dalla lambda, Predicate composti
import java.util.*;
import java.util.function.*;
public class PanoramicaAvanzata {
    private int conto = 10;
    class Interna { int doppio() { return conto * 2; } }
    static class Builder { private String nome = "?"; private int eta; Builder nome(String n) { nome = n; return this; } Builder eta(int e) { eta = e; return this; } String build() { return nome + ":" + eta; } }
    static final class Chiave {
        final String a; final int b;
        Chiave(String a, int b) { this.a = a; this.b = b; }
        @Override public boolean equals(Object o) { if (this == o) return true; if (!(o instanceof Chiave)) return false; Chiave k = (Chiave) o; return b == k.b && a.equals(k.a); }
        @Override public int hashCode() { return Objects.hash(a, b); }
        @Override public String toString() { return a + b; }
    }
    static int stato = traccia("campo statico");
    static { traccia("blocco statico"); }
    int x = traccia("campo d'istanza");
    { traccia("blocco d'istanza"); }
    PanoramicaAvanzata() { this(1); traccia("costruttore ()"); }
    PanoramicaAvanzata(int k) { traccia("costruttore (int) " + k); }
    static int traccia(String s) { System.out.println("init: " + s); return 1; }
    static double somma(List<? extends Number> l) { double s = 0; for (Number n : l) s += n.doubleValue(); return s; }
    static <T extends Comparable<? super T>> T massimo(Collection<? extends T> c) { T m = null; for (T t : c) if (m == null || t.compareTo(m) > 0) m = t; return m; }
    static void aggiungi(List<? super Integer> l) { l.add(42); }
    static String f(int x) { return "int"; } static String f(long x) { return "long"; } static String f(Integer x) { return "Integer"; } static String f(Object x) { return "Object"; }
    static String g(double x) { return "double"; } static String g(int... xs) { return "varargs" + xs.length; }
    static int conta(String... s) { return s.length; }
    public static void main(String[] args) {
        PanoramicaAvanzata a = new PanoramicaAvanzata();
        PanoramicaAvanzata.Interna in = a.new Interna();
        a.conto = 21;
        System.out.println(in.doppio() + " " + new Builder().nome("Ada").eta(36).build());
        int base = 5;
        IntBinaryOperator op = new IntBinaryOperator() { public int applyAsInt(int p, int q) { return p * q + base; } };
        Runnable r = () -> System.out.println("lambda " + base);
        r.run();
        class Locale { int quanto() { return base * 3; } }
        System.out.println(op.applyAsInt(3, 4) + " " + new Locale().quanto());
        Set<Chiave> set = new HashSet<>(List.of(new Chiave("a", 1), new Chiave("b", 2)));
        System.out.println(set.contains(new Chiave("a", 1)) + " " + set.size() + " " + new Chiave("z", 9));
        Map<Chiave, String> mm = new HashMap<>(); mm.put(new Chiave("k", 1), "v1"); mm.put(new Chiave("k", 1), "v2");
        System.out.println(mm.size() + " " + mm.get(new Chiave("k", 1)));
        System.out.println(somma(List.of(1, 2.5, 3L)) + " " + massimo(List.of("pera", "mela", "uva")) + " " + massimo(Set.of(3, 9, 4)));
        List<Number> ln = new ArrayList<>(); aggiungi(ln); System.out.println(ln);
        byte b = 120; b += 10; short sh = (short) 40000; char c = 'x'; c += 2; int i = 'a' + 1; long l = 5; float fl = 1.1f;
        System.out.println(b + " " + sh + " " + c + " " + i + " " + f(5) + " " + f(5L) + " " + f(Integer.valueOf(5)) + " " + f("s") + " " + f('c') + " " + g(5) + " " + g() + " " + conta() + " " + conta("a", "b"));
        System.out.println((fl * 3) + " " + (double) fl + " " + (l / 2) + " " + (l / 2.0) + " " + (true ? 1 : 2.0) + " " + (true ? 'a' : 0) + " " + (false ? null : 7));
        String[] prove = {"1/0", "arr", "npe", "cast", "num"};
        for (String p : prove) {
            try {
                switch (p) {
                    case "1/0" -> System.out.println(1 / (p.length() - 3));
                    case "arr" -> { int[][] q = new int[2][3]; System.out.println(q.getClass().getSimpleName() + " " + q[1][3]); }
                    case "npe" -> { String s = null; System.out.println(s.length()); }
                    case "cast" -> { Object o = new ArrayList<>(List.of(1)); System.out.println((Map<?, ?>) o); }
                    default -> System.out.println(Integer.parseInt("12x"));
                }
            } catch (RuntimeException e) { System.out.println(e); }
        }
        int k = 0;
        do { k += 3; if (k > 10) break; } while (true);
        StringBuilder fizz = new StringBuilder();
        for (int z = 1; z <= 15; z++) fizz.append(z % 15 == 0 ? "FizzBuzz" : z % 3 == 0 ? "Fizz" : z % 5 == 0 ? "Buzz" : String.valueOf(z)).append(z < 15 ? "," : "\n");
        System.out.print(k + " " + fizz);
        Optional<String> vuoto = Optional.empty();
        System.out.println(vuoto.orElse("niente") + " " + Optional.of(3).map(v -> v * 2).filter(v -> v > 5).isPresent() + " " + Objects.requireNonNullElse(null, "default"));
        BinaryOperator<Integer> mx = (p, q) -> Math.max(p, q);
        Predicate<String> vuota = String::isEmpty;
        System.out.println(mx.apply(3, 8) + " " + vuota.negate().test("") + " " + vuota.or(s -> s.startsWith("x")).test("xy"));
    }
}
