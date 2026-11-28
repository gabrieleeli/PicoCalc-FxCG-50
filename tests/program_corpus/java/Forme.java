import java.util.*;

// Classi astratte, interfacce, polimorfismo, super, equals/hashCode, instanceof
public class Forme {
    interface Misurabile {
        double area();
        default String descrizione() { return getClass().getSimpleName() + " di area " + String.format("%.2f", area()); }
        static Misurabile piuGrande(List<? extends Misurabile> l) {
            Misurabile m = null;
            for (Misurabile x : l) if (m == null || x.area() > m.area()) m = x;
            return m;
        }
    }
    interface Colorata { String colore(); }
    static abstract class Forma implements Misurabile, Comparable<Forma> {
        private static int create = 0;
        protected final String nome;
        Forma(String nome) { this.nome = nome; create++; }
        abstract double perimetro();
        static int quante() { return create; }
        @Override public int compareTo(Forma o) { return Double.compare(area(), o.area()); }
        @Override public String toString() { return nome + "(" + String.format("%.1f", area()) + ")"; }
    }
    static class Cerchio extends Forma {
        final double r;
        Cerchio(double r) { super("Cerchio"); this.r = r; }
        @Override public double area() { return Math.PI * r * r; }
        @Override double perimetro() { return 2 * Math.PI * r; }
    }
    static class Rettangolo extends Forma {
        final double b, h;
        Rettangolo(double b, double h) { this("Rettangolo", b, h); }
        protected Rettangolo(String n, double b, double h) { super(n); this.b = b; this.h = h; }
        @Override public double area() { return b * h; }
        @Override double perimetro() { return 2 * (b + h); }
        @Override public boolean equals(Object o) {
            if (this == o) return true;
            if (!(o instanceof Rettangolo)) return false;
            Rettangolo r = (Rettangolo) o;
            return b == r.b && h == r.h;
        }
        @Override public int hashCode() { return Objects.hash(b, h); }
    }
    static class Quadrato extends Rettangolo implements Colorata {
        Quadrato(double l) { super("Quadrato", l, l); }
        @Override public String colore() { return "rosso"; }
        @Override public String descrizione() { return "Quadrato " + colore() + ": " + super.descrizione(); }
    }
    public static void main(String[] args) {
        List<Forma> forme = new ArrayList<>();
        forme.add(new Cerchio(1));
        forme.add(new Rettangolo(2, 3));
        forme.add(new Quadrato(2));
        forme.add(new Cerchio(0.5));
        for (Forma f : forme) System.out.printf("%-10s area %6.2f perimetro %6.2f%n", f.nome, f.area(), f.perimetro());
        Collections.sort(forme);
        System.out.println(forme);
        System.out.println(Misurabile.piuGrande(forme) + " " + Forma.quante());
        for (Forma f : forme) System.out.println(f.descrizione());
        Object o = forme.get(1);
        if (o instanceof Quadrato q) System.out.println("quadrato di lato " + q.b + " " + q.colore());
        if (o instanceof Colorata c && c.colore().startsWith("r")) System.out.println("colorata");
        Set<Rettangolo> insieme = new HashSet<>();
        insieme.add(new Rettangolo(1, 2));
        insieme.add(new Rettangolo(1, 2));
        insieme.add(new Quadrato(3));
        System.out.println(insieme.size() + " " + insieme.contains(new Rettangolo(1, 2)) + " " + new Rettangolo(1, 2).equals(new Quadrato(1)) + " " + new Rettangolo(2, 2).equals(new Quadrato(2)));
        Forma f = new Cerchio(2);
        try {
            Rettangolo r = (Rettangolo) f;
            System.out.println(r);
        } catch (ClassCastException e) {
            System.out.println(e.getMessage());
        }
        Misurabile anonima = new Misurabile() {
            public double area() { return 42; }
        };
        System.out.println(anonima.descrizione().startsWith(" di area") + " " + anonima.area());
        Misurabile lambda = () -> 7.5;
        System.out.println(lambda.area() + " " + (forme.get(0) instanceof Misurabile) + " " + (forme.get(0) instanceof Colorata));
        Forma max = Collections.max(forme), min = Collections.min(forme);
        System.out.println(max.nome + " " + min.nome);
    }
}
