# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      getroms.py
#       Purpose :   The Flare One's two ROMs, checked, and joined into one file.
#       Date :      24th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 getroms.py <directory> <output>
#
import hashlib,os,sys

ROMS = [("FL1_ROM0_0000.rom","6f608c67554973ebd590ff5b01d0dd2bfdac3c3d"),("FL1_ROM1_CC00.rom","95927dec8608843504de414cbeee50148bfafee0")]

data = b""
for name,sha1 in ROMS:
    try:
        rom = open(os.path.join(sys.argv[1],name),"rb").read()
    except OSError as e:
        sys.exit("There is no ROM : {0}".format(e))
    if hashlib.sha1(rom).hexdigest() != sha1:
        sys.exit("{0} isn't the ROM that is wanted".format(name))
    data += rom
os.makedirs(os.path.dirname(os.path.abspath(sys.argv[2])),exist_ok = True)
open(sys.argv[2],"wb").write(data)
