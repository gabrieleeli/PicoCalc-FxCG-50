import java.util.*;

// Scanner: interi, reali, parole, righe, hasNext..., input finito
public class Ingresso {
    public static void main(String[] args) {
        Scanner in = new Scanner(System.in);
        System.out.print("Quanti numeri? ");
        int n = in.nextInt();
        long somma = 0;
        int max = Integer.MIN_VALUE;
        for (int i = 0; i < n; i++) {
            int x = in.nextInt();
            somma += x;
            max = Math.max(max, x);
        }
        System.out.println("somma " + somma + " max " + max + " media " + (double) somma / n);
        double r = in.nextDouble();
        System.out.printf("area del cerchio di raggio %.2f: %.3f%n", r, Math.PI * r * r);
        String parola = in.next();
        in.nextLine();
        String riga = in.nextLine();
        System.out.println("[" + parola + "] [" + riga + "]");
        boolean b = in.nextBoolean();
        long grande = in.nextLong();
        System.out.println(b + " " + (grande * 2));
        int righe = 0;
        List<String> parole = new ArrayList<>();
        while (in.hasNextLine()) {
            String l = in.nextLine();
            if (l.isBlank()) continue;
            righe++;
            for (String p : l.trim().split("\\s+")) parole.add(p);
        }
        System.out.println(righe + " righe, " + parole.size() + " parole: " + parole);
        Scanner s2 = new Scanner("10 20 abc 30");
        int tot = 0;
        while (s2.hasNext()) {
            if (s2.hasNextInt()) tot += s2.nextInt();
            else System.out.println("non un intero: " + s2.next());
        }
        System.out.println("tot " + tot);
        try {
            new Scanner("x").nextInt();
        } catch (InputMismatchException e) {
            System.out.println("InputMismatchException " + e.getMessage());
        }
        try {
            in.nextLine();
        } catch (NoSuchElementException e) {
            System.out.println(e.getMessage());
        }
        in.close();
    }
}
