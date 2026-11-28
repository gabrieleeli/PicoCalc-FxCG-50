// Un array di riferimenti passato da solo a un parametro varargs e' l'array degli argomenti
// (JLS 15.12.4.2): Arrays.asList(Integer[]) e' List<Integer>, List.of(String[]) e' List<String>;
// un array di primitivi e' un solo elemento (List<int[]>)
import java.util.*;

public class ArrayComeLista {
    public static void main(String[] args) {
        Integer[] numeri = {5, 3, 8, 1};
        List<Integer> l = Arrays.asList(numeri);
        System.out.println(l + " " + l.size() + " " + l.get(2) + " " + l.contains(8));
        List<Integer> copia = new ArrayList<>(Arrays.asList(numeri));
        Collections.sort(copia);
        System.out.println(copia);
        String[] nomi = {"Rosa", "Anna", "Ugo"};
        List<String> ln = List.of(nomi);
        System.out.println(ln + " " + ln.indexOf("Anna"));
        Set<String> s = new TreeSet<>(Arrays.asList(nomi));
        System.out.println(s);
        int[] primitivi = {1, 2, 3};
        List<int[]> lp = Arrays.asList(primitivi);
        System.out.println(lp.size() + " " + lp.get(0).length);
        try {
            l.add(9);
        } catch (UnsupportedOperationException e) {
            System.out.println("dimensione fissa");
        }
        List<Object> misti = Arrays.asList(1, "due", 3.0);
        System.out.println(misti);
        System.out.println(Arrays.asList().size() + " " + Arrays.asList("solo"));
    }
}
