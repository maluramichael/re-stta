// Schreibt alle nicht automatisch vergebenen Funktions- und Label-Namen eines Programms.
// Zeilenformat (Tab-getrennt): Name, Adresse (0x...), f|l, Quelle (USER_DEFINED|IMPORTED|ANALYSIS), Namensraum,
// Speicherblock (mit "!" davor, wenn der Block nicht zum geladenen Abbild gehört, z.B. der künstliche TEB)
// Ghidra-Standardnamen (SourceType.DEFAULT: FUN_, DAT_, LAB_, s_..., thunk_FUN_ ...) und externe Symbole fehlen.
// Gefiltert und ins Format von symbols/ gebracht wird im Treiber ghidra/export_symbols.py.
// Aufruf: analyzeHeadless <projdir> <projekt> -process -readOnly -noanalysis -scriptPath ghidra -postScript ExportSymbols.java <out.tsv>
//@category re-stta
import ghidra.app.script.GhidraScript;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.*;
import java.io.PrintWriter;

public class ExportSymbols extends GhidraScript {
    @Override
    public void run() throws Exception {
        String out = getScriptArgs()[0];
        SymbolTable table = currentProgram.getSymbolTable();
        int n = 0;
        try (PrintWriter w = new PrintWriter(out, "UTF-8")) {
            w.println("# " + currentProgram.getName() + "\t" + currentProgram.getImageBase()
                    + "\t" + currentProgram.getExecutableSHA256());
            for (Symbol s : table.getAllSymbols(false)) {
                if (monitor.isCancelled()) break;
                if (s.isExternal() || s.getSource() == SourceType.DEFAULT) continue;
                SymbolType t = s.getSymbolType();
                String kind;
                if (t == SymbolType.FUNCTION) kind = "f";
                else if (t == SymbolType.LABEL) kind = "l";
                else continue;
                if (!s.getAddress().isMemoryAddress()) continue;
                MemoryBlock b = currentProgram.getMemory().getBlock(s.getAddress());
                String block = b == null ? "-" : (b.isLoaded() ? b.getName() : "!" + b.getName());
                w.println(s.getName() + "\t0x" + s.getAddress().toString(false) + "\t" + kind
                        + "\t" + s.getSource() + "\t" + s.getParentNamespace().getName(true) + "\t" + block);
                n++;
            }
        }
        println("ExportSymbols: " + n + " Symbole nach " + out);
    }
}
