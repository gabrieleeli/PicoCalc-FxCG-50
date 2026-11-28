import java.util.*;

public class Eccezioni {
    static class Errore extends Exception {
        private final int codice;
        Errore(String m, int c) { super(m); codice = c; }
        int codice() { return codice; }
    }
    static class Risorsa implements AutoCloseable {
        private final String nome;
        Risorsa(String n) { nome = n; System.out.println("apro " + n); }
        void usa(boolean rompi) { System.out.println("uso " + nome); if (rompi) throw new IllegalStateException("rotta " + nome); }
        @Override public void close() { System.out.println("chiudo " + nome); }
    }
    static int profondo(int n) {
        if (n == 0) return 10 / n;
        return profondo(n - 1) + 1;
    }
    static void verifica(int x) throws Errore {
        if (x < 0) throw new Errore("negativo: " + x, 42);
    }
    static int conFinally() {
        try { return 1; } finally { System.out.println("finally in conFinally"); }
    }
    public static void main(String[] args) {
        try { profondo(3); } catch (ArithmeticException e) { System.out.println("preso: " + e.getMessage() + " | " + e); }
        try { verifica(-5); } catch (Errore e) { System.out.println(e.getMessage() + " codice " + e.codice() + " " + e); }
        try {
            int[] a = new int[2];
            a[3] = 1;
        } catch (ArrayIndexOutOfBoundsException | NullPointerException e) {
            System.out.println("multi: " + e.getMessage());
        }
        try {
            String s = null;
            s.length();
        } catch (RuntimeException e) {
            System.out.println("NPE: " + (e instanceof NullPointerException));
        }
        try (Risorsa r1 = new Risorsa("A"); Risorsa r2 = new Risorsa("B")) {
            r1.usa(false);
            r2.usa(true);
        } catch (IllegalStateException e) {
            System.out.println("dopo le risorse: " + e.getMessage());
        } finally {
            System.out.println("finally");
        }
        System.out.println(conFinally());
        try {
            Object o = "testo";
            Integer i = (Integer) o;
        } catch (ClassCastException e) {
            System.out.println("cast: " + e.getClass().getSimpleName());
        }
        try {
            Integer.parseInt("12x");
        } catch (NumberFormatException e) {
            System.out.println(e.getMessage());
        }
        try {
            List<Integer> l = List.of(1, 2);
            l.add(3);
        } catch (UnsupportedOperationException e) {
            System.out.println("immutabile " + e.getMessage());
        }
        try {
            Iterator<String> it = new ArrayList<String>().iterator();
            it.next();
        } catch (NoSuchElementException e) {
            System.out.println("vuoto " + e.getClass().getName());
        }
        try {
            throw new RuntimeException("esterna", new IllegalArgumentException("interna"));
        } catch (RuntimeException e) {
            System.out.println(e.getMessage() + " <- " + e.getCause().getMessage() + " " + e.getCause());
        }
        try {
            try { throw new Errore("primo", 1); }
            finally { System.out.println("finally interno"); }
        } catch (Errore e) { System.out.println("esterno " + e.getMessage()); }
        int[] dati = {1, 2, 3};
        int somma = 0;
        for (int i = 0; i <= dati.length; i++) {
            try { somma += dati[i]; } catch (ArrayIndexOutOfBoundsException e) { System.out.println("fine con " + somma); }
        }
        System.out.println("ora un'eccezione non catturata");
        Map<String, Integer> m = new HashMap<>();
        int v = m.get("assente");
        System.out.println("mai " + v);
    }
}
