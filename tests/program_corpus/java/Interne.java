import java.util.*;

public class Interne {
    private int base = 10;
    private static String log = "";
    static { log += "S"; }
    { base += 1; }
    class Interna {
        int valore = 5;
        int somma() { return base + valore; }
        int esterna() { return Interne.this.base; }
    }
    static class Contatore {
        private int n;
        void inc() { n++; }
        int get() { return n; }
    }
    static class Lista implements Iterable<Integer> {
        private class Nodo {
            int v; Nodo next;
            Nodo(int v, Nodo next) { this.v = v; this.next = next; }
        }
        private Nodo testa;
        private int dim;
        void aggiungi(int v) { testa = new Nodo(v, testa); dim++; }
        public Iterator<Integer> iterator() {
            return new Iterator<Integer>() {
                Nodo cur = testa;
                public boolean hasNext() { return cur != null; }
                public Integer next() { int v = cur.v; cur = cur.next; return v; }
            };
        }
    }
    static class A {
        static { log += "A"; }
        static int x = B.y + 1;
    }
    static class B {
        static { log += "B"; }
        static int y = 5;
    }
    interface Saluto { String saluta(String n); static Saluto formale() { return n -> "Buongiorno " + n; } }
    int metodo() {
        Interna i = new Interna();
        return i.somma() + i.esterna();
    }
    public static void main(String[] args) {
        Interne o = new Interne();
        System.out.println(o.metodo());
        Interne.Interna in = o.new Interna();
        in.valore = 100;
        System.out.println(in.somma());
        Contatore c = new Contatore();
        for (int i = 0; i < 7; i++) c.inc();
        System.out.println(c.get());
        Lista l = new Lista();
        for (int i = 1; i <= 4; i++) l.aggiungi(i * i);
        for (int v : l) System.out.print(v + " ");
        System.out.println();
        final int k = 3;
        Comparator<String> perLung = new Comparator<String>() {
            @Override public int compare(String a, String b) { return Integer.compare(a.length() * k, b.length() * k); }
        };
        List<String> parole = new ArrayList<>(List.of("cocomero", "fico", "banana", "kiwi"));
        Collections.sort(parole, perLung);
        System.out.println(parole);
        Runnable r = new Runnable() { public void run() { System.out.println("anonima " + k); } };
        r.run();
        System.out.println(log);
        System.out.println(A.x);
        System.out.println(log);
        System.out.println(Saluto.formale().saluta("Ada"));
        int[] conta = {0};
        Runnable inc = () -> conta[0]++;
        inc.run(); inc.run();
        System.out.println(conta[0]);
        class Locale { String descr() { return "locale " + k; } }
        System.out.println(new Locale().descr());
        Object obj = new Contatore();
        System.out.println(obj.getClass().getSimpleName() + " " + obj.getClass().getName());
        System.out.println(new int[3].getClass().getSimpleName());
    }
}
