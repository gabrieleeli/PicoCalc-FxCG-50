// Panoramica dei costrutti comuni contro il JDK: split e replaceAll con le espressioni regolari,
// String.format, StringBuilder, ArrayDeque, PriorityQueue con Comparator composti, TreeMap, Iterator.remove,
// enum con campi, record con il costruttore compatto, interfacce con default e static, Function e
// BiFunction composte, overflow, %, floorMod, Math.round, etichette, switch con yield, instanceof con il modello
import java.util.*;
import java.util.function.*;
public class Panoramica {
    enum Op {
        SOMMA("+"), PRODOTTO("*");
        final String s;
        Op(String s) { this.s = s; }
        int applica(int a, int b) { return this == SOMMA ? a + b : a * b; }
    }
    record Punto(int x, int y) {
        Punto { if (x < 0) throw new IllegalArgumentException("x<0"); }
        double dist() { return Math.sqrt(x * x + y * y); }
        static Punto origine() { return new Punto(0, 0); }
    }
    interface Forma { double area(); default String nome() { return getClass().getSimpleName(); } static Forma unita() { return () -> 1.0; } }
    public static void main(String[] args) {
        String t = "  Il gatto, il cane; e il topo  ";
        System.out.println(Arrays.toString(t.trim().split("[,;]\\s*")));
        System.out.println(t.strip().toLowerCase().replaceAll("\\s+", "_") + "|" + t.isBlank() + "|" + "ab".repeat(3));
        System.out.println(String.join("-", List.of("a", "b", "c")) + " " + "x".compareTo("ab"));
        System.out.println(String.format("%5d|%-6s|%08.3f|%x|%c|%b|%,d|%.2e|%10.4s|", 42, "ab", 3.14159, 255, 'z', null, 1234567, 12345.678, "abcdefgh"));
        StringBuilder sb = new StringBuilder("abcdef");
        sb.insert(2, "XY").reverse().deleteCharAt(0).replace(1, 3, "--").setCharAt(0, 'Q');
        System.out.println(sb + " " + sb.indexOf("Y") + " " + sb.length());
        Deque<Integer> d = new ArrayDeque<>();
        d.push(1); d.addLast(2); d.offerFirst(0); d.add(3);
        System.out.println(d + " " + d.peekFirst() + " " + d.pollLast() + " " + d);
        PriorityQueue<String> pq = new PriorityQueue<>(Comparator.comparing(String::length).thenComparing(Comparator.reverseOrder()));
        pq.addAll(List.of("ccc", "a", "bb", "b", "aaa"));
        StringBuilder o = new StringBuilder();
        while (!pq.isEmpty()) o.append(pq.poll()).append(' ');
        System.out.println(o);
        TreeMap<String, Integer> tm = new TreeMap<>(Map.of("b", 2, "a", 1, "d", 4));
        System.out.println(tm + " " + tm.firstKey() + " " + tm.ceilingKey("c") + " " + tm.headMap("c") + " " + tm.descendingMap());
        List<Integer> nums = new ArrayList<>(List.of(5, 1, 4, 2, 3));
        Iterator<Integer> it = nums.iterator();
        while (it.hasNext()) if (it.next() % 2 == 0) it.remove();
        nums.replaceAll(x -> x * 10);
        nums.sort(Comparator.reverseOrder());
        System.out.println(nums + " " + Collections.max(nums) + " " + Collections.frequency(nums, 10));
        for (Op op : Op.values()) System.out.println(op + " " + op.s + " " + op.applica(6, 7) + " " + op.ordinal());
        Punto p = new Punto(3, 4);
        System.out.println(p + " " + p.dist() + " " + p.equals(new Punto(3, 4)) + " " + Punto.origine());
        try { new Punto(-1, 0); } catch (IllegalArgumentException e) { System.out.println(e.getMessage()); }
        Forma f = Forma.unita();
        System.out.println(f.area());
        BiFunction<Integer, Integer, Integer> pot = (b, e) -> { int r = 1; for (int i = 0; i < e; i++) r *= b; return r; };
        Function<Integer, Integer> dop = x -> x * 2;
        System.out.println(pot.andThen(dop).apply(2, 10) + " " + dop.compose(dop).apply(3));
        Supplier<List<String>> sup = ArrayList::new;
        List<String> ls = sup.get(); ls.add("z");
        UnaryOperator<String> up = String::toUpperCase;
        System.out.println(ls + up.apply("ciao"));
        int x = Integer.MAX_VALUE; x++;
        long big = 1L << 40;
        System.out.println(x + " " + big + " " + (big >>> 3) + " " + (-17 % 5) + " " + (-17 / 5) + " " + Math.floorMod(-17, 5) + " " + (char) ('a' + 2) + " " + (int) 'A');
        System.out.println(Math.round(2.5) + " " + Math.round(-2.5) + " " + Math.rint(2.5) + " " + Math.abs(-0.0) + " " + Math.max(-0.0, 0.0) + " " + Math.ceil(-0.5));
        outer:
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { if (j == 2) continue outer; if (i == 2) break outer; System.out.print(i + "" + j + " "); }
        System.out.println();
        String g = switch (p.x()) { case 1, 2 -> "piccolo"; case 3 -> { String r = "tre"; yield r.toUpperCase(); } default -> "altro"; };
        System.out.println(g);
        Object ob = 42;
        if (ob instanceof Integer i && i > 40) System.out.println("grande " + (i + 1));
        var mappa = new HashMap<Character, Integer>();
        for (char c : "mississippi".toCharArray()) mappa.merge(c, 1, Integer::sum);
        System.out.println(mappa);
    }
}
