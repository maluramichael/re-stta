// Legt Funktionen an Adressen an, die Ghidras Analyse nicht findet (nur per Direktwert erreichbar, z.B. Rückrufe).
// Argumente: eine oder mehrere Dateien mit je einer Adresse pro Zeile ("0x401a90"), siehe
// symbols/<stand>-<modul>-entries.txt. Name bleibt der Ghidra-Standardname (FUN_...), damit kein unbelegter Name
// entsteht. Gibt am Ende eine Zeile "CreateFunctions: ..." mit Zählern aus.
//@category re-stta
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;

public class CreateFunctions extends GhidraScript {
    @Override
    public void run() throws Exception {
        int lines = 0, existing = 0, created = 0, failed = 0;
        for (String file : getScriptArgs()) {
            for (String line : Files.readAllLines(Paths.get(file), StandardCharsets.UTF_8)) {
                String s = line.trim();
                if (s.isEmpty()) continue;
                lines++;
                Address a = toAddr(s);
                if (a == null || !currentProgram.getMemory().contains(a)) {
                    printerr("Adresse nicht im Programm: " + s);
                    failed++;
                    continue;
                }
                if (getFunctionAt(a) != null) {
                    existing++;
                    continue;
                }
                // Die Analyse legt an manchen dieser Adressen Daten an (z.B. 0x465cd0 als Zeiger): erst wegräumen
                Data d = getDataContaining(a);
                if (d != null && d.isDefined()) clearListing(d.getMinAddress(), d.getMaxAddress());
                if (getInstructionAt(a) == null) new DisassembleCommand(a, null, true).applyTo(currentProgram, monitor);
                Function f = createFunction(a, null);
                if (f == null) {
                    printerr("Funktion nicht angelegt: " + s);
                    failed++;
                } else {
                    created++;
                }
            }
        }
        println("CreateFunctions: " + lines + " Zeilen, vorhanden " + existing + ", neu " + created + ", Fehler " + failed);
    }
}
