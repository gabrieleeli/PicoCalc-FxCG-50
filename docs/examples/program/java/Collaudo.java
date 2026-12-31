// Collaudo sulla PicoCalc (v1.36.0): una somma e un testo lunghi, com'e' normale in un programma.
// Fino alla v1.35.0 compilarli chiedeva piu' pila di quella che c'e' sulla scheda.
public class Collaudo {
    public static void main(String[] args) {
        int s = 1 + 2 + 3 + 4 + 5 + 6 + 7 + 8 + 9 + 10 + 11 + 12 + 13 + 14 + 15 + 16 + 17 + 18 + 19 + 20;
        int a = 3, b = 4;
        double c = Math.sqrt(a * a + b * b);
        String t = "somma " + s + ", cateti " + a + " e " + b + ", ipotenusa " + c + ", area " + (a * b / 2) + ", perimetro " + (a + b + c) + ".";
        System.out.println(t);
        System.out.println("Collaudo riuscito");
    }
}
