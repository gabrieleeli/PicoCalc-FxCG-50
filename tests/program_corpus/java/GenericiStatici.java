// Classi generiche come dopo la cancellazione dei tipi (JLS 4.6): campi static e <clinit> condivisi
// da tutte le istanze, nome grezzo per i membri static, instanceof e cast grezzi, getClass() unico,
// tipo grezzo verso un tipo parametrizzato (diamante come argomento), getSuperclass()
import java.util.*;
public class GenericiStatici {
    static int traccia(String s) { System.out.println("init " + s); return 1; }
    static class Box<T> {
        static int a = traccia("a");
        static List<String> log = new ArrayList<>();
        static { System.out.println("static Box"); log.add("blocco"); }
        T v;
        Box(T v) { this.v = v; log.add("new " + v); }
        static int dimensione() { return log.size(); }
    }
    static class IntBox extends Box<Integer> {
        static int b = traccia("b");
        IntBox(int x) { super(x); }
    }
    interface Op<T> { T fai(T x); }
    static class Doppio implements Op<Integer> { public Integer fai(Integer x) { return x * 2; } }
    static <T> int conta(List<Box<T>> l) { return l.size(); }
    public static void main(String[] args) {
        System.out.println("inizio");
        System.out.println(Box.dimensione());
        Box<String> s = new Box<>("s");
        new IntBox(7);
        System.out.println(Box.log + " " + IntBox.log.size() + " " + Box.a);
        Object o = new Doppio();
        System.out.println(o instanceof Op);
        System.out.println(o instanceof Op<?>);
        Op<Integer> op = (Op<Integer>) o;
        System.out.println(op.fai(21));
        Object ib = new IntBox(3);
        System.out.println(ib instanceof Box);
        System.out.println(ib instanceof Box<?> b2 ? "box " + b2.v : "no");
        Box<?> w = (Box<?>) ib;
        System.out.println(w.v);
        List<Box<Double>> lista = new ArrayList<>();
        lista.add(new Box<>(1.5));
        System.out.println(conta(lista) + " " + Box.dimensione());
        System.out.println(new Box<>(2).getClass() == s.getClass());
        System.out.println(ib.getClass().getName() + " " + ib.getClass().getSuperclass());
    }
}
