// Disassembliert Code an Adressen, die Ghidras Analyse ausgelassen hat (z.B. Ziele von Sprungtabellen in Funktionen,
// die erst CreateFunctions angelegt hat, oder Code hinter einem Call, den Ghidra für nicht zurückkehrend hielt),
// und nimmt die Befehle, die von dort aus erreichbar sind, in den Rumpf der davorliegenden Funktion auf.
// Argumente: Adressen ("0x46653a") oder Bereiche ("0x454c52-0x454c6e"): ein Bereich wird vorher geleert, für falsch
// ausgerichtete Befehle der Analyse, die das Disassemblieren an der richtigen Grenze blockieren. Ausgabe: eine Zeile "Disassemble: ..." mit Zählern.
//@category re-stta
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import java.util.ArrayDeque;

public class Disassemble extends GhidraScript {
    // Befehle ab a entlang Durchfall und Sprüngen (ohne Calls), solange sie in keiner anderen Funktion liegen
    private AddressSet reach(Address a, Function f) {
        AddressSet set = new AddressSet();
        ArrayDeque<Address> work = new ArrayDeque<>();
        work.add(a);
        while (!work.isEmpty()) {
            Address x = work.pop();
            Instruction in = getInstructionAt(x);
            if (in == null || set.contains(x)) continue;
            Function g = getFunctionContaining(x);
            if (g != null && !g.equals(f)) continue;
            set.add(in.getMinAddress(), in.getMaxAddress());
            if (in.getFallThrough() != null) work.add(in.getFallThrough());
            if (!in.getFlowType().isCall()) for (Address t : in.getFlows()) work.add(t);
        }
        return set;
    }

    @Override
    public void run() throws Exception {
        int done = 0, skipped = 0, grown = 0;
        for (String s : getScriptArgs()) {
            String[] r = s.trim().split("-");
            Address a = toAddr(r[0]);
            if (r.length == 2) clearListing(a, toAddr(r[1]));
            if (getInstructionAt(a) != null) {
                skipped++;
            } else {
                Data d = getDataContaining(a);
                if (d != null && d.isDefined()) clearListing(d.getMinAddress(), d.getMaxAddress());
                new DisassembleCommand(a, null, true).applyTo(currentProgram, monitor);
                done++;
            }
            Function f = getFunctionBefore(a);
            if (f == null) continue;
            AddressSet got = reach(a, f);
            if (!f.getBody().contains(got)) {
                f.setBody(f.getBody().union(got));
                grown++;
            }
        }
        println("Disassemble: neu " + done + ", schon Code " + skipped + ", Funktionsrümpfe erweitert " + grown);
    }
}
