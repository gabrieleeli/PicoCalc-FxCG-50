import java.util.*;
public class NullPointer {
    String nome;
    static String sta;
    int[] arr;
    NullPointer figlio;
    String getNome() { return nome; }
    static String nullo() { return null; }
    public static void main(String[] args) {
        String s = null;
        NullPointer p = new NullPointer();
        NullPointer q = null;
        int[] a = null;
        String[] sa = new String[2];
        Integer boxed = null;
        List<String> lista = null;
        Map<String, Integer> m = new HashMap<>();
        Runnable[] tests = {
            () -> s.length(),
            () -> p.nome.length(),
            () -> p.getNome().trim(),
            () -> q.getNome(),
            () -> { int x = q.arr.length; },
            () -> { int x = a[0]; },
            () -> { a[1] = 3; },
            () -> { int x = a.length; },
            () -> sa[1].length(),
            () -> { int x = boxed; },
            () -> { int x = boxed + 1; },
            () -> lista.size(),
            () -> { for (String t : lista) {} },
            () -> { int x = m.get("k"); },
            () -> nullo().length(),
            () -> sta.isEmpty(),
            () -> p.figlio.figlio.nome.length(),
            () -> { q.nome = "x"; },
            () -> { String t = null; switch (t) { case "a": break; default: break; } },
            () -> { throw null; },
            () -> { Object o = null; o.toString(); },
            () -> { String t = null; t.equals("a"); },
            () -> { char[] cs = null; System.out.println(cs.length); },
            () -> { String[] xs = null; String y = xs[0]; },
            () -> { int[][] mm = new int[2][]; mm[1][0] = 5; },
        };
        for (Runnable r : tests) {
            try { r.run(); } catch (NullPointerException e) { System.out.println(e.getMessage()); }
        }
    }
}
