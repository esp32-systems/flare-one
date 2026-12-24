#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      twins.py
#       Purpose :   Check that the board and the PC's version do exactly the same.
#       Date :      24th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 twins.py <program.fl1> [<frames>]
#
#       The board must be running the emulator, and the PC's version too, with -control. An .FL1 program is run
#       from the same start on both, for the same number of frames (3000), at once. Then the memory, the DSP's
#       data, the Z80, the chips and the picture should be the same.
#
import hashlib,sys,threading
import control

def Do(port,program,frames,results):
    link = control.Link(port)
    try:
        link.Command("PAUSE")
        parts,start = control.ProgramParts(program)
        for page in (8,12,16,36): link.Command("FILL","{0:X}".format(page << 14),"10000")
        link.Command("START","{0:X}".format(start))
        for address,data in parts: control.WriteMemory(link,address,data,"MPOKE")
        speed = link.Command("SPEED")
        link.Command("SPEED","0")
        link.Command("RUN","{0:X}".format(frames))
        control.WaitFrames(link,600)
        link.Command("SPEED",speed)
        results["Z80"] = link.Command("REGS")
        results["Chips"] = link.Command("CHIPS").split()[1:]
        memory = b"".join(control.ReadMemory(link,page << 14,0x4000,"MEM") for page in list(range(8,20)) + [ 36,37,38,39 ])
        results["Memory"] = hashlib.sha1(memory).hexdigest()
        results["DSP"] = "".join(link.Command("DSP","D","{0:X}".format(a),"400") for a in (0,0x400))
        results["Picture"] = hashlib.sha1(b"".join(control.Rows(link))).hexdigest()
    finally:
        try: link.Command("RESUME")
        finally: link.Close()

if len(sys.argv) not in (2,3): sys.exit("python3 twins.py <program.fl1> [<frames>]")
program,frames = open(sys.argv[1],"rb").read(),int(sys.argv[2]) if len(sys.argv) > 2 else 3000
both = [ {},{} ]
threads = [ threading.Thread(target = Do,args = (port,program,frames,both[i])) for i,port in enumerate((control.DEFAULT_PORT,control.RUNTIME_PORT)) ]
for t in threads: t.start()
for t in threads: t.join()
wrong = 0
for name in ("Z80","Chips","Memory","DSP","Picture"):
    a,b = both[0].get(name),both[1].get(name)
    same = a is not None and a == b
    if not same: wrong += 1
    print("{0:<8} : {1}".format(name,"the same" if same else "DIFFERENT" + ("" if name == "DSP" else "\n  board {0}\n  PC    {1}".format(a,b))))
sys.exit(1 if wrong else 0)
