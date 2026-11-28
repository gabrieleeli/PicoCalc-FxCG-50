// try-with-resources come la JLS 14.20.3: close() in ordine inverso, l'eccezione di close() soppressa
// in quella del corpo (getSuppressed), la prima eccezione di close() senza eccezione del corpo,
// printStackTrace con le righe "Suppressed:" rientrate
public class RisorseSoppresse {
    static class R implements AutoCloseable {
        final String n; final boolean lancia;
        R(String n, boolean lancia) { this.n = n; this.lancia = lancia; }
        public void close() { System.out.println("close " + n); if (lancia) throw new IllegalStateException("chiusura " + n); }
    }
    public static void main(String[] a) {
        try (R x = new R("a", true)) {
            System.out.println("corpo 1");
        } catch (RuntimeException e) { System.out.println("1: " + e.getMessage() + " " + e.getSuppressed().length); }
        try (R x = new R("b", false)) {
            throw new RuntimeException("corpo 2");
        } catch (RuntimeException e) { System.out.println("2: " + e.getMessage() + " " + e.getSuppressed().length); }
        try (R x = new R("c", true)) {
            throw new RuntimeException("corpo 3");
        } catch (RuntimeException e) {
            System.out.println("3: " + e.getMessage() + " " + e.getSuppressed().length);
            for (Throwable t : e.getSuppressed()) System.out.println("  soppressa: " + t);
        }
        try (R x = new R("d", true); R y = new R("e", true)) {
            throw new RuntimeException("corpo 4");
        } catch (RuntimeException e) {
            System.out.println("4: " + e.getMessage() + " " + e.getSuppressed().length);
            for (Throwable t : e.getSuppressed()) System.out.println("  soppressa: " + t.getMessage());
        }
        try (R x = new R("f", true); R y = new R("g", true)) {
            System.out.println("corpo 5");
        } catch (RuntimeException e) {
            System.out.println("5: " + e.getMessage() + " " + e.getSuppressed().length);
            for (Throwable t : e.getSuppressed()) System.out.println("  soppressa: " + t.getMessage());
        }
        RuntimeException r = new RuntimeException("x");
        r.addSuppressed(new Exception("y"));
        r.printStackTrace();
    }
}
