// Schreibt alle Funktionen als CSV: adresse,bytes,name,quelle,thunk,aufrufer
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
            w.println("adresse,bytes,name,quelle,thunk,aufrufer");
            for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
                if (f.isExternal()) continue;
                w.printf("0x%s,%d,%s,%s,%d,%d%n", f.getEntryPoint().toString(false), f.getBody().getNumAddresses(),
                        f.getName(), f.getSymbol().getSource(), f.isThunk() ? 1 : 0,
                        f.getSymbol().getReferenceCount());
                n++;
            }
        }
        println("ExportFunctionList: " + n + " Funktionen nach " + out);
    }
}
