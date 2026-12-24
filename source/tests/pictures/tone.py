#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      tone.py
#       Purpose :   Make a tone of a known pitch with the DSP, and check it.
#       Date :      24th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 tone.py [<output.fl1>]
#
#       A program for the DSP sends C000 to the DAC, and later 4000, and goes round, in 1000 instructions on the
#       left and 2000 on the right : 5911Hz and 2956Hz. A few lines of Z80 load it by the ports and start it.
#       With a name, the program is only made. Else it is run on the PC's version, and the sound looked at.
#
import array,os,struct,subprocess,sys,tempfile,wave

CLOCK = 11822983 / 2
SEND,LEFT,NOP,RIGHT,JUMP = 0x18,0x09,0x1C,0x1E,0x1D                             # After SEND, one says which side
HIGH,LOW,START = 0x100,0x101,0x102                                              # Where the data is

def Make():
    dsp = [ NOP << 11 ] * 2000
    def At(where,data,side): dsp[where:where + 2] = [ (SEND << 11) | data,side << 11 ]
    for i,data in enumerate((HIGH,LOW,HIGH,LOW)): At(i * 500,data,LEFT)
    At(100,HIGH,RIGHT);At(1100,LOW,RIGHT)
    dsp[1998] = (JUMP << 11) | START                                            # The next is done before it jumps
    data = { HIGH:0xC000,LOW:0x4000,START:0 }
    z80 = bytes([ 0xF3,0xAF,0xD3,0x22,0xD3,0x14 ])                              # DI ; XOR A ; OUT (22),A ; OUT (14),A
    def Port(port,word): return bytes([ 0x3E,word & 0xFF,0xD3,port,0x3E,word >> 8,0xD3,port ])
    z80 += Port(0x15,0) + bytes([ 0x21,0x00,0x90,0x01 ]) + struct.pack("<H",len(dsp) * 2)   # LD HL,9000 ; LD BC,size
    z80 += bytes([ 0x7E,0xD3,0x13,0x23,0x0B,0x78,0xB1,0x20,0xF7 ])              # LD A,(HL) ; OUT (13),A ; INC HL ; DEC BC ; ... JR NZ
    for a,d in data.items(): z80 += Port(0x12,a) + Port(0x10,d)
    z80 += Port(0x15,0) + bytes([ 0x3E,1,0xD3,0x14,0x18,0xFE ])                 # LD A,1 ; OUT (14),A ; JR here
    def Part(address,some): return b"\xC8" + struct.pack("<HHHH",address >> 4,address & 15,0,len(some)) + some
    return b"\xF1\xCA" + struct.pack("<HH",0x4000,0x8000) + Part(0x48000,z80) + Part(0x49000,struct.pack("<2000H",*dsp))

if len(sys.argv) > 1:
    open(sys.argv[1],"wb").write(Make())
    sys.exit(0)
root = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","..",".."))
with tempfile.TemporaryDirectory() as work:
    program,sound = os.path.join(work,"tone.fl1"),os.path.join(work,"tone.wav")
    open(program,"wb").write(Make())
    subprocess.run([ os.path.join(root,"build","flare"),"-headless","-storage",work,"-speed","0","-frames","250","-load",program,"-sound",sound ],
                   check = True,capture_output = True,timeout = 100)
    w = wave.open(sound)
    rate,samples = w.getframerate(),array.array("h",w.readframes(w.getnframes()))
wrong = 0
for side,name,period in ((0,"left",1000),(1,"right",2000)):
    s = samples[side::2][rate:rate * 4]                                         # 3 seconds
    ups = sum(1 for a,b in zip(s,s[1:]) if a < 0 <= b)
    is_,should = ups / 3,CLOCK / period
    ok = abs(is_ - should) < should * 0.002 and max(s) > 15000 and min(s) < -15000
    if not ok: wrong += 1
    print("Tone : {0} is {1:.0f}Hz, should be {2:.0f}Hz, {3} to {4}{5}".format(name,is_,should,min(s),max(s),"" if ok else " : WRONG"))
sys.exit(1 if wrong else 0)
