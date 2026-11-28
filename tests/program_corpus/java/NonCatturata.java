// Eccezione non catturata con la causa: Exception in thread "main", le pile, codice d'uscita 1
public class NonCatturata {
    static class ErroreDati extends RuntimeException {
        ErroreDati(String m, Throwable causa) { super(m, causa); }
    }
    static int analizza(String s) {
        try {
            return Integer.parseInt(s.trim());
        } catch (NumberFormatException e) {
            throw new ErroreDati("dato non valido: '" + s + "'", e);
        }
    }
    static int somma(String[] dati) {
        int t = 0;
        for (String d : dati) t += analizza(d);
        return t;
    }
    public static void main(String[] args) {
        System.out.println(somma(new String[]{"1", " 2 ", "3"}));
        System.out.println("prima dell'errore");
        System.out.println(somma(new String[]{"4", "cinque"}));
        System.out.println("mai stampato");
    }
}
