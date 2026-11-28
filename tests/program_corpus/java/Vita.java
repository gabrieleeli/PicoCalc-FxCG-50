// Il gioco della vita di Conway su una griglia toroidale
public class Vita {
    static final int R = 10, C = 20;
    static boolean[][] passo(boolean[][] g) {
        boolean[][] n = new boolean[R][C];
        for (int i = 0; i < R; i++)
            for (int j = 0; j < C; j++) {
                int vivi = 0;
                for (int di = -1; di <= 1; di++)
                    for (int dj = -1; dj <= 1; dj++)
                        if ((di != 0 || dj != 0) && g[(i + di + R) % R][(j + dj + C) % C]) vivi++;
                n[i][j] = g[i][j] ? vivi == 2 || vivi == 3 : vivi == 3;
            }
        return n;
    }
    static String disegna(boolean[][] g) {
        StringBuilder sb = new StringBuilder();
        for (boolean[] riga : g) {
            for (boolean b : riga) sb.append(b ? '#' : '.');
            sb.append('\n');
        }
        return sb.toString();
    }
    static int conta(boolean[][] g) { int n = 0; for (boolean[] r : g) for (boolean b : r) if (b) n++; return n; }
    public static void main(String[] args) {
        boolean[][] g = new boolean[R][C];
        int[][] aliante = {{0, 1}, {1, 2}, {2, 0}, {2, 1}, {2, 2}};
        for (int[] p : aliante) g[p[0]][p[1]] = true;
        int[][] lampeggiatore = {{5, 10}, {5, 11}, {5, 12}};
        for (int[] p : lampeggiatore) g[p[0]][p[1]] = true;
        System.out.print(disegna(g));
        for (int t = 1; t <= 12; t++) {
            g = passo(g);
            if (t % 4 == 0) System.out.println("generazione " + t + ": " + conta(g) + " vive\n" + disegna(g));
        }
    }
}
