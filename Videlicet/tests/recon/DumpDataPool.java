// Development evidence tool; never linked to the native runtime.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.program.model.listing.Function;
import java.io.PrintWriter;
public class DumpDataPool extends GhidraScript {
    public void run() throws Exception {
        String[] args=getScriptArgs();
        DecompInterface decompiler=new DecompInterface();
        decompiler.openProgram(currentProgram);
        try(PrintWriter out=new PrintWriter(args[0],"UTF-8")) {
            for(int i=1;i<args.length;i++) {
                Function f=getFunctionAt(toAddr(args[i]));
                if(f==null) throw new IllegalArgumentException("No function at "+args[i]);
                out.println("// "+f.getName(true)+" @ "+f.getEntryPoint());
                var result=decompiler.decompileFunction(f,60,monitor);
                if(!result.decompileCompleted()) throw new IllegalStateException(result.getErrorMessage());
                out.println(result.getDecompiledFunction().getC());
            }
        } finally {decompiler.dispose();}
    }
}
