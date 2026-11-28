// Importiert Symboldateien im Format von symbols/ ("Name 0xADRESSE f|l", wie ImportSymbolsScript.py).
// Argumente: eine oder mehrere Dateien, jeweils optional mit "@QUELLE" (USER_DEFINED, IMPORTED, ANALYSIS),
// Standard USER_DEFINED. Gibt am Ende eine Zeile "ImportSymbols: ..." mit Zählern aus.
// f: vorhandene Funktion umbenennen oder neu anlegen; l: zusätzliches Label anlegen.
// Steht der Name an der Adresse schon, bleibt alles, wie es ist (auch die Quelle).
//@category re-stta
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.List;

public class ImportSymbols extends GhidraScript {
    @Override
    public void run() throws Exception {
        int existing = 0, renamed = 0, createdF = 0, createdL = 0, failed = 0, lines = 0;
        SymbolTable table = currentProgram.getSymbolTable();
        for (String arg : getScriptArgs()) {
            String file = arg;
            SourceType source = SourceType.USER_DEFINED;
            int eq = arg.lastIndexOf('@');
            if (eq > 1) {
                file = arg.substring(0, eq);
                source = SourceType.valueOf(arg.substring(eq + 1));
            }
            List<String> all = Files.readAllLines(Paths.get(file), StandardCharsets.UTF_8);
            for (String line : all) {
                String[] p = line.trim().split("\\s+");
                if (p.length < 2 || p[0].isEmpty()) continue;
                lines++;
                String name = p[0];
                String kind = p.length > 2 ? p[2] : "l";
                Address a = toAddr(p[1]);
                if (a == null || !currentProgram.getMemory().contains(a)) {
                    printerr("Adresse nicht im Programm: " + line);
                    failed++;
                    continue;
                }
                if (hasNameAt(table, name, a)) {
                    existing++;
                    continue;
                }
                if (kind.equals("f")) {
                    Function f = getFunctionAt(a);
                    if (f != null) {
                        f.setName(name, source);
                        renamed++;
                        continue;
                    }
                    f = createFunction(a, name);
                    if (f != null) {
                        f.setName(name, source);
                        createdF++;
                        continue;
                    }
                    printerr("Funktion nicht anlegbar, lege Label an: " + line);
                }
                Symbol s = createLabel(a, name, false, source);
                if (s != null) createdL++; else { printerr("Label nicht anlegbar: " + line); failed++; }
            }
        }
        println("ImportSymbols: " + lines + " Zeilen, vorhanden " + existing + ", umbenannt " + renamed
                + ", Funktionen neu " + createdF + ", Labels neu " + createdL + ", Fehler " + failed);
    }

    private static boolean hasNameAt(SymbolTable table, String name, Address a) {
        for (Symbol s : table.getSymbols(a)) {
            if (s.getName().equals(name)) return true;
        }
        return false;
    }
}
