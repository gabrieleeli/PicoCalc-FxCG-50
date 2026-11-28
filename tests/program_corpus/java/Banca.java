import java.util.*;

// Conti bancari: eccezioni dell'utente, ereditarieta', interfacce, collezioni ordinate
public class Banca {
    static class SaldoInsufficiente extends Exception {
        private final double mancante;
        SaldoInsufficiente(String msg, double mancante) { super(msg); this.mancante = mancante; }
        double mancante() { return mancante; }
    }
    static class ContoBloccato extends RuntimeException {
        ContoBloccato(String iban) { super("conto bloccato: " + iban); }
    }
    interface Interessi { double tasso(); default double interessiAnnui(double saldo) { return saldo * tasso() / 100; } }
    static abstract class Conto implements Comparable<Conto> {
        private static int prossimo = 1000;
        protected final String iban;
        protected final String titolare;
        protected double saldo;
        private boolean bloccato;
        private final List<String> movimenti = new ArrayList<>();
        Conto(String titolare, double iniziale) {
            this.iban = "IT" + (prossimo++);
            this.titolare = titolare;
            this.saldo = iniziale;
            registra("apertura", iniziale);
        }
        protected void registra(String tipo, double importo) { movimenti.add(String.format("%s %.2f", tipo, importo)); }
        void versa(double x) {
            if (bloccato) throw new ContoBloccato(iban);
            if (x <= 0) throw new IllegalArgumentException("importo non valido: " + x);
            saldo += x;
            registra("versamento", x);
        }
        void preleva(double x) throws SaldoInsufficiente {
            if (bloccato) throw new ContoBloccato(iban);
            if (x > disponibile()) throw new SaldoInsufficiente("saldo insufficiente su " + iban, x - disponibile());
            saldo -= x;
            registra("prelievo", x);
        }
        double disponibile() { return saldo; }
        void blocca() { bloccato = true; }
        List<String> movimenti() { return Collections.unmodifiableList(movimenti); }
        abstract String tipo();
        @Override public int compareTo(Conto o) { return Double.compare(o.saldo, saldo); }
        @Override public String toString() { return String.format("%s %s %-6s %10.2f", tipo(), iban, titolare, saldo); }
    }
    static class Corrente extends Conto {
        private final double fido;
        Corrente(String t, double s, double fido) { super(t, s); this.fido = fido; }
        @Override double disponibile() { return saldo + fido; }
        @Override String tipo() { return "CC"; }
    }
    static class Risparmio extends Conto implements Interessi {
        Risparmio(String t, double s) { super(t, s); }
        @Override public double tasso() { return 2.5; }
        @Override String tipo() { return "CR"; }
        void capitalizza() { double i = interessiAnnui(saldo); saldo += i; registra("interessi", i); }
    }
    static void trasferisci(Conto da, Conto a, double x) throws SaldoInsufficiente {
        da.preleva(x);
        a.versa(x);
    }
    public static void main(String[] args) {
        Corrente c1 = new Corrente("Anna", 500, 200);
        Risparmio r1 = new Risparmio("Bruno", 1000);
        Corrente c2 = new Corrente("Carla", 50, 0);
        List<Conto> conti = new ArrayList<>(List.of(c1, r1, c2));
        try {
            trasferisci(c1, r1, 650);
            trasferisci(c2, c1, 100);
        } catch (SaldoInsufficiente e) {
            System.out.printf("%s (mancano %.2f)%n", e.getMessage(), e.mancante());
        }
        try { c1.versa(-5); } catch (IllegalArgumentException e) { System.out.println(e.getMessage()); }
        r1.capitalizza();
        c2.blocca();
        try { c2.versa(10); } catch (ContoBloccato e) { System.out.println(e.getMessage() + " " + (e instanceof RuntimeException)); }
        Collections.sort(conti);
        for (Conto c : conti) System.out.println(c);
        System.out.println(r1.movimenti());
        try { r1.movimenti().add("frode"); } catch (UnsupportedOperationException e) { System.out.println("movimenti protetti"); }
        Map<String, Double> perTipo = new TreeMap<>();
        for (Conto c : conti) perTipo.merge(c.tipo(), c.saldo, Double::sum);
        System.out.println(perTipo);
        double totale = 0;
        for (Conto c : conti) totale += c.saldo;
        System.out.printf("totale %.2f, interessi su %s: %.2f%n", totale, r1.iban, r1.interessiAnnui(r1.saldo));
    }
}
