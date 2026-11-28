// v1.21.0 (QJ28): Double.toString e Float.toString alle potenze di due e ai loro vicini, dove
// l'intervallo dei valori che si arrotondano al numero e' asimmetrico (sotto e' la meta' di
// sopra): il decimale piu' corto puo' non essere quello piu' vicino con quelle cifre. Tutti gli
// esponenti dei double (subnormali compresi) e dei float, con Math.scalb e i bit.
public class RefPotenzeDue {
    public static void main(String[] args) {
        StringBuilder sb = new StringBuilder();
        for (int e = -1074; e <= 1023; e++) {
            long b = Double.doubleToLongBits(Math.scalb(1.0, e));
            sb.append(e);
            for (long k = -1; k <= 1; k++) sb.append(' ').append(Double.longBitsToDouble(b + k));
            sb.append('\n');
            if (sb.length() > 4000) { System.out.print(sb); sb.setLength(0); }
        }
        for (int e = -149; e <= 127; e++) {
            int b = Float.floatToIntBits(Math.scalb(1.0f, e));
            sb.append('f').append(e);
            for (int k = -1; k <= 1; k++) sb.append(' ').append(Float.intBitsToFloat(b + k));
            sb.append('\n');
        }
        System.out.print(sb);
    }
}
