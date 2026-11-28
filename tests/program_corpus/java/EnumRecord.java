import java.util.*;
import java.util.function.*;

public class EnumRecord {
    enum Colore { ROSSO, VERDE, BLU;
        Colore successivo() { return values()[(ordinal() + 1) % values().length]; }
    }
    enum Pianeta {
        MERCURIO(3.303e+23, 2.4397e6), TERRA(5.976e+24, 6.37814e6);
        private final double massa, raggio;
        Pianeta(double massa, double raggio) { this.massa = massa; this.raggio = raggio; }
        double gravita() { return 6.67300E-11 * massa / (raggio * raggio); }
    }
    record Punto(int x, int y) {
        Punto { if (x < 0) throw new IllegalArgumentException("x negativo"); }
        double distanza() { return Math.sqrt(x * x + y * y); }
    }
    static class Coppia<A, B> {
        private final A primo; private final B secondo;
        Coppia(A a, B b) { primo = a; secondo = b; }
        A getPrimo() { return primo; }
        B getSecondo() { return secondo; }
        @Override public String toString() { return "(" + primo + ", " + secondo + ")"; }
    }
    static <T extends Comparable<T>> T massimo(List<T> l) {
        T m = l.get(0);
        for (T x : l) if (x.compareTo(m) > 0) m = x;
        return m;
    }
    interface Operazione { int applica(int a, int b); }
    static int calcola(Operazione op, int a, int b) { return op.applica(a, b); }
    public static void main(String[] args) {
        Colore c = Colore.VERDE;
        System.out.println(c + " " + c.ordinal() + " " + c.successivo() + " " + Colore.valueOf("BLU").name());
        for (Colore k : Colore.values()) System.out.print(k + " ");
        System.out.println();
        switch (c) {
            case ROSSO: System.out.println("r"); break;
            case VERDE: System.out.println("v");
            case BLU: System.out.println("b (fall-through)"); break;
        }
        String nome = switch (c) { case ROSSO -> "rosso"; case VERDE -> "verde"; default -> "altro"; };
        System.out.println(nome);
        for (Pianeta p : Pianeta.values()) System.out.printf("%s %.2f%n", p, p.gravita());
        Punto p = new Punto(3, 4);
        System.out.println(p + " " + p.x() + " " + p.distanza() + " " + p.equals(new Punto(3, 4)) + " " + (p.hashCode() == new Punto(3, 4).hashCode()));
        try { new Punto(-1, 0); } catch (IllegalArgumentException e) { System.out.println(e.getMessage()); }
        Coppia<String, Integer> cp = new Coppia<>("anni", 42);
        System.out.println(cp + " " + cp.getPrimo().length() + " " + (cp.getSecondo() + 1));
        System.out.println(massimo(Arrays.asList(3, 9, 2)) + " " + massimo(List.of("pera", "mela", "uva")));
        System.out.println(calcola((a, b) -> a * b, 6, 7) + " " + calcola(Integer::sum, 6, 7) + " " + calcola(Math::max, 6, 7));
        Function<Integer, Integer> doppio = x -> x * 2;
        Function<Integer, Integer> piuUno = x -> x + 1;
        System.out.println(doppio.andThen(piuUno).apply(5) + " " + doppio.compose(piuUno).apply(5));
        Predicate<String> vuota = String::isEmpty;
        System.out.println(vuota.test("") + " " + vuota.negate().test(""));
        Supplier<List<String>> fab = ArrayList::new;
        List<String> l = fab.get();
        l.add("z"); l.add("a"); l.add("m");
        l.sort(Comparator.naturalOrder());
        System.out.println(l);
        l.sort(Comparator.reverseOrder());
        System.out.println(l);
        BiFunction<Integer, Integer, Integer> pot = (b, e) -> (int) Math.pow(b, e);
        System.out.println(pot.apply(2, 10));
        UnaryOperator<String> up = String::toUpperCase;
        System.out.println(up.apply("ciao"));
        Runnable r = () -> System.out.println("run!");
        r.run();
        Comparator<Punto> perDist = Comparator.comparing(Punto::distanza);
        List<Punto> pts = new ArrayList<>(List.of(new Punto(5, 5), new Punto(1, 1), new Punto(3, 0)));
        pts.sort(perDist.reversed());
        System.out.println(pts);
        Map<String, List<Integer>> gruppi = new TreeMap<>();
        for (int i = 1; i <= 10; i++) gruppi.computeIfAbsent(i % 3 == 0 ? "tre" : i % 2 == 0 ? "pari" : "altri", k -> new ArrayList<>()).add(i);
        System.out.println(gruppi);
        var somma = 0;
        for (var e : gruppi.entrySet()) somma += e.getValue().size();
        System.out.println(somma);
        outer:
        for (int i = 0; i < 5; i++) {
            for (int j = 0; j < 5; j++) {
                if (j == 3) continue outer;
                if (i == 3) break outer;
                System.out.print(i * 10 + j + " ");
            }
        }
        System.out.println();
        int giorno = 3;
        String tipo = switch (giorno) {
            case 1, 7 -> "weekend";
            case 2, 3, 4, 5, 6 -> {
                String t = "feriale";
                yield t.toUpperCase();
            }
            default -> throw new IllegalStateException("giorno " + giorno);
        };
        System.out.println(tipo);
        String testo = """
            Prima riga
              rientrata
            Fine""";
        System.out.println(testo);
    }
}
