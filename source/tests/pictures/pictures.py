#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      pictures.py
#       Purpose :   Run programs on the PC's version, and check that the picture and sound haven't changed.
#       Date :      24th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 pictures.py [-keep]     Check, or keep what they are now as right, in pictures.txt
#
#       It needs build/flare, and build/hitch.fl1 (scripts/buildfl1.py). They are run at once. The pictures
#       go in build/pictures, to be looked at before they are kept : this only says if something changed.
#
import concurrent.futures,hashlib,os,shutil,subprocess,sys

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.abspath(os.path.join(here,"..","..",".."))
output = os.path.join(root,"build","pictures")
START = "\\n\\w\\w\\w\\w\\w"                                                    # A key, then CP/M takes a few seconds
DEMO = [ "-load",os.path.join(root,"build","hitch.fl1") ]

RUNS = [ ("welcome",60,[]),
         ("cpm",800,[ "-type",START + "dir\\n" ]),
         ("stat",800,[ "-type",START + "stat\\n" ]),
         ("paint",1000,[ "-type",START + "paint\\n" ]),
         ("paldemo",1000,[ "-type",START + "paldemo\\n" ]),
         ("palrot",1000,[ "-type",START + "palrot\\n" ]),
         ("demo",1000,[ "-type",START + "demo\\n" ]),
         ("hitch1",100,DEMO),("hitch2",1500,DEMO),("hitch3",3000,DEMO),("hitch4",9000,DEMO),("hitch5",12500,DEMO),
         ("hitch6",18500,DEMO),("hitch7",24500,DEMO) ]

def Do(run):
    name,frames,options = run
    storage,picture,sound = [ os.path.join(output,name + end) for end in ("",".ppm",".wav") ]
    os.makedirs(storage,exist_ok = True)
    shutil.copy(os.path.join(root,"software","flareone","disks","SYSTEM.DSK"),os.path.join(storage,"system.dsk"))
    subprocess.run([ os.path.join(root,"build","flare"),"-headless","-storage",storage,"-speed","0","-frames",str(frames),
                     "-screenshot",picture,"-sound",sound ] + options,check = True,capture_output = True,timeout = 300)
    result = "{0} {1} {2}".format(name,*[ hashlib.sha1(open(f,"rb").read()).hexdigest() for f in (picture,sound) ])
    shutil.rmtree(storage)
    os.remove(sound)
    return result

with concurrent.futures.ThreadPoolExecutor(max(1,(os.cpu_count() or 2) // 2)) as pool: results = list(pool.map(Do,RUNS))
kept = os.path.join(here,"pictures.txt")
if "-keep" in sys.argv:
    open(kept,"w").write("\n".join(results) + "\n")
    print("{0} kept".format(len(results)))
    sys.exit(0)
right = dict(line.split(" ",1) for line in open(kept).read().splitlines())
wrong = 0
for result in results:
    name,sums = result.split(" ",1)
    if right.get(name) == sums: continue
    wrong += 1
    was,now = right.get(name,"- -").split(),sums.split()
    print("{0} : {1} changed".format(name," and ".join(w for w,a,b in zip(("the picture","the sound"),was,now) if a != b)))
print("Pictures : {0} programs, {1} changed".format(len(results),wrong))
sys.exit(1 if wrong else 0)
