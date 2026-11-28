import java.util.ArrayList;
import java.util.List;
import java.util.Scanner;
import picocalc.statistica.Statistica;

// Esempio della libreria Java statistica: coppie (x, y) dall'ingresso, statistica e regressione
public class Statistiche {
    public static void main(String[] args) {
        Scanner in = new Scanner(System.in);
        List<Double> x = new ArrayList<>(), y = new ArrayList<>();
        while (in.hasNextDouble()) {
            x.add(in.nextDouble());
            if (!in.hasNextDouble()) break;
            y.add(in.nextDouble());
        }
        System.out.printf("n = %d%n", x.size());
        System.out.printf("media x = %.4f, sigma x = %.4f, s x = %.4f%n", Statistica.media(x), Statistica.devStdPop(x), Statistica.devStdCamp(x));
        double[] q = Statistica.quartili(y);
        System.out.printf("y: Q1 = %.2f, mediana = %.2f, Q3 = %.2f%n", q[0], q[1], q[2]);
        Statistica.Retta retta = Statistica.regressione(x, y);
        System.out.println(retta);
        System.out.printf("stima per x = 10: %.3f%n", retta.valore(10));
    }
}
