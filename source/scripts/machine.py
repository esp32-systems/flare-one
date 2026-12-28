#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      machine.py
#       Purpose :   What belongs to the Flare One in control.py.
#       Date :      27th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       control.py is the same in every emulator. The settings, and what they do, are at its start.
#
# *******************************************************************************************
# *******************************************************************************************

import struct
from control import *

NAME = "the Flare One"
GREETING = "FLARECONTROL"
ROMS = "flare-one"
HAS = "sound network profile regs type joy mouse"
FRAME_RATE = 11822983 / (312 * 757)   # 50.06 frames a second
REGISTERS = ["AF","BC","DE","HL","IX","IY","SP","PC","AF'","BC'","DE'","HL'","I","R","IM","EI","HALT","INT","B0","B1","B2","B3"]
FLAGS = ("AF","SZ5H3PNC")
JOYSTICK = { "up":1,"down":2,"left":4,"right":8,"fire":16 }
PLAYERS = {}
DRIVES = { "a":"0","b":"1" }
TYPING = (4,0)
MEMORIES = { "real":("MEM","MPOKE","the 1M, whatever is paged") }

ALIASES.update({ "mem":"peek real","mpoke":"poke real" }) # Old words for them

CHIPS = ["Line","Screen","Blitter running","Its commands","Its writes","DSP running","Its PC","Its instructions","DAC values","DMAs","Sound breaks"]
#
#       An .FL1 program : F1, then C8 segment offset unknown size data, and CA segment offset to start it.
#
def ProgramParts(data):                                                         # [(address,data),...],start
    parts,start,p = [],None,0
    def Word(at): return data[at] | (data[at + 1] << 8)
    while p < len(data):
        kind,p = data[p],p + 1
        if kind == 0xC8:
            size = Word(p + 6)
            parts.append((Word(p) * 16 + Word(p + 2),data[p + 8:p + 8 + size]))
            p += 8 + size
        elif kind == 0xCA: start,p = Word(p + 2),p + 4
        elif kind != 0xF1: raise ControlError("It isn't an .FL1 program")
    if start is None: raise ControlError("It doesn't say where it starts")
    return parts,start

def LoadProgram(link,data):
    parts,start = ProgramParts(data)
    link.Command("PAUSE")
    link.Command("START","{0:X}".format(start))
    for address,some in parts: WriteMemory(link,address,some,"MPOKE")
    link.Command("RESUME")
    print("{0} parts, {1} bytes, started at {2:04X}".format(len(parts),sum(len(s) for a,s in parts),start))

@Command("chips","what the video, blitter and DSP are doing","memory")
def ChipsCommand(link,storage,words,args):
    for name,value in zip(CHIPS,link.Command("CHIPS").split()):
        print("{0:<16} : {1}".format(name,value if name == "Its PC" else int(value,16)))

@Command("port <port> [value]","read a port, or write it","memory",words = (1,2))
def PortCommand(link,storage,words,args):
    print(link.Command("PORT",*[ "{0:X}".format(Number(w)) for w in words ]))

@Command("dsp <p | d> [address] [count]","","memory",words = (1,3))
def DspCommand(link,storage,words,args):
    address,count = Number(words[1]) if len(words) > 1 else 0,Number(words[2]) if len(words) > 2 else 0x40
    values = []
    while len(values) < count:
        n = min(1024,count - len(values))
        some = bytes.fromhex(link.Command("DSP",words[0],"{0:X}".format(address + len(values)),"{0:X}".format(n)))
        values += struct.unpack("<{0}H".format(n),some)
    for i in range(0,count,8):
        print("{0:03X}  {1}".format(address + i," ".join("{0:04X}".format(v) for v in values[i:i + 8])))

@Command("load <local>","run an .FL1 program from the PC",words = (1,1))
def LoadCommand(link,storage,words,args):
    LoadProgram(link,open(words[0],"rb").read())
