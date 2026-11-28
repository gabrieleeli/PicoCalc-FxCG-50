import java.util.*;

// Analisi di un testo: frequenze, parole piu' lunghe, tabella formattata, StringBuilder
public class Testo {
    static final String TESTO = """
        Nel mezzo del cammin di nostra vita
        mi ritrovai per una selva oscura,
        che' la diritta via era smarrita.
        Ahi quanto a dir qual era e' cosa dura
        esta selva selvaggia e aspra e forte
        che nel pensier rinova la paura!""";
    public static void main(String[] args) {
        String[] righe = TESTO.split("\n");
        System.out.println(righe.length + " righe, " + TESTO.length() + " caratteri");
        Map<String, Integer> freq = new TreeMap<>();
        int parole = 0;
        for (String r : righe) {
            for (String w : r.toLowerCase().split("[^a-z']+")) {
                if (w.isEmpty()) continue;
                parole++;
                freq.put(w, freq.getOrDefault(w, 0) + 1);
            }
        }
        System.out.println(parole + " parole, " + freq.size() + " diverse");
        List<Map.Entry<String, Integer>> voci = new ArrayList<>(freq.entrySet());
        voci.sort(Map.Entry.<String, Integer>comparingByValue().reversed().thenComparing(Map.Entry.comparingByKey()));
        for (int i = 0; i < 5; i++) System.out.printf("%-8s %2d %s%n", voci.get(i).getKey(), voci.get(i).getValue(), "#".repeat(voci.get(i).getValue()));
        String lunga = "";
        for (String w : freq.keySet()) if (w.length() > lunga.length()) lunga = w;
        System.out.println("piu' lunga: " + lunga);
        int[] lettere = new int[26];
        for (char c : TESTO.toLowerCase().toCharArray()) if (c >= 'a' && c <= 'z') lettere[c - 'a']++;
        StringBuilder top = new StringBuilder();
        for (int k = 0; k < 3; k++) {
            int best = 0;
            for (int i = 1; i < 26; i++) if (lettere[i] > lettere[best]) best = i;
            top.append((char) ('a' + best)).append('=').append(lettere[best]).append(' ');
            lettere[best] = -1;
        }
        System.out.println(top.toString().trim());
        for (String r : righe) {
            StringBuilder inv = new StringBuilder();
            String[] ws = r.split(" ");
            for (int i = ws.length - 1; i >= 0; i--) inv.append(ws[i]).append(i > 0 ? " " : "");
            System.out.println(String.format("%2d|%-40s|", r.length(), inv));
        }
        String iniziali = "";
        for (String r : righe) iniziali += Character.toUpperCase(r.charAt(0));
        System.out.println(iniziali + " " + String.join(",", new TreeSet<>(Arrays.asList(righe[4].split(" ")))));
    }
}
