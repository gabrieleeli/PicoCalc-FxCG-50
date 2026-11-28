import java.io.*;
import java.nio.file.*;
import java.util.*;

// File di testo: PrintWriter, FileWriter (append), BufferedReader, Files, try-with-resources
public class FileTesto {
    public static void main(String[] args) throws IOException {
        try (PrintWriter out = new PrintWriter(new FileWriter("voti.txt"))) {
            out.println("Anna;8");
            out.println("Bruno;6");
            out.printf("%s;%d%n", "Carla", 9);
        }
        try (FileWriter fw = new FileWriter("voti.txt", true)) {
            fw.write("Dario;7\n");
        }
        Map<String, Integer> voti = new LinkedHashMap<>();
        try (BufferedReader in = new BufferedReader(new FileReader("voti.txt"))) {
            String riga;
            while ((riga = in.readLine()) != null) {
                String[] p = riga.split(";");
                voti.put(p[0], Integer.parseInt(p[1]));
            }
        }
        System.out.println(voti);
        List<String> righe = Files.readAllLines(Paths.get("voti.txt"));
        System.out.println(righe.size() + " " + righe.get(3));
        Files.write(Paths.get("copia.txt"), List.of("prima", "seconda"));
        String tutto = Files.readString(Path.of("copia.txt"));
        System.out.print(tutto);
        System.out.println(Files.exists(Paths.get("copia.txt")) + " " + Files.exists(Paths.get("assente.txt")) + " " + new File("voti.txt").exists() + " " + new File("voti.txt").length());
        try (BufferedReader in = new BufferedReader(new FileReader("assente.txt"))) {
            System.out.println(in.readLine());
        } catch (FileNotFoundException e) {
            System.out.println("FileNotFoundException");
        }
        try (BufferedWriter bw = new BufferedWriter(new FileWriter("numeri.txt"))) {
            for (int i = 1; i <= 5; i++) { bw.write(String.valueOf(i * i)); bw.newLine(); }
        }
        int somma = 0;
        try (Scanner sc = new Scanner(new File("numeri.txt"))) {
            while (sc.hasNextInt()) somma += sc.nextInt();
        }
        System.out.println("somma dei quadrati " + somma);
        System.out.println(new File("numeri.txt").delete() + " " + new File("numeri.txt").exists());
    }
}
