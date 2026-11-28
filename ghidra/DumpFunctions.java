// Gibt für Funktionen Disassembly und Decompilat aus: Werkzeug zum Nachbauen einzelner Funktionen.
// Argumente: <out.txt> <adresse>... (0x-Hex, Adresse irgendwo in der Funktion), "callees:0x..." für
// die Funktion samt ihren direkt aufgerufenen Funktionen, "refs:0x..." für alle Querverweise auf eine Adresse.
// Aufruf über ghidra/dump.py, das analyzeHeadless -process -readOnly auf work/ghidra/re-stta startet.
//@category re-stta
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.Reference;
import java.io.PrintWriter;
import java.util.*;

public class DumpFunctions extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        LinkedHashSet<Function> todo = new LinkedHashSet<>();
        StringBuilder refsOut = new StringBuilder();
        for (int i = 1; i < args.length; i++) {
            if (args[i].startsWith("refs:")) {
                // Querverweise auf eine Adresse (Global oder Funktion): Stelle, Funktion, Art
                Address t = toAddr(args[i].substring(5));
                refsOut.append("==== Referenzen auf ").append(t).append('\n');
                for (Reference r : getReferencesTo(t)) {
                    Function f = getFunctionContaining(r.getFromAddress());
                    refsOut.append("  ").append(r.getFromAddress()).append("  ").append(r.getReferenceType())
                            .append("  ").append(f == null ? "-" : f.getName() + "@0x" + f.getEntryPoint()).append('\n');
                }
                continue;
            }
            boolean withCallees = args[i].startsWith("callees:");
            Address a = toAddr(withCallees ? args[i].substring(8) : args[i]);
            Function f = a == null ? null : getFunctionContaining(a);
            if (f == null && a != null) {
                // Nur über Zeiger erreichte Funktionen (z. B. Nachrichten-Handler) kennt die Analyse oft nicht:
                // hier anlegen, -readOnly speichert das nicht ins Projekt.
                disassemble(a);
                f = createFunction(a, null);
                if (f != null) println("DumpFunctions: Funktion bei " + a + " neu angelegt (nicht gespeichert)");
            }
            if (f == null) { printerr("keine Funktion bei " + args[i]); continue; }
            todo.add(f);
            if (withCallees) todo.addAll(f.getCalledFunctions(monitor));
        }
        DecompInterface dec = new DecompInterface();
        dec.openProgram(currentProgram);
        Listing listing = currentProgram.getListing();
        try (PrintWriter w = new PrintWriter(args[0], "UTF-8")) {
            w.print(refsOut);
            for (Function f : todo) {
                w.println("==== " + f.getName() + " @ 0x" + f.getEntryPoint() + "  " + f.getBody().getNumAddresses()
                        + " Byte  " + f.getCallingConventionName() + "  " + f.getSignature().getPrototypeString());
                Set<String> callers = new TreeSet<>();
                for (Function c : f.getCallingFunctions(monitor)) callers.add(c.getName() + "@0x" + c.getEntryPoint());
                w.println("Aufrufer: " + callers);
                for (Instruction ins : listing.getInstructions(f.getBody(), true)) {
                    StringBuilder sb = new StringBuilder();
                    for (byte b : ins.getBytes()) sb.append(String.format("%02x", b & 0xff));
                    String refs = "";
                    for (Reference r : ins.getReferencesFrom()) {
                        if (r.getReferenceType().isData() || r.getReferenceType().isCall()) {
                            var s = getSymbolAt(r.getToAddress());
                            if (s != null) refs += "  ; " + s.getName();
                        }
                    }
                    w.printf("  %s  %-20s %s%s%n", ins.getAddress(), sb, ins, refs);
                }
                DecompileResults r = dec.decompileFunction(f, 60, monitor);
                w.println("---- Decompilat");
                w.println(r.decompileCompleted() ? r.getDecompiledFunction().getC() : "(fehlgeschlagen: " + r.getErrorMessage() + ")");
            }
        }
        dec.dispose();
        println("DumpFunctions: " + todo.size() + " Funktionen nach " + args[0]);
    }
}
