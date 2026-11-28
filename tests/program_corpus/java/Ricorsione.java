import java.util.*;

// Ricorsione: fattoriale, Fibonacci con memo, Hanoi, permutazioni, sottoinsiemi, ordinamenti, ricerca
public class Ricorsione {
    static Map<Integer, Long> memo = new HashMap<>();
    static long fib(int n) {
        if (n < 2) return n;
        Long m = memo.get(n);
        if (m != null) return m;
        long r = fib(n - 1) + fib(n - 2);
        memo.put(n, r);
        return r;
    }
    static long fatt(int n) { return n <= 1 ? 1 : n * fatt(n - 1); }
    static int mosse = 0;
    static void hanoi(int n, char da, char a, char via, StringBuilder log) {
        if (n == 0) return;
        hanoi(n - 1, da, via, a, log);
        mosse++;
        if (n == 3) log.append(da).append("->").append(a).append(' ');
        hanoi(n - 1, via, a, da, log);
    }
    static void permuta(String prefisso, String resto, List<String> out) {
        if (resto.isEmpty()) { out.add(prefisso); return; }
        for (int i = 0; i < resto.length(); i++)
            permuta(prefisso + resto.charAt(i), resto.substring(0, i) + resto.substring(i + 1), out);
    }
    static List<List<Integer>> sottoinsiemi(int[] a, int i) {
        if (i == a.length) { List<List<Integer>> base = new ArrayList<>(); base.add(new ArrayList<>()); return base; }
        List<List<Integer>> senza = sottoinsiemi(a, i + 1);
        List<List<Integer>> tutti = new ArrayList<>(senza);
        for (List<Integer> s : senza) { List<Integer> con = new ArrayList<>(); con.add(a[i]); con.addAll(s); tutti.add(con); }
        return tutti;
    }
    static int mcd(int a, int b) { return b == 0 ? a : mcd(b, a % b); }
    static void mergeSort(int[] a, int lo, int hi, int[] tmp) {
        if (hi - lo < 2) return;
        int mid = (lo + hi) >>> 1;
        mergeSort(a, lo, mid, tmp);
        mergeSort(a, mid, hi, tmp);
        int i = lo, j = mid, k = lo;
        while (i < mid && j < hi) tmp[k++] = a[i] <= a[j] ? a[i++] : a[j++];
        while (i < mid) tmp[k++] = a[i++];
        while (j < hi) tmp[k++] = a[j++];
        System.arraycopy(tmp, lo, a, lo, hi - lo);
    }
    static void quickSort(int[] a, int lo, int hi) {
        if (lo >= hi) return;
        int p = a[(lo + hi) / 2], i = lo, j = hi;
        while (i <= j) {
            while (a[i] < p) i++;
            while (a[j] > p) j--;
            if (i <= j) { int t = a[i]; a[i] = a[j]; a[j] = t; i++; j--; }
        }
        quickSort(a, lo, j);
        quickSort(a, i, hi);
    }
    static int ricercaBinaria(int[] a, int x, int lo, int hi) {
        if (lo > hi) return -(lo + 1);
        int m = (lo + hi) / 2;
        if (a[m] == x) return m;
        return a[m] < x ? ricercaBinaria(a, x, m + 1, hi) : ricercaBinaria(a, x, lo, m - 1);
    }
    static boolean regine(int[] col, int riga, int n) {
        if (riga == n) return true;
        for (int c = 0; c < n; c++) {
            boolean ok = true;
            for (int r = 0; r < riga; r++) if (col[r] == c || Math.abs(col[r] - c) == riga - r) { ok = false; break; }
            if (ok) { col[riga] = c; if (regine(col, riga + 1, n)) return true; }
        }
        return false;
    }
    static int ackermann(int m, int n) { return m == 0 ? n + 1 : n == 0 ? ackermann(m - 1, 1) : ackermann(m - 1, ackermann(m, n - 1)); }
    public static void main(String[] args) {
        System.out.println(fib(50) + " " + fib(90) + " " + fatt(20) + " " + fatt(21));
        StringBuilder log = new StringBuilder();
        hanoi(10, 'A', 'C', 'B', log);
        System.out.println(mosse + " " + log.substring(0, 30));
        List<String> perm = new ArrayList<>();
        permuta("", "abcd", perm);
        System.out.println(perm.size() + " " + perm.subList(0, 6) + " " + perm.get(23));
        List<List<Integer>> ss = sottoinsiemi(new int[]{1, 2, 3}, 0);
        System.out.println(ss.size() + " " + ss);
        System.out.println(mcd(1071, 462) + " " + mcd(17, 5));
        int[] v = {38, 27, 43, 3, 9, 82, 10, 3, -5, 0};
        int[] w = v.clone();
        mergeSort(v, 0, v.length, new int[v.length]);
        quickSort(w, 0, w.length - 1);
        System.out.println(Arrays.toString(v) + " " + Arrays.equals(v, w) + " " + ricercaBinaria(v, 43, 0, v.length - 1) + " " + ricercaBinaria(v, 4, 0, v.length - 1));
        int[] col = new int[8];
        System.out.println(regine(col, 0, 8) + " " + Arrays.toString(col));
        System.out.println(ackermann(2, 3) + " " + ackermann(3, 3));
        try {
            fattInfinito(1);
        } catch (StackOverflowError e) {
            System.out.println("pila esaurita: " + e.getClass().getName());
        }
    }
    static long fattInfinito(long n) { return n * fattInfinito(n + 1); }
}
