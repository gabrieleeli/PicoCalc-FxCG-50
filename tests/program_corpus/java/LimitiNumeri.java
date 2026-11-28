// Conversioni dei testi in numeri ai limiti: parseInt/parseLong con il segno e la base,
// Short/Byte fuori intervallo ("Value out of range"), Scanner con i valori fuori da int e long
import java.util.*;
public class LimitiNumeri {
    static void t(String what, java.util.function.Supplier<Object> s) {
        try { System.out.println(what + " = " + s.get()); } catch (RuntimeException e) { System.out.println(what + " -> " + e); }
    }
    public static void main(String[] a) {
        t("int min", () -> Integer.parseInt("-2147483648"));
        t("int max+1", () -> Integer.parseInt("2147483648"));
        t("int -max-2", () -> Integer.parseInt("-2147483649"));
        t("long min", () -> Long.parseLong("-9223372036854775808"));
        t("long max", () -> Long.parseLong("9223372036854775807"));
        t("long max+1", () -> Long.parseLong("9223372036854775808"));
        t("long huge", () -> Long.parseLong("123456789012345678901234567890"));
        t("hex", () -> Integer.parseInt("7fffffff", 16));
        t("-hex", () -> Integer.parseInt("-80000000", 16));
        t("hex+1", () -> Integer.parseInt("80000000", 16));
        t("bin", () -> Long.parseLong("-1000000000000000000000000000000000000000000000000000000000000000", 2));
        t("short", () -> Short.parseShort("-32768"));
        t("short+1", () -> Short.parseShort("32768"));
        t("byte", () -> Byte.parseByte("-129"));
        t("zero", () -> Integer.parseInt("-0"));
        t("plus", () -> Integer.parseInt("+42"));
        t("valueOf", () -> Integer.valueOf("-128"));
        Scanner sc = new Scanner("2147483647 2147483648 -9223372036854775808 9223372036854775808 12");
        System.out.println(sc.nextInt());
        try { sc.nextInt(); } catch (InputMismatchException e) { System.out.println("IME " + e.getMessage()); }
        System.out.println(sc.nextLong());
        System.out.println(sc.nextLong());
        System.out.println(sc.hasNextLong() + " " + sc.next());
    }
}
