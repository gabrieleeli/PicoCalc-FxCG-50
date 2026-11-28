// Errori nell'inizializzazione delle classi (JLS 12.4.2): ExceptionInInitializerError con la causa,
// la classe in errore (NoClassDefFoundError al secondo uso, con la causa del JDK 21), la superclasse
// che fallisce, un Error che resta se stesso; l'ultimo uso non catturato: codice d'uscita 1
public class ErroriInizializzazione {
    static class S { static int v = 1 / Integer.parseInt("0"); static int w = 5; }
    static class Base { static int b = carica("Base"); }
    static class Derivata extends Base { static int d = carica("Derivata"); }
    static int carica(String n) { System.out.println("init " + n); if (n.equals("Base")) throw new IllegalStateException("base rotta"); return 1; }
    static class Err { static { if (true) throw new AssertionError("errore"); } static int x = 1; }
    public static void main(String[] a) {
        try { System.out.println(S.v); } catch (Throwable t) { System.out.println(t + " | " + t.getCause()); }
        try { System.out.println(S.w); } catch (Throwable t) { System.out.println(t); }
        try { System.out.println(Derivata.d); } catch (Throwable t) { System.out.println(t + " | " + t.getCause()); }
        try { System.out.println(Base.b); } catch (Throwable t) { System.out.println(t); }
        try { System.out.println(Err.x); } catch (Throwable t) { System.out.println(t + " | " + t.getCause()); }
        S.v = 3;
    }
}
