// v1.21.0: casi limite di String.format confrontati con il JDK 21 (controlli dei flag, larghezze e
// indici fuori dall'int, conversioni maiuscole, punti di codice di %c, arrotondamenti HALF_UP)
public class FormatoLimiti {
    static void t(String f, Object... a) {
        try { System.out.println(f + " -> [" + String.format(f, a) + "]"); }
        catch (Exception e) { System.out.println(f + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage()); }
    }
    public static void main(String[] args) {
        t("%5.d", 1); t("%-.d", 1); t("%.", 1); t("%5", 1); t("%-", 1); t("%$d", 1); t("%1$", 1);
        t("%05d", 42); t("%00d", 1); t("%--5d", 1); t("%-05d", 1); t("%+ d", 1); t("%0d", 1); t("%0s", "a");
        t("%#d", 1); t("%,x", 255); t("%,o", 8); t("%#x", 255); t("%(x", 255); t("%+x", 255); t("% o", 8);
        t("%,e", 1.5); t("%#g", 1.5); t("%#e", 1.5); t("%#f", 1.0); t("%#.0f", 1.0); t("%+s", "a"); t("%,s", "a");
        t("% b", true); t("%#b", true); t("%#h", "a"); t("%#s", "a"); t("%(s", "a"); t("%0b", true);
        t("%-c", 'a'); t("%#c", 'a'); t("%+c", 'a'); t("%-3c|", 'a'); t("%3c|", 'a');
        t("%5n", 1); t("%-n"); t("%.2n"); t("%-%"); t("%-5%|"); t("%+%"); t("%5%|"); t("%.2%");
        t("%D", 1); t("%F", 1.0); t("%O", 8); t("%Z", 1); t("%Bx", true); t("%S", "abc"); t("%X", 255); t("%E", 1.5); t("%G", 1.5);
        t("%1$s %1$s %s %<s %2$s", "a", "b"); t("%<s", "a"); t("%s %<<s", "a"); t("%2$<s", "a", "b");
        t("%-3$s", "a"); t("%3$-5s|", "a", "b", "c");
        t("%d", 1.5); t("%f", 1); t("%c", "x"); t("%c", 65); t("%c", 0x1F600); t("%c", -1); t("%c", 0x110000);
        t("%b", (Object) null); t("%d", (Object) null); t("%5.1s|", "abc"); t("%.0s|", "abc");
        t("%x", -1); t("%x", -1L); t("%o", (byte) -1); t("%x", (short) -1); t("%d", 'a');
        t("%s %s", "a"); t("%s", "a", "b");
        t("%h", "hi"); t("%H", "hi"); t("%h", 17); t("%h", (Object) null);
        t("%e", 0.0); t("%g", 0.0); t("%g", 1e-5); t("%g", 123456.0); t("%g", 1234567.0); t("%.3g", 0.0001234);
        t("%(d", -5); t("%(,.2f", -1234.5); t("%+,d", 1234567); t("% d", 5); t("%010.2f", -3.14159); t("%-10.2f|", 3.14159);
        t("%e", Double.NaN); t("%010f", Double.NEGATIVE_INFINITY); t("%+f", Double.POSITIVE_INFINITY); t("%(f", Double.NEGATIVE_INFINITY);
        t("%08.3e", -1.5e-10); t("%.0e", 9.5); t("%.0f", 0.5); t("%.0f", 1.5); t("%.0f", 2.5); t("%.1f", 0.05); t("%.2f", 1.005);
        altri();
        esadecimali();
        nulli();
        printf();
    }
    // indici con gli zeri, # con lo zero, %e con la larghezza, controlli prima della stampa, %c fuori dal BMP
    static void altri() {
        t("%5D", 1); t("%-5Z", 1); t("%01$d", 7); t("%001$d", 7); t("%0005d", 7); t("%#010x", 255); t("%#X", 255); t("%#o", 8); t("%#08o", 8);
        t("%#.0e", 2.0); t("%012.3e", -1.5e-10); t("%-+8.2f|", 3.14159); t("%(8.2f|", -3.14159); t("%(08.2f|", -3.14159);
        t("%d %-s", "x"); t("%s %5.2d", "a", 1); t("%.2f %q", 1.0); t("%s %", "a");
        t("%tY", 1); t("%t", 1); t("%5t", 1); t("%a", 1.0); t("%A", 1.0); t("%-#5.2a", 1.0);
        t("%c", (byte) 65); t("%c", (short) 0x263A); t("%-4C|", 'x'); t("%C", "x"); t("%10.4S|", "abcdefg");
        t("%,d", -1234567L); t("%,10d|", 1234); t("%0,10d|", 1234); t("%,.3f", 1234567.891); t("%,g", 12345.678); t("%,.2e", 1.0);
        t("%x", (byte) 10); t("%o", -8); t("%X", -255L); t("%5x|", 255);
        t("%s", (Object) new int[0] == null ? "x" : "y"); t("%b", "false"); t("%B", (Object) null); t("%.1b", true); t("%5.2h|", "hello");
        t("%2$s %s %s", "a", "b"); t("%s %1$s %s", "a", "b");
        t("%%%n%n"); t("%-10%|"); t("%e", -0.0); t("%f", -0.0); t("%g", -0.0); t("%.0g", 123.0); t("%g", 99999.95); t("%g", 0.0001); t("%g", 0.00009999);
    }
    // float come double, %a (cifre esadecimali arrotondate al pari, subnormali), controlli di %t
    static void esadecimali() {
        t("%.10f", 0.1f); t("%.12e", 0.1f); t("%g", 0.1f); t("%.15g", 1.1f); t("%f", 1e10f); t("%.3f", 2.5f);
        t("%a", 1.0); t("%a", -0.0); t("%a", 0.1); t("%.2a", 0.1); t("%.0a", 1.5); t("%.1a", 1.96875); t("%.1a", 1.03125); t("%.1a", 1.09375);
        t("%a", Double.MIN_VALUE); t("%.3a", Double.MIN_VALUE); t("%a", Double.MAX_VALUE); t("%.1a", Double.MAX_VALUE); t("%a", 1e-310); t("%.2a", 1e-310);
        t("%010.4a", 1.0); t("%+a", 2.0); t("%A", 255.5); t("%a", 1.0f); t("%a", Double.NaN); t("%a", Double.NEGATIVE_INFINITY); t("%08a", -1.5); t("%-12a|", 3.0);
        t("%.13a", 0.1); t("%.14a", 0.1); t("% a", 1.0); t("%(a", -1.0);
        t("%tY", 1); t("%tY", (Object) null); t("%tq", 1L); t("%.2tY", 1L); t("%#tY", 1L); t("%-tY", 1L); t("%TY", "x"); t("%5tH|", (Object) null);
    }
    // null: "null" come testo, con la precisione e le maiuscole
    static void nulli() {
        Object n = null;
        t("%.2f", n); t("%.1e", n); t("%.3g", n); t("%E", n); t("%.2a", n); t("%6.2f|", n); t("%X", n); t("%C", n); t("%.1s", n); t("%.2h", n); t("%.3b", n);
        t("%-8.1f|", n); t("%08.2f|", n); t("%,d", n); t("%(.1f", n);
    }
    static void printf() {
        System.out.printf("%s=%d%n", new Object[] {"x", 4});
        System.out.printf("%5.1f|%-6b|%n", 2.25, true);
        System.out.println("%s-%s".formatted("a", "b"));
    }
}
