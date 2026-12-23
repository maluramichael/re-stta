// Writes all functions as CSV: adresse,bytes,name,quelle,thunk,aufrufer,ruft (base of tools/progress.py).
// Optional second argument: body list, per address range of a function "entry from to" (hex, to inclusive),
// base of src/re/bodies.inc (image without original code, docs/architektur.md). Run by tools/inventory.py.
//@category re
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressRange;
import ghidra.program.model.listing.Function;
import java.io.PrintWriter;

public class ExportFunctionList extends GhidraScript {
    @Override
    public void run() throws Exception {
        String out = getScriptArgs()[0];
        int n = 0;
        try (PrintWriter w = new PrintWriter(out, "UTF-8")) {
            w.println("adresse,bytes,name,quelle,thunk,aufrufer,ruft");
            for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
                if (f.isExternal()) continue;
                // ruft: Einsprungadressen der direkt aufgerufenen Funktionen (ohne Importe), für Blattsuche
                StringBuilder calls = new StringBuilder();
                for (Function c : f.getCalledFunctions(monitor)) {
                    if (c.isExternal()) continue;
                    if (calls.length() > 0) calls.append(' ');
                    calls.append("0x").append(c.getEntryPoint().toString(false));
                }
                w.printf("0x%s,%d,%s,%s,%d,%d,%s%n", f.getEntryPoint().toString(false), f.getBody().getNumAddresses(),
                        f.getName(), f.getSymbol().getSource(), f.isThunk() ? 1 : 0,
                        f.getSymbol().getReferenceCount(), calls);
                n++;
            }
        }
        println("OK ExportFunctionList: " + n + " functions to " + out);
        if (getScriptArgs().length < 2) return;
        String bodies = getScriptArgs()[1];
        int r = 0;
        try (PrintWriter w = new PrintWriter(bodies, "UTF-8")) {
            for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
                if (f.isExternal()) continue;
                for (AddressRange a : f.getBody()) {
                    w.printf("%08x %08x %08x%n", f.getEntryPoint().getOffset(), a.getMinAddress().getOffset(),
                            a.getMaxAddress().getOffset());
                    r++;
                }
            }
        }
        println("OK ExportFunctionList: " + r + " body ranges to " + bodies);
    }
}
