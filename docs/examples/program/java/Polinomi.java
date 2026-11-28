import java.util.List;
import picocalc.frazioni.Frazione;
import picocalc.polinomi.Polinomio;

// Esempio delle librerie Java frazioni e polinomi (LIB > INSTALL polinomi installa anche frazioni)
public class Polinomi {
    public static void main(String[] args) {
        Frazione a = Frazione.parse("3/4"), b = new Frazione(-5, 6);
        System.out.println(a + " + " + b + " = " + a.piu(b) + ", " + a + " * " + b + " = " + a.per(b) + ", (" + a + ")^-2 = " + a.potenza(-2));
        Polinomio p = Polinomio.di(-6, 11, -6, 1);
        System.out.println("p(x) = " + p + ", grado " + p.grado());
        System.out.println("p'(x) = " + p.derivata() + ", p(1/2) = " + p.valore(new Frazione(1, 2)));
        List<Frazione> radici = p.radiciRazionali();
        System.out.println("radici razionali: " + radici);
        Polinomio q = new Polinomio(new Frazione(-1, 3), Frazione.ZERO, new Frazione(3));
        System.out.println("q(x) = " + q + " -> radici " + q.radiciRazionali() + ", p*q = " + p.per(q));
        Polinomio r = Polinomio.di(0, 0, 2, -1);
        System.out.println("r(x) = " + r + " -> radici " + r.radiciRazionali() + ", r + p = " + r.piu(p));
        try {
            new Frazione(1, 0);
        } catch (ArithmeticException e) {
            System.out.println("errore: " + e.getMessage());
        }
    }
}
