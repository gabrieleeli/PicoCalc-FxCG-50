import java.util.*;

// ArrayList, LinkedList, ArrayDeque, PriorityQueue, HashSet, TreeSet, HashMap, TreeMap, LinkedHashMap, Collections
public class Collezioni {
    public static void main(String[] args) {
        List<Integer> l = new ArrayList<>(List.of(5, 3, 8, 1, 9, 2));
        l.add(7);
        l.add(0, 4);
        l.remove(Integer.valueOf(8));
        l.remove(0);
        l.set(1, 30);
        System.out.println(l + " " + l.size() + " " + l.get(2) + " " + l.indexOf(9) + " " + l.contains(30) + " " + l.lastIndexOf(100));
        Collections.sort(l);
        System.out.println(l + " " + Collections.max(l) + " " + Collections.min(l) + " " + Collections.frequency(l, 2));
        l.sort(Comparator.reverseOrder());
        System.out.println(l);
        Collections.reverse(l);
        Collections.swap(l, 0, l.size() - 1);
        System.out.println(l + " " + l.subList(1, 3) + " " + l.isEmpty());
        l.removeIf(x -> x % 2 == 0);
        System.out.println(l);
        List<String> parole = new LinkedList<>(Arrays.asList("pera", "mela", "uva"));
        parole.add(1, "kiwi");
        ((LinkedList<String>) parole).addFirst("fico");
        System.out.println(parole + " " + ((LinkedList<String>) parole).getLast() + " " + parole.indexOf("uva"));
        Iterator<String> it = parole.iterator();
        while (it.hasNext()) if (it.next().length() == 4) it.remove();
        System.out.println(parole);
        Deque<Integer> pila = new ArrayDeque<>();
        for (int i = 1; i <= 4; i++) pila.push(i * 10);
        System.out.println(pila + " " + pila.peek() + " " + pila.pop() + " " + pila);
        Queue<String> coda = new ArrayDeque<>();
        coda.offer("a"); coda.offer("b"); coda.add("c");
        System.out.println(coda.poll() + " " + coda.peek() + " " + coda.size() + " " + coda);
        PriorityQueue<Integer> pq = new PriorityQueue<>(List.of(7, 2, 9, 4, 1));
        StringBuilder sb = new StringBuilder();
        while (!pq.isEmpty()) sb.append(pq.poll()).append(' ');
        System.out.println(sb.toString().trim());
        PriorityQueue<String> pqs = new PriorityQueue<>(Comparator.comparing(String::length).thenComparing(Comparator.reverseOrder()));
        pqs.addAll(List.of("ccc", "a", "bb", "dd", "e"));
        List<String> ordine = new ArrayList<>();
        while (!pqs.isEmpty()) ordine.add(pqs.remove());
        System.out.println(ordine);
        Set<String> hs = new HashSet<>(List.of("banana", "mela", "arancia", "kiwi", "pera"));
        hs.add("mela");
        System.out.println(hs + " " + hs.size() + " " + hs.contains("kiwi"));
        TreeSet<Integer> ts = new TreeSet<>(List.of(50, 10, 40, 20, 30));
        System.out.println(ts + " " + ts.first() + " " + ts.last() + " " + ts.floor(35) + " " + ts.ceiling(35) + " " + ts.higher(50) + " " + ts.headSet(30) + " " + ts.tailSet(30) + " " + ts.descendingSet());
        Map<String, Integer> eta = new HashMap<>();
        eta.put("Anna", 30); eta.put("Bruno", 25); eta.put("Carla", 35); eta.put("Dario", 28);
        eta.put("Anna", 31);
        System.out.println(eta + " " + eta.get("Bruno") + " " + eta.getOrDefault("Zeno", -1) + " " + eta.containsKey("Carla") + " " + eta.containsValue(28));
        for (Map.Entry<String, Integer> e : eta.entrySet()) if (e.getValue() > 28) System.out.print(e.getKey() + "=" + e.getValue() + " ");
        System.out.println();
        Map<String, Integer> conta = new TreeMap<>();
        for (String w : "il gatto e il cane e il topo".split(" ")) conta.merge(w, 1, Integer::sum);
        System.out.println(conta + " " + ((TreeMap<String, Integer>) conta).firstKey() + " " + ((TreeMap<String, Integer>) conta).lastEntry());
        Map<Character, List<String>> perIniziale = new LinkedHashMap<>();
        for (String w : List.of("ape", "bue", "asino", "cane", "bisonte")) perIniziale.computeIfAbsent(w.charAt(0), k -> new ArrayList<>()).add(w);
        System.out.println(perIniziale + " " + perIniziale.keySet() + " " + perIniziale.values());
        eta.remove("Dario");
        eta.putIfAbsent("Elena", 22);
        eta.replaceAll((k, v) -> v + 1);
        System.out.println(new TreeMap<>(eta));
        List<Integer> nonModificabile = Collections.unmodifiableList(new ArrayList<>(List.of(1, 2)));
        try { nonModificabile.add(3); } catch (UnsupportedOperationException e) { System.out.println("non modificabile"); }
        List<String> copie = new ArrayList<>(Collections.nCopies(3, "x"));
        copie.addAll(List.of("y", "z"));
        System.out.println(copie + " " + String.join("", copie) + " " + Collections.emptyList() + " " + List.of().size());
        int[] numeri = {4, 2, 7};
        List<Integer> daArray = new ArrayList<>();
        for (int n : numeri) daArray.add(n);
        Integer[] indietro = daArray.toArray(new Integer[0]);
        System.out.println(Arrays.toString(indietro) + " " + daArray.equals(List.of(4, 2, 7)) + " " + daArray.hashCode());
    }
}
