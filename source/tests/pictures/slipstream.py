#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      slipstream.py
#       Purpose :   Compare a picture with one of Slipstream's window.
#       Date :      24th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 slipstream.py <ours> <Slipstream's> [<x> <y> <width> <height>]
#
#       Ours is from -screenshot, or control.py shot, and Slipstream's is a picture of its window. The part is in hi-res
#       pixels across and lines, and should be one that doesn't move. Slipstream has a pixel for each hi-res pixel,
#       and two for each line. Where its picture is in the window is found, by trying. It needs Pillow.
#
import sys
from PIL import Image

WIDTH,HEIGHT = 512,256

def Ours(name):
    image = Image.open(name).convert("RGB")
    return [ [ image.getpixel((128 + x * 2,y * 720 // 256)) for x in range(WIDTH) ] for y in range(HEIGHT) ]

def Same(a,b): return max(abs(p - q) for p,q in zip(a,b)) <= 24                 # (It has 4 bits of each colour, and rounds down.)
def Lit(c): return max(c) > 40

if len(sys.argv) not in (3,7): sys.exit("python3 slipstream.py <ours> <Slipstream's> [<x> <y> <width> <height>]")
ours,window = Ours(sys.argv[1]),Image.open(sys.argv[2]).convert("RGB")
left,top,width,height = [ int(a) for a in sys.argv[3:] ] if len(sys.argv) == 7 else (0,0,WIDTH,HEIGHT)
pixels = window.load()
points = [ (x,y) for y in range(top,top + height) for x in range(left,left + width) ]
some = [ p for p in points if Lit(ours[p[1]][p[0]]) ][::97]
best = max((sum(Same(pixels[ox + x,oy + y * 2],ours[y][x]) for x,y in some),ox,oy)
           for oy in range(0,max(1,window.height - HEIGHT * 2 + 1)) for ox in range(0,max(1,window.width - WIDTH + 1)))
_,ox,oy = best
shape = colour = 0
different = {}
for x,y in points:
    a,b = ours[y][x],pixels[ox + x,oy + y * 2]
    if Lit(a) == Lit(b): shape += 1
    if Same(a,b): colour += 1
    else: different[(a,b)] = different.get((a,b),0) + 1
print("Its picture is at {0},{1} in the window. {2} pixels compared".format(ox,oy,len(points)))
print("  {0:.2f}% are lit, or not, in both".format(shape * 100 / len(points)))
print("  {0:.2f}% are the same colour".format(colour * 100 / len(points)))
for (a,b),n in sorted(different.items(),key = lambda d: -d[1])[:6]: print("  {0} of ours {1} are {2}".format(n,a,b))
