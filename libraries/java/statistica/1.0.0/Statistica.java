// statistica 1.0.0 - statistica a una e due variabili per i programmi Java della PicoCalc.
package picocalc.statistica;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** Statistica a una variabile (come STAT 1-VAR della fx-CG50) e retta di regressione. */
public final class Statistica {
    private Statistica() { }

    /** Retta y = a + b x con il coefficiente di correlazione r. */
    public record Retta(double a, double b, double r) {
        public double valore(double x) { return a + b * x; }
        @Override public String toString() { return String.format("y = %.4f + %.4fx (r = %.4f)", a, b, r); }
    }

    public static double media(List<Double> x) {
        if (x.isEmpty()) throw new IllegalArgumentException("nessun dato");
        double s = 0;
        for (double v : x) s += v;
        return s / x.size();
    }

    private static double scarti2(List<Double> x) {
        final double m = media(x);
        double s = 0;
        for (double v : x) s += (v - m) * (v - m);
        return s;
    }

    /** Deviazione standard della popolazione (sigma x della fx-CG50). */
    public static double devStdPop(List<Double> x) { return Math.sqrt(scarti2(x) / x.size()); }

    /** Deviazione standard campionaria (s x della fx-CG50). */
    public static double devStdCamp(List<Double> x) {
        if (x.size() < 2) throw new IllegalArgumentException("servono almeno due dati");
        return Math.sqrt(scarti2(x) / (x.size() - 1));
    }

    public static double mediana(List<Double> x) {
        List<Double> c = new ArrayList<>(x);
        Collections.sort(c);
        final int n = c.size();
        if (n == 0) throw new IllegalArgumentException("nessun dato");
        return n % 2 == 1 ? c.get(n / 2) : (c.get(n / 2 - 1) + c.get(n / 2)) / 2;
    }

    /** Quartili come la fx-CG50: mediane delle due meta' (senza la mediana se n e' dispari). */
    public static double[] quartili(List<Double> x) {
        List<Double> c = new ArrayList<>(x);
        Collections.sort(c);
        final int n = c.size();
        if (n < 2) throw new IllegalArgumentException("servono almeno due dati");
        List<Double> basso = c.subList(0, n / 2), alto = c.subList((n + 1) / 2, n);
        return new double[] {mediana(basso), mediana(c), mediana(alto)};
    }

    public static Retta regressione(List<Double> x, List<Double> y) {
        if (x.size() != y.size() || x.size() < 2) throw new IllegalArgumentException("servono almeno due coppie (x, y)");
        final double mx = media(x), my = media(y);
        double sxy = 0, sxx = 0, syy = 0;
        for (int i = 0; i < x.size(); i++) {
            sxy += (x.get(i) - mx) * (y.get(i) - my);
            sxx += (x.get(i) - mx) * (x.get(i) - mx);
            syy += (y.get(i) - my) * (y.get(i) - my);
        }
        final double b = sxy / sxx;
        return new Retta(my - b * mx, b, sxy / Math.sqrt(sxx * syy));
    }
}
