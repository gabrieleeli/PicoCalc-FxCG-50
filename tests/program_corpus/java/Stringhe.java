// String, StringBuilder, Character, identita' delle stringhe
public class Stringhe {
    static boolean palindromo(String s) {
        String t = s.toLowerCase().replaceAll("[^a-z]", "");
        return new StringBuilder(t).reverse().toString().equals(t);
    }
    static int vocali(String s) {
        int n = 0;
        for (char c : s.toCharArray()) if ("aeiouAEIOU".indexOf(c) >= 0) n++;
        return n;
    }
    public static void main(String[] args) {
        String s = "  Ciao, Mondo Java!  ";
        System.out.println("[" + s.trim() + "] [" + s.strip() + "] " + s.length() + " " + s.isBlank() + " " + "".isEmpty());
        String t = s.trim();
        System.out.println(t.toUpperCase() + " " + t.toLowerCase() + " " + t.charAt(6) + " " + t.indexOf('o') + " " + t.lastIndexOf("o") + " " + t.indexOf("xyz"));
        System.out.println(t.substring(6) + "|" + t.substring(0, 4) + "|" + t.replace('o', '0') + "|" + t.replace("Java", "Kotlin"));
        System.out.println(t.contains("Mondo") + " " + t.startsWith("Ciao") + " " + t.endsWith("!") + " " + t.equalsIgnoreCase("CIAO, MONDO JAVA!"));
        System.out.println("abc".compareTo("abd") + " " + "b".compareTo("a") + " " + "abc".compareTo("ab") + " " + "Z".compareToIgnoreCase("a"));
        String[] parti = "uno, due,tre ,  quattro".split("\\s*,\\s*");
        System.out.println(parti.length + " " + String.join("|", parti));
        System.out.println(java.util.Arrays.toString("a1b22c333".split("\\d+")) + " " + java.util.Arrays.toString("a,b,,c,,".split(",")));
        System.out.println("ab".repeat(3) + " " + String.valueOf(3.5) + " " + String.valueOf(true) + " " + String.valueOf(new char[]{'x', 'y'}));
        System.out.println(palindromo("I topi non avevano nipoti") + " " + palindromo("Java") + " " + vocali("Programmazione"));
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < 5; i++) sb.append(i).append(',');
        sb.setLength(sb.length() - 1);
        sb.insert(0, "[").append("]");
        System.out.println(sb + " " + sb.length() + " " + sb.indexOf("3") + " " + sb.charAt(1));
        sb.reverse();
        sb.deleteCharAt(0).setCharAt(0, '#');
        System.out.println(sb.toString() + " " + sb.delete(0, 2) + " " + sb.replace(0, 1, "XY"));
        String a = "java";
        String b = "ja" + "va";
        String c = new String("java");
        String d = "ja";
        String e = d + "va";
        System.out.println((a == b) + " " + (a == c) + " " + a.equals(c) + " " + (a == e) + " " + (a == e.intern()));
        System.out.println(Character.isDigit('7') + " " + Character.isLetter('x') + " " + Character.isUpperCase('Q') + " " + Character.toUpperCase('q') + " " + Character.getNumericValue('9') + " " + (char) ('A' + 25) + " " + Character.isWhitespace('\t'));
        int[] conta = new int[26];
        for (char ch : "mississippi".toCharArray()) conta[ch - 'a']++;
        StringBuilder r = new StringBuilder();
        for (int i = 0; i < 26; i++) if (conta[i] > 0) r.append((char) ('a' + i)).append(conta[i]);
        System.out.println(r);
        String blocco = """
            Riga uno
              Riga due \
            continua
            Fine""";
        System.out.println(blocco);
        System.out.println("tab\there \"virgolette\" \\ backslash è " + "ok".hashCode() + " " + "".hashCode() + " " + "Mondo".hashCode());
        System.out.println(String.format("|%10s|%-10s|%.3s|", "destra", "sinistra", "troncato"));
        System.out.println("a-b-c".replaceAll("-", "+") + " " + "x1y2".matches("[a-z]\\d[a-z]\\d") + " " + "  a  b ".strip().replaceAll(" +", "_"));
        char[] cs = t.toCharArray();
        java.util.Arrays.sort(cs);
        System.out.println(new String(cs).trim() + " " + String.valueOf(cs, 0, 3).length());
    }
}
