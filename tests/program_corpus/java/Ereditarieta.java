// Ereditarieta': costruttori in catena, override e overload, campi nascosti, static, super, protected, final
public class Ereditarieta {
    static class Animale {
        protected String nome;
        String verso = "...";
        static int contati = 0;
        Animale(String nome) { this.nome = nome; contati++; System.out.println("Animale(" + nome + ")"); presentati(); }
        void presentati() { System.out.println("sono " + nome); }
        String parla() { return nome + " fa " + verso(); }
        String verso() { return verso; }
        static String categoria() { return "animale"; }
        void mangia(Object cibo) { System.out.println(nome + " mangia un oggetto"); }
        void mangia(String cibo) { System.out.println(nome + " mangia " + cibo); }
        final String id() { return getClass().getSimpleName() + ":" + nome; }
    }
    static class Cane extends Animale {
        String verso = "bau";
        private int zampe = 4;
        Cane(String nome) { super(nome); System.out.println("Cane(" + nome + ") zampe " + zampe); }
        @Override void presentati() { System.out.println("cane " + nome + " con " + zampe + " zampe"); }
        @Override String verso() { return verso; }
        static String categoria() { return "cane"; }
        @Override void mangia(String cibo) { System.out.print("(cane) "); super.mangia(cibo); }
    }
    static class Cucciolo extends Cane {
        Cucciolo(String nome) { super(nome + " jr"); }
        @Override String verso() { return "uiii e " + super.verso(); }
        @Override String parla() { return super.parla().toUpperCase(); }
    }
    public static void main(String[] args) {
        Animale a = new Animale("gatto");
        Animale c = new Cane("Fido");
        Cane cc = new Cucciolo("Rex");
        System.out.println(a.parla() + " | " + c.parla() + " | " + cc.parla());
        System.out.println(c.verso + " " + ((Cane) c).verso + " " + cc.verso + " " + ((Animale) cc).verso);
        System.out.println(Animale.categoria() + " " + Cane.categoria() + " " + Animale.contati);
        Object cibo = "osso";
        c.mangia("crocchette");
        c.mangia(cibo);
        c.mangia((String) cibo);
        a.mangia(42);
        System.out.println(a.id() + " " + c.id() + " " + cc.id());
        Animale[] zoo = {a, c, cc};
        int cani = 0;
        for (Animale z : zoo) if (z instanceof Cane) cani++;
        System.out.println(cani + " cani; " + (zoo[2] instanceof Cucciolo) + " " + (zoo[1] instanceof Cucciolo) + " " + zoo[2].getClass().getName());
    }
}
