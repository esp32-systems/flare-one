#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      buildfl1.py
#       Purpose :   Build the Flare One assembler, and a program with it.
#       Date :      24th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 buildfl1.py [<source> <output>]
#
#       With nothing, the Hitchhikers demo, as build/hitch.fl1. It needs cmake, a C++ compiler, flex and bison.
#       The assembler is in software/sources, and is built in build/assembler. The listing goes beside the output.
#       It was written for Windows, so scripts/windows has what it wants from that.
#
import glob,os,shutil,subprocess,sys

root = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"..",".."))
sources = os.path.join(root,"software","sources")
work = os.path.join(root,"build","assembler")

def Run(*command,**options):
    return subprocess.run(command,capture_output = True,text = True,errors = "replace",**options)

def Assembler():
    source = work + ".src"                                                      # A copy, with one line that only Microsoft's compiler takes changed
    shutil.rmtree(source,ignore_errors = True)
    shutil.copytree(os.path.join(sources,"FlareOne_Assembler"),source)
    lexer = os.path.join(source,"src","z80.l")
    text = open(lexer,encoding = "latin-1",newline = "").read()
    open(lexer,"w",encoding = "latin-1",newline = "").write(text.replace("#define DEBUG(x) {}","#define DEBUG(...) {}"))
    options = [ "-DCMAKE_BUILD_TYPE=Release","-DCMAKE_POLICY_VERSION_MINIMUM=3.5" ]
    if os.name != "nt": options.append("-DCMAKE_CXX_FLAGS=-w -I" + os.path.join(os.path.dirname(os.path.abspath(__file__)),"windows"))
    for command in ([ "cmake","-S",source,"-B",work ] + options,[ "cmake","--build",work ]):
        result = Run(*command)
        if result.returncode != 0: sys.exit(result.stdout + result.stderr)
    found = [ f for f in glob.glob(os.path.join(work,"*")) if os.path.isfile(f) and os.access(f,os.X_OK) and not f.endswith((".cmake",".txt",".so")) ]
    if len(found) != 1: sys.exit("Which is the assembler ? {0}".format(found))
    return found[0]

if len(sys.argv) == 3: name,output = [ os.path.abspath(a) for a in sys.argv[1:] ]
elif len(sys.argv) == 1:
    name,output = os.path.join(sources,"FlareOne_Hitchhikers_Demo","Sources","All.Z80"),os.path.join(root,"build","hitch.fl1")
else: sys.exit("python3 buildfl1.py [<source> <output>]")
program = Assembler()
if os.path.exists(output): os.remove(output)
result = Run(program,os.path.basename(name),"-o",output,cwd = os.path.dirname(name))
listing = os.path.splitext(output)[0] + ".lst"
open(listing,"w").write(result.stdout + result.stderr)
if result.returncode != 0 or not os.path.exists(output) or os.path.getsize(output) == 0:
    sys.exit("It didn't assemble : see {0}\n{1}".format(listing,(result.stdout + result.stderr)[-1500:]))
print("{0} : {1} bytes".format(output,os.path.getsize(output)))
