import java.util.Arrays;

// Array, matrici, java.util.Arrays, varargs
public class Matrici {
    static int[][] prodotto(int[][] a, int[][] b) {
        int n = a.length, m = b[0].length, k = b.length;
        int[][] c = new int[n][m];
        for (int i = 0; i < n; i++)
            for (int j = 0; j < m; j++)
                for (int t = 0; t < k; t++) c[i][j] += a[i][t] * b[t][j];
        return c;
    }
    static int[][] trasposta(int[][] a) {
        int[][] t = new int[a[0].length][a.length];
        for (int i = 0; i < a.length; i++) for (int j = 0; j < a[i].length; j++) t[j][i] = a[i][j];
        return t;
    }
    static int somma(int... valori) {
        int s = 0;
        for (int v : valori) s += v;
        return s;
    }
    static String unisci(String sep, Object... parti) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < parti.length; i++) { if (i > 0) sb.append(sep); sb.append(parti[i]); }
        return sb.toString();
    }
    static double media(double[] v) { double s = 0; for (double x : v) s += x; return v.length == 0 ? 0 : s / v.length; }
    public static void main(String[] args) {
        int[][] a = {{1, 2, 3}, {4, 5, 6}};
        int[][] b = {{7, 8}, {9, 10}, {11, 12}};
        System.out.println(Arrays.deepToString(prodotto(a, b)));
        System.out.println(Arrays.deepToString(trasposta(a)));
        int[][] irregolare = new int[3][];
        for (int i = 0; i < 3; i++) { irregolare[i] = new int[i + 1]; Arrays.fill(irregolare[i], i + 1); }
        System.out.println(Arrays.deepToString(irregolare) + " " + irregolare[2].length);
        int[] v = {5, 3, 9, 1, 7, 3};
        int[] copia = Arrays.copyOf(v, 8);
        Arrays.sort(v);
        System.out.println(Arrays.toString(v) + " " + Arrays.toString(copia) + " " + Arrays.binarySearch(v, 7) + " " + Arrays.binarySearch(v, 4));
        System.out.println(Arrays.toString(Arrays.copyOfRange(v, 1, 4)) + " " + Arrays.equals(v, new int[]{1, 3, 3, 5, 7, 9}) + " " + (v == copia));
        String[] nomi = {"Zoe", "anna", "Bruno", "carla"};
        Arrays.sort(nomi);
        System.out.println(Arrays.toString(nomi));
        Arrays.sort(nomi, String.CASE_INSENSITIVE_ORDER);
        System.out.println(Arrays.toString(nomi));
        Integer[] boxed = {4, 1, 3};
        Arrays.sort(boxed, (x, y) -> y - x);
        System.out.println(Arrays.toString(boxed));
        System.out.println(somma() + " " + somma(1) + " " + somma(1, 2, 3) + " " + somma(new int[]{10, 20}));
        System.out.println(unisci("-", "a", 1, 2.5, 'c', true, null));
        double[] d = new double[4];
        d[0] = 1.5; d[3] = 2.5;
        System.out.println(Arrays.toString(d) + " " + media(d) + " " + media(new double[0]));
        char[][] griglia = new char[3][3];
        for (char[] riga : griglia) Arrays.fill(riga, '.');
        griglia[1][1] = 'X'; griglia[0][2] = 'O';
        for (char[] riga : griglia) System.out.println(new String(riga));
        boolean[] flag = new boolean[3];
        String[] vuote = new String[2];
        long[] grandi = {1L << 40, -5};
        System.out.println(Arrays.toString(flag) + Arrays.toString(vuote) + Arrays.toString(grandi));
        int[][] id = new int[3][3];
        for (int i = 0; i < 3; i++) id[i][i] = 1;
        int traccia = 0;
        for (int i = 0; i < id.length; i++) traccia += id[i][i];
        System.out.println("traccia " + traccia);
    }
}
