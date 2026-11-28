import java.util.*;

// Interfacce: costanti, metodi default, static e private, piu' interfacce, ereditarieta' tra interfacce
public class Interfacce {
    interface Veicolo {
        int RUOTE_MAX = 18;
        String nome();
        int ruote();
        default String descrivi() { return nome() + " con " + ruote() + " ruote" + avviso(); }
        private String avviso() { return ruote() > RUOTE_MAX ? " (troppe!)" : ""; }
        static Veicolo di(String n, int r) {
            return new Veicolo() {
                public String nome() { return n; }
                public int ruote() { return r; }
            };
        }
    }
    interface Elettrico { default int autonomia() { return 300; } double batteriaKWh(); }
    interface Rumoroso { String suono(); default String descrivi() { return "fa " + suono(); } }
    static class Auto implements Veicolo, Elettrico, Comparable<Auto> {
        private final String marca; private final double kwh;
        Auto(String m, double k) { marca = m; kwh = k; }
        public String nome() { return "auto " + marca; }
        public int ruote() { return 4; }
        public double batteriaKWh() { return kwh; }
        @Override public int autonomia() { return (int) (kwh * 6.5); }
        public int compareTo(Auto o) { return Double.compare(kwh, o.kwh); }
    }
    static class Moto implements Veicolo, Rumoroso {
        public String nome() { return "moto"; }
        public int ruote() { return 2; }
        public String suono() { return "brum"; }
        @Override public String descrivi() { return Veicolo.super.descrivi() + " e " + Rumoroso.super.descrivi(); }
    }
    interface Forma { double area(); }
    interface Solido extends Forma { double volume(); default String info() { return String.format("area %.1f volume %.1f", area(), volume()); } }
    record Cubo(double l) implements Solido {
        public double area() { return 6 * l * l; }
        public double volume() { return l * l * l; }
    }
    public static void main(String[] args) {
        List<Veicolo> vs = new ArrayList<>(List.of(new Auto("Tesla", 75), new Moto(), Veicolo.di("camion", 22), new Auto("Fiat", 42)));
        for (Veicolo v : vs) System.out.println(v.descrivi());
        int totRuote = 0, elettrici = 0;
        for (Veicolo v : vs) { totRuote += v.ruote(); if (v instanceof Elettrico e) { elettrici++; System.out.println(v.nome() + " autonomia " + e.autonomia() + " km"); } }
        System.out.println(totRuote + " ruote, " + elettrici + " elettrici, max " + Veicolo.RUOTE_MAX);
        List<Auto> auto = new ArrayList<>();
        for (Veicolo v : vs) if (v instanceof Auto a) auto.add(a);
        Collections.sort(auto);
        System.out.println(auto.get(0).nome() + " < " + auto.get(1).nome());
        Solido s = new Cubo(2);
        Forma f = s;
        System.out.println(s.info() + " " + f.area() + " " + (f instanceof Solido) + " " + s);
        Elettrico lambda = () -> 10.0;
        System.out.println(lambda.batteriaKWh() + " " + lambda.autonomia());
    }
}
