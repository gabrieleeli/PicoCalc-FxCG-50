import java.util.*;

// Tabelle del JDK (QJ28): hashCode e ordine d'iterazione di HashMap, HashSet, PriorityQueue, TreeMap, LinkedHashMap
public class RefCollezioni {
    static long x = 0x5DEECE66DL;
    static long next() { x ^= x << 13; x ^= x >>> 7; x ^= x << 17; return x; }
    static String parola() {
        int n = (int) ((next() >>> 60) & 7) + 1;
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < n; i++) sb.append((char) ('a' + (int) ((next() >>> 59) & 25) % 26));
        return sb.toString();
    }
    public static void main(String[] args) {
        StringBuilder sb = new StringBuilder();
        for (int t = 0; t < 40; t++) {
            Map<String, Integer> hm = new HashMap<>();
            Set<Integer> hs = new HashSet<>();
            PriorityQueue<Integer> pq = new PriorityQueue<>();
            Map<Integer, String> tm = new TreeMap<>();
            Map<String, Integer> lhm = new LinkedHashMap<>();
            int n = 5 + (int) ((next() >>> 58) & 31);
            for (int i = 0; i < n; i++) {
                String w = parola();
                int v = (int) (next() % 1000);
                hm.put(w, v);
                hs.add(v);
                pq.add(v);
                tm.put(v, w);
                lhm.put(w, i);
                if (i % 7 == 3) { hm.remove(w); hs.remove(v); }
            }
            sb.append(hm).append('\n').append(hs).append('\n').append(pq).append('\n').append(tm).append('\n').append(lhm).append('\n');
            sb.append(hm.hashCode()).append(' ').append(hs.hashCode()).append(' ').append(hm.keySet()).append(' ').append(hm.values()).append('\n');
        }
        for (int i = 0; i < 200; i++) {
            String w = parola();
            sb.append(w).append('=').append(w.hashCode()).append(' ');
        }
        sb.append('\n'); System.out.print(sb); sb.setLength(0);
        sb.append(Integer.valueOf(-7).hashCode()).append(' ').append(Long.valueOf(-7L).hashCode()).append(' ').append(Double.valueOf(-7.5).hashCode()).append(' ')
          .append(Float.valueOf(2.5f).hashCode()).append(' ').append(Boolean.FALSE.hashCode()).append(' ').append(Character.valueOf('q').hashCode()).append(' ')
          .append(List.of(1, 2, 3).hashCode()).append(' ').append(Arrays.hashCode(new int[]{1, 2, 3})).append(' ').append(Objects.hash("a", 1, null)).append(' ')
          .append(Map.of("k", 1).hashCode()).append(' ').append(Map.entry("k", 1).hashCode()).append('\n');
        Set<String> grande = new HashSet<>();
        for (int i = 0; i < 300; i++) grande.add("k" + i);
        sb.append(grande).append('\n');
        Map<Integer, Integer> neg = new HashMap<>();
        for (int i = -20; i < 20; i += 3) neg.put(i * 1000003, i);
        sb.append(neg).append('\n');
        System.out.print(sb);
    }
}
