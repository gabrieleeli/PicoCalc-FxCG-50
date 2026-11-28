// v1.21.0 (QJ28): Character (classificazione, maiuscole e minuscole, valori numerici e cifre)
// negli intervalli esatti di DJ7: latino fino a U+017F, greco, cirillico con il supplemento,
// ebraico, arabo, cifre arabo-indiche, devanagari e thai, latino esteso aggiuntivo, kana,
// ideogrammi CJK, hangul, larghezza piena; String.toUpperCase con ß, legature e ŉ.
public class RefCaratteri {
    public static void main(String[] a) {
        StringBuilder sb = new StringBuilder();
        int[][] ranges = {{0x0, 0x17f}, {0x386, 0x3ce}, {0x400, 0x52f}, {0x5d0, 0x5ea}, {0x620, 0x64a}, {0x660, 0x669}, {0x6f0, 0x6f9}, {0x966, 0x96f}, {0xe50, 0xe59}, {0x1e00, 0x1eff}, {0x3041, 0x3096}, {0x30a1, 0x30fa}, {0x4e00, 0x4e3f}, {0xac00, 0xac3f}, {0xff10, 0xff5a}};
        for (int[] r : ranges)
            for (int c = r[0]; c <= r[1]; c++) {
                char ch = (char) c;
                sb.append(Integer.toHexString(c)).append(' ')
                  .append(Character.isLetter(ch) ? 'L' : '-').append(Character.isDigit(ch) ? 'D' : '-')
                  .append(Character.isUpperCase(ch) ? 'U' : '-').append(Character.isLowerCase(ch) ? 'l' : '-')
                  .append(Character.isLetterOrDigit(ch) ? 'A' : '-').append(Character.isWhitespace(ch) ? 'W' : '-')
                  .append(' ').append(Integer.toHexString(Character.toUpperCase(ch))).append(' ').append(Integer.toHexString(Character.toLowerCase(ch)))
                  .append(' ').append(Character.getNumericValue(ch)).append(' ').append(Character.digit(ch, 16)).append('\n');
                if (sb.length() > 4000) { System.out.print(sb); sb.setLength(0); }
            }
        System.out.print(sb);
        String t = "Straße ﬁ ŉ Ά Ωμέγα Жёлтый ґанок ÀÉÎõü";
        System.out.println(t.toUpperCase() + " | " + t.toLowerCase() + " | " + t.toUpperCase().length());
    }
}
