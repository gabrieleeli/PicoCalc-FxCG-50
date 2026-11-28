import java.util.*;
import java.util.function.*;

// Classi e metodi generici, limiti, interfacce generiche, wildcard
public class Generici {
    static class Pila<T> implements Iterable<T> {
        private final ArrayList<T> elementi = new ArrayList<>();
        void push(T x) { elementi.add(x); }
        T pop() { if (elementi.isEmpty()) throw new RuntimeException("pila vuota"); return elementi.remove(elementi.size() - 1); }
        T peek() { return elementi.get(elementi.size() - 1); }
        boolean vuota() { return elementi.isEmpty(); }
        int size() { return elementi.size(); }
        public Iterator<T> iterator() { return elementi.iterator(); }
    }
    static class Coppia<A, B> {
        final A primo; final B secondo;
        Coppia(A a, B b) { primo = a; secondo = b; }
        <C> Coppia<A, C> conSecondo(C c) { return new Coppia<>(primo, c); }
        Coppia<B, A> scambia() { return new Coppia<>(secondo, primo); }
        @Override public String toString() { return "(" + primo + ", " + secondo + ")"; }
    }
    interface Trasformatore<T, R> { R applica(T t); }
    static <T extends Comparable<T>> T massimo(List<T> l) {
        T m = l.get(0);
        for (T x : l) if (x.compareTo(m) > 0) m = x;
        return m;
    }
    static <T> void scambia(T[] a, int i, int j) { T t = a[i]; a[i] = a[j]; a[j] = t; }
    static double somma(Collection<? extends Number> c) { double s = 0; for (Number n : c) s += n.doubleValue(); return s; }
    static void aggiungiNumeri(List<? super Integer> l) { for (int i = 1; i <= 3; i++) l.add(i); }
    static <T, R> List<R> mappa(List<T> l, Function<T, R> f) {
        List<R> out = new ArrayList<>();
        for (T x : l) out.add(f.apply(x));
        return out;
    }
    static <T> List<T> filtra(List<T> l, Predicate<T> p) {
        List<T> out = new ArrayList<>();
        for (T x : l) if (p.test(x)) out.add(x);
        return out;
    }
    static <K, V extends Comparable<V>> K chiaveMassima(Map<K, V> m) {
        K best = null; V bv = null;
        for (Map.Entry<K, V> e : m.entrySet()) if (bv == null || e.getValue().compareTo(bv) > 0) { best = e.getKey(); bv = e.getValue(); }
        return best;
    }
    public static void main(String[] args) {
        Pila<String> p = new Pila<>();
        for (String s : "uno due tre".split(" ")) p.push(s);
        System.out.println(p.peek() + " " + p.size());
        for (String s : p) System.out.print(s + ";");
        System.out.println();
        while (!p.vuota()) System.out.print(p.pop() + " ");
        System.out.println();
        try { p.pop(); } catch (RuntimeException e) { System.out.println(e.getMessage()); }
        Pila<Integer> pi = new Pila<>();
        pi.push(3); pi.push(4);
        int tot = pi.pop() + pi.pop();
        System.out.println(tot);
        Coppia<String, Integer> c = new Coppia<>("anni", 42);
        System.out.println(c + " " + c.scambia() + " " + c.conSecondo(3.5) + " " + c.primo.length() + " " + (c.secondo + 1));
        System.out.println(massimo(List.of(3, 9, 2)) + " " + massimo(List.of("pera", "zucca", "mela")) + " " + massimo(Arrays.asList('x', 'b')));
        Integer[] arr = {1, 2, 3};
        scambia(arr, 0, 2);
        System.out.println(Arrays.toString(arr));
        System.out.println(somma(List.of(1, 2, 3)) + " " + somma(Set.of(1.5)) + " " + somma(new ArrayList<Long>(List.of(10L, 20L))));
        List<Number> numeri = new ArrayList<>();
        aggiungiNumeri(numeri);
        List<Object> oggetti = new ArrayList<>();
        aggiungiNumeri(oggetti);
        System.out.println(numeri + " " + oggetti);
        Trasformatore<String, Integer> lung = String::length;
        Trasformatore<Integer, String> stelle = n -> "*".repeat(n);
        System.out.println(lung.applica("generico") + " " + stelle.applica(lung.applica("abc")));
        List<String> nomi = List.of("Ada", "Linus", "Grace", "Alan");
        System.out.println(mappa(nomi, String::toUpperCase) + " " + mappa(nomi, s -> s.charAt(0)) + " " + filtra(nomi, s -> s.startsWith("A")));
        Map<String, Double> voti = new HashMap<>();
        voti.put("Anna", 8.5); voti.put("Bea", 9.25); voti.put("Ciro", 7.0);
        System.out.println(chiaveMassima(voti) + " " + chiaveMassima(Map.of("x", 1)));
        BiFunction<Integer, Integer, Integer> somma = Integer::sum;
        Supplier<List<String>> fabbrica = ArrayList::new;
        List<String> nuova = fabbrica.get();
        nuova.add("ok");
        UnaryOperator<String> raddoppia = s -> s + s;
        BinaryOperator<Integer> prodotto = (a, b) -> a * b;
        System.out.println(somma.apply(2, 3) + " " + nuova + " " + raddoppia.apply("ab") + " " + prodotto.apply(6, 7) + " " + Function.identity().apply(9));
    }
}
