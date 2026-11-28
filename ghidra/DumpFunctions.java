// Gibt für Funktionen Disassembly und Decompilat aus: Werkzeug zum Nachbauen einzelner Funktionen.
// Argumente: <out.txt> <adresse>... (0x-Hex, Adresse irgendwo in der Funktion), oder "callees=0x..." für
// die Funktion samt ihren direkt aufgerufenen Funktionen.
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
        for (int i = 1; i < args.length; i++) {
            boolean withCallees = args[i].startsWith("callees=");
            Address a = toAddr(withCallees ? args[i].substring(8) : args[i]);
            Function f = a == null ? null : getFunctionContaining(a);
            if (f == null) { printerr("keine Funktion bei " + args[i]); continue; }
            todo.add(f);
            if (withCallees) todo.addAll(f.getCalledFunctions(monitor));
        }
        DecompInterface dec = new DecompInterface();
        dec.openProgram(currentProgram);
        Listing listing = currentProgram.getListing();
        try (PrintWriter w = new PrintWriter(args[0], "UTF-8")) {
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
