import java.util.*;
import java.util.function.*;

// Lambda, riferimenti a metodi, interfacce funzionali, Comparator, Optional, forEach/removeIf/replaceAll
public class Funzioni {
    record Persona(String nome, int eta, String citta) {}
    @FunctionalInterface interface Operazione { int applica(int a, int b); }
    static int calcola(int a, int b, Operazione op) { return op.applica(a, b); }
    static Function<Integer, Integer> componi(Function<Integer, Integer> f, int volte) {
        Function<Integer, Integer> r = Function.identity();
        for (int i = 0; i < volte; i++) r = r.andThen(f);
        return r;
    }
    static Supplier<Integer> contatore() {
        int[] n = {0};
        return () -> ++n[0];
    }
    public static void main(String[] args) {
        Map<String, Operazione> ops = new LinkedHashMap<>();
        ops.put("+", (a, b) -> a + b);
        ops.put("-", (a, b) -> a - b);
        ops.put("*", (a, b) -> a * b);
        ops.put("max", Math::max);
        ops.put("pot", (a, b) -> (int) Math.pow(a, b));
        for (Map.Entry<String, Operazione> e : ops.entrySet()) System.out.print(e.getKey() + "=" + calcola(7, 3, e.getValue()) + " ");
        System.out.println();
        List<Persona> persone = new ArrayList<>(List.of(
            new Persona("Anna", 34, "Roma"), new Persona("Bruno", 28, "Milano"), new Persona("Carla", 34, "Napoli"),
            new Persona("Dario", 19, "Roma"), new Persona("Elisa", 28, "Torino")));
        persone.sort(Comparator.comparingInt(Persona::eta).thenComparing(Persona::nome, Comparator.reverseOrder()));
        persone.forEach(p -> System.out.print(p.nome() + ":" + p.eta() + " "));
        System.out.println();
        persone.sort(Comparator.comparing(Persona::citta).thenComparing(Comparator.comparing(Persona::eta).reversed()));
        System.out.println(persone.get(0) + " " + persone.get(persone.size() - 1).nome());
        Predicate<Persona> giovane = p -> p.eta() < 30;
        Predicate<Persona> romano = p -> p.citta().equals("Roma");
        int g = 0, gr = 0, nr = 0;
        for (Persona p : persone) { if (giovane.test(p)) g++; if (giovane.and(romano).test(p)) gr++; if (romano.negate().or(giovane).test(p)) nr++; }
        System.out.println(g + " " + gr + " " + nr);
        List<String> nomi = new ArrayList<>();
        persone.forEach(p -> nomi.add(p.nome()));
        nomi.replaceAll(String::toUpperCase);
        nomi.removeIf(s -> s.contains("R"));
        System.out.println(nomi);
        Function<Integer, Integer> doppio = x -> x * 2, piuUno = x -> x + 1;
        System.out.println(doppio.andThen(piuUno).apply(5) + " " + doppio.compose(piuUno).apply(5) + " " + componi(piuUno, 10).apply(0));
        BiFunction<String, Integer, String> ripeti = String::repeat;
        UnaryOperator<String> maiuscolo = String::toUpperCase;
        System.out.println(ripeti.andThen(maiuscolo).apply("ab", 3));
        Supplier<Integer> c1 = contatore(), c2 = contatore();
        c1.get(); c1.get();
        System.out.println(c1.get() + " " + c2.get());
        Consumer<List<Integer>> aggiungi = l -> l.add(99);
        Consumer<List<Integer>> stampa = l -> System.out.println("lista " + l);
        List<Integer> li = new ArrayList<>(List.of(1));
        aggiungi.andThen(stampa).accept(li);
        Optional<Persona> primo = Optional.empty();
        for (Persona p : persone) if (p.eta() > 30) { primo = Optional.of(p); break; }
        System.out.println(primo.map(Persona::nome).orElse("nessuno") + " " + primo.isPresent());
        Optional<String> vuoto = Optional.ofNullable(null);
        System.out.println(vuoto.orElse("vuoto") + " " + vuoto.isEmpty() + " " + Optional.of(5).filter(x -> x > 3).map(x -> x * 10).get());
        Map<String, List<String>> perCitta = new TreeMap<>();
        for (Persona p : persone) perCitta.computeIfAbsent(p.citta(), k -> new ArrayList<>()).add(p.nome());
        perCitta.forEach((citta, chi) -> System.out.print(citta + chi + " "));
        System.out.println();
        IntBinaryOperator mcd = (a, b) -> { while (b != 0) { int t = a % b; a = b; b = t; } return a; };
        IntPredicate pari = x -> x % 2 == 0;
        ToIntFunction<String> lunghezza = String::length;
        System.out.println(mcd.applyAsInt(48, 18) + " " + pari.test(7) + " " + lunghezza.applyAsInt("lambda"));
        Runnable saluto = () -> System.out.println("ciao dalla lambda");
        saluto.run();
        BiConsumer<String, Integer> riga = (k, v) -> System.out.print(k + v + ";");
        Map.of("z", 1).forEach(riga);
        System.out.println();
    }
}
