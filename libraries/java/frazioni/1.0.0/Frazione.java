// frazioni 1.0.0 - frazioni esatte per i programmi Java della PicoCalc.
package picocalc.frazioni;

/** Frazione ridotta ai minimi termini con il denominatore positivo (immutabile). */
public final class Frazione implements Comparable<Frazione> {
    public static final Frazione ZERO = new Frazione(0, 1);
    public static final Frazione UNO = new Frazione(1, 1);

    private final long num;
    private final long den;

    public Frazione(long num, long den) {
        if (den == 0) throw new ArithmeticException("denominatore zero");
        if (den < 0) { num = -num; den = -den; }
        final long g = mcd(Math.abs(num), den);
        this.num = num / g;
        this.den = den / g;
    }

    public Frazione(long intero) { this(intero, 1); }

    public static long mcd(long a, long b) {
        while (b != 0) { final long t = a % b; a = b; b = t; }
        return a == 0 ? 1 : a;
    }

    /** "3/4", "-2", " 5 / 10 " */
    public static Frazione parse(String s) {
        final String t = s.trim();
        final int barra = t.indexOf('/');
        if (barra < 0) return new Frazione(Long.parseLong(t));
        return new Frazione(Long.parseLong(t.substring(0, barra).trim()), Long.parseLong(t.substring(barra + 1).trim()));
    }

    public long numeratore() { return num; }
    public long denominatore() { return den; }

    public Frazione piu(Frazione o) { return new Frazione(Math.addExact(Math.multiplyExact(num, o.den), Math.multiplyExact(o.num, den)), Math.multiplyExact(den, o.den)); }
    public Frazione meno(Frazione o) { return piu(o.opposta()); }
    public Frazione per(Frazione o) { return new Frazione(Math.multiplyExact(num, o.num), Math.multiplyExact(den, o.den)); }
    public Frazione diviso(Frazione o) {
        if (o.num == 0) throw new ArithmeticException("divisione per zero");
        return new Frazione(Math.multiplyExact(num, o.den), Math.multiplyExact(den, o.num));
    }
    public Frazione opposta() { return new Frazione(-num, den); }
    public Frazione inversa() { return new Frazione(den, num); }
    public Frazione potenza(int n) {
        Frazione r = UNO;
        Frazione b = n < 0 ? inversa() : this;
        for (int i = 0; i < Math.abs(n); i++) r = r.per(b);
        return r;
    }

    public boolean intera() { return den == 1; }
    public double valore() { return (double) num / den; }

    @Override public int compareTo(Frazione o) { return Long.compare(num * o.den, o.num * den); }
    @Override public boolean equals(Object o) { return o instanceof Frazione f && f.num == num && f.den == den; }
    @Override public int hashCode() { return Long.hashCode(num) * 31 + Long.hashCode(den); }
    @Override public String toString() { return den == 1 ? Long.toString(num) : num + "/" + den; }
}
