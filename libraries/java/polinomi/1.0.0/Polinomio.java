// polinomi 1.0.0 - polinomi a coefficienti razionali per i programmi Java della PicoCalc.
package picocalc.polinomi;

import java.util.ArrayList;
import java.util.List;
import java.util.TreeSet;
import picocalc.frazioni.Frazione;

/** Polinomio a coefficienti razionali (frazioni esatte), dal termine noto al grado massimo. */
public final class Polinomio {
    private final Frazione[] c;

    public Polinomio(Frazione... coefficienti) {
        int n = coefficienti.length;
        while (n > 1 && coefficienti[n - 1].numeratore() == 0) n--;
        c = new Frazione[Math.max(n, 1)];
        for (int i = 0; i < c.length; i++) c[i] = i < coefficienti.length ? coefficienti[i] : Frazione.ZERO;
    }

    /** Dai coefficienti interi: Polinomio.di(-6, 11, -6, 1) = x^3 - 6x^2 + 11x - 6 */
    public static Polinomio di(long... coefficienti) {
        Frazione[] f = new Frazione[coefficienti.length];
        for (int i = 0; i < f.length; i++) f[i] = new Frazione(coefficienti[i]);
        return new Polinomio(f);
    }

    public int grado() { return c.length - 1; }
    public Frazione coefficiente(int i) { return i < c.length ? c[i] : Frazione.ZERO; }

    /** Valore con lo schema di Horner (esatto). */
    public Frazione valore(Frazione x) {
        Frazione r = Frazione.ZERO;
        for (int i = c.length - 1; i >= 0; i--) r = r.per(x).piu(c[i]);
        return r;
    }

    public Polinomio derivata() {
        if (c.length == 1) return di(0);
        Frazione[] d = new Frazione[c.length - 1];
        for (int i = 1; i < c.length; i++) d[i - 1] = c[i].per(new Frazione(i));
        return new Polinomio(d);
    }

    public Polinomio piu(Polinomio o) {
        Frazione[] s = new Frazione[Math.max(c.length, o.c.length)];
        for (int i = 0; i < s.length; i++) s[i] = coefficiente(i).piu(o.coefficiente(i));
        return new Polinomio(s);
    }

    public Polinomio per(Polinomio o) {
        Frazione[] p = new Frazione[c.length + o.c.length - 1];
        for (int i = 0; i < p.length; i++) p[i] = Frazione.ZERO;
        for (int i = 0; i < c.length; i++)
            for (int j = 0; j < o.c.length; j++) p[i + j] = p[i + j].piu(c[i].per(o.c[j]));
        return new Polinomio(p);
    }

    /** Radici razionali (teorema delle radici razionali sui coefficienti resi interi), in ordine crescente. */
    public List<Frazione> radiciRazionali() {
        long mcm = 1;
        for (Frazione f : c) mcm = mcm / Frazione.mcd(mcm, f.denominatore()) * f.denominatore();
        long[] k = new long[c.length];
        for (int i = 0; i < c.length; i++) k[i] = c[i].numeratore() * (mcm / c[i].denominatore());
        TreeSet<Frazione> trovate = new TreeSet<>();
        int basso = 0;
        while (basso < k.length - 1 && k[basso] == 0) { trovate.add(Frazione.ZERO); basso++; }
        final long a0 = Math.abs(k[basso]), an = Math.abs(k[k.length - 1]);
        if (k.length - 1 > basso) {
            for (long p = 1; p <= a0; p++) {
                if (a0 % p != 0) continue;
                for (long q = 1; q <= an; q++) {
                    if (an % q != 0) continue;
                    for (int s = -1; s <= 1; s += 2) {
                        Frazione x = new Frazione(s * p, q);
                        if (valore(x).numeratore() == 0) trovate.add(x);
                    }
                }
            }
        }
        return new ArrayList<>(trovate);
    }

    @Override public String toString() {
        StringBuilder sb = new StringBuilder();
        for (int i = c.length - 1; i >= 0; i--) {
            Frazione a = c[i];
            if (a.numeratore() == 0 && c.length > 1) continue;
            boolean neg = a.numeratore() < 0;
            Frazione m = neg ? a.opposta() : a;
            if (sb.length() > 0) sb.append(neg ? " - " : " + ");
            else if (neg) sb.append('-');
            boolean uno = m.equals(Frazione.UNO);
            if (i == 0 || !uno) sb.append(m.intera() ? m.toString() : "(" + m + ")");
            if (i >= 1) sb.append('x');
            if (i >= 2) sb.append('^').append(i);
        }
        return sb.toString();
    }
}
