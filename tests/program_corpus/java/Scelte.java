import java.util.*;

// switch (classico, frecce, espressioni, stringhe, enum, yield), instanceof con il modello, etichette, ternari
public class Scelte {
    enum Giorno { LUN, MAR, MER, GIO, VEN, SAB, DOM }
    static String tipo(Giorno g) {
        return switch (g) {
            case SAB, DOM -> "festivo";
            case VEN -> { String s = "quasi"; yield s + " festivo"; }
            default -> "feriale";
        };
    }
    static int giorniDelMese(int mese, int anno) {
        switch (mese) {
            case 2:
                return (anno % 4 == 0 && anno % 100 != 0) || anno % 400 == 0 ? 29 : 28;
            case 4: case 6: case 9: case 11:
                return 30;
            default:
                return 31;
        }
    }
    static String descrivi(Object o) {
        if (o instanceof Integer i && i > 10) return "intero grande " + i;
        if (o instanceof Integer i) return "intero " + i;
        if (o instanceof String s && !s.isEmpty()) return "stringa di " + s.length();
        if (o instanceof int[] a) return "array di " + a.length;
        if (o == null) return "null";
        return "altro: " + o.getClass().getSimpleName();
    }
    static int punteggio(String carta) {
        switch (carta.toUpperCase()) {
            case "A": return 11;
            case "K": case "Q": case "J": return 10;
            default:
                try { return Integer.parseInt(carta); } catch (NumberFormatException e) { return 0; }
        }
    }
    public static void main(String[] args) {
        for (Giorno g : Giorno.values()) System.out.print(g + "=" + tipo(g) + " ");
        System.out.println();
        int tot = 0;
        for (int m = 1; m <= 12; m++) tot += giorniDelMese(m, 2024);
        System.out.println(tot + " " + giorniDelMese(2, 1900) + " " + giorniDelMese(2, 2000));
        System.out.println(descrivi(5) + "; " + descrivi(50) + "; " + descrivi("ciao") + "; " + descrivi("") + "; " + descrivi(new int[3]) + "; " + descrivi(null) + "; " + descrivi(2.5));
        int somma = 0;
        for (String c : "A K 7 x Q 10".split(" ")) somma += punteggio(c);
        System.out.println("punti " + somma);
        String voto = "B";
        int fallthrough = 0;
        switch (voto) {
            case "A": fallthrough += 1;
            case "B": fallthrough += 10;
            case "C": fallthrough += 100; break;
            case "D": fallthrough += 1000;
        }
        System.out.println(fallthrough);
        char op = '*';
        int r = switch (op) { case '+' -> 2 + 3; case '*' -> 2 * 3; default -> throw new IllegalStateException("op " + op); };
        System.out.println(r);
        esterno:
        for (int i = 0; i < 5; i++) {
            for (int j = 0; j < 5; j++) {
                if (j == 3) continue esterno;
                if (i == 3) break esterno;
                System.out.print(i * 10 + j + " ");
            }
        }
        System.out.println();
        int n = 15;
        String fb = n % 15 == 0 ? "FizzBuzz" : n % 3 == 0 ? "Fizz" : n % 5 == 0 ? "Buzz" : String.valueOf(n);
        System.out.println(fb);
        StringBuilder sb = new StringBuilder();
        for (int i = 1; i <= 15; i++) sb.append(i % 15 == 0 ? "FB" : i % 3 == 0 ? "F" : i % 5 == 0 ? "B" : Integer.toString(i)).append(i < 15 ? "," : "");
        System.out.println(sb);
        Giorno oggi = Giorno.valueOf("MER");
        System.out.println(oggi.ordinal() + " " + oggi.compareTo(Giorno.VEN) + " " + Giorno.values().length + " " + oggi.name().toLowerCase());
        try { Giorno.valueOf("XYZ"); } catch (IllegalArgumentException e) { System.out.println(e.getMessage()); }
        int k = 0;
        do { k += 3; } while (k < 10);
        int w = 100;
        while (w > 1) w /= 3;
        System.out.println(k + " " + w);
    }
}
