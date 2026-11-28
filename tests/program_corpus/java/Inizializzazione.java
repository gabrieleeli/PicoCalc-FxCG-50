public class Inizializzazione {
    static int a = f("a", 1);
    static final int K = 10;
    static final String S = "s" + K;
    static int b;
    static { b = a + K; System.out.println("static Inizializzazione b=" + b); }
    int x = 3;
    { x *= 2; System.out.println("blocco x=" + x); }
    Inizializzazione() { System.out.println("ctor x=" + x); }
    static int f(String n, int v) { System.out.println("init " + n); return v; }
    static class Base {
        static { System.out.println("static Base"); }
        Base() { System.out.println("Base()"); }
    }
    static class Der extends Base {
        static int q = Inizializzazione.f("q", 7);
        static { System.out.println("static Der"); }
        int y = 4;
    }
    static class Lazy {
        static final int C = 99;
        static int v = Inizializzazione.f("v", 5);
        static void m() { System.out.println("Lazy.m"); }
    }
    public static void main(String[] args) {
        System.out.println("main " + S);
        new Inizializzazione();
        System.out.println(Lazy.C);
        System.out.println("prima di Der");
        Der d = new Der();
        System.out.println(d.y + " " + Der.q);
        Lazy.m();
        System.out.println(Lazy.v);
    }
}
