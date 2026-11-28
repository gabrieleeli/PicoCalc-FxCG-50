import java.util.*;

// System.exit con un codice, finally non eseguito dopo exit, System.err
public class Uscita {
    static void controlla(List<Integer> l) {
        for (int x : l) {
            if (x < 0) {
                System.err.println("valore negativo: " + x);
                System.exit(3);
            }
            System.out.println("ok " + x);
        }
    }
    public static void main(String[] args) {
        try {
            controlla(List.of(5, 8, -2, 9));
        } finally {
            System.out.println("finally (non con exit)");
        }
    }
}
