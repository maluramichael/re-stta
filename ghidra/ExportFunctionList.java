// Schreibt alle Funktionen als CSV: adresse,bytes,name,quelle,thunk,aufrufer,ruft
// Grundlage der Fortschrittsmessung (tools/progress.py). Aufruf über ghidra/inventory.py.
//@category re-stta
import ghidra.app.script.GhidraScript;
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
        println("ExportFunctionList: " + n + " Funktionen nach " + out);
    }
}
