# Installing the Flare One emulator

The emulator runs on the Olimex ESP32-P4-PC board, or on a Windows PC. Either way you need two things: the emulator itself, and the Flare One's ROM files. They are not included. `roms.md` lists them, and says where they may be found.

## Installing it on the board

The download for the board contains a file called `flare-board.bin`. You copy this to the board over USB with a program called esptool. There are three ways to do this. If you aren't sure, use the first.

### Using the ready-made esptool

1. Go to https://github.com/espressif/esptool/releases and download the file for your computer. Its name includes `windows`, `linux` or `macos`.
2. Unpack it into a folder, and copy `flare-board.bin` into the folder that contains the esptool program.
3. Plug a USB cable into your PC and the board's USB-C socket.
4. Open a terminal in that folder. On Windows, open the folder in Explorer, type `cmd` in the address bar and press Enter.
5. On Windows, type:

   ```
   esptool.exe write-flash 0 flare-board.bin
   ```

   On Linux or a Mac, type:

   ```
   ./esptool write-flash 0 flare-board.bin
   ```

It takes about ten seconds. When it has finished, the board restarts and runs the emulator.

### Using Python

1. Open a terminal and install esptool by typing:

   ```
   pip install esptool
   ```

   On recent versions of Ubuntu, pip will refuse to do this. Type `sudo apt install pipx`, and then `pipx install esptool`, instead.

2. Plug a USB cable into your PC and the board's USB-C socket.
3. Go to the folder that contains `flare-board.bin`, and type:

   ```
   esptool write-flash 0 flare-board.bin
   ```

### Using a web browser

Espressif, who make the board's processor, have a web page called esptool-js that does the same job, so there is nothing to install. It needs Chrome or Edge on a computer. Firefox and Safari don't work.

1. Plug a USB cable into your PC and the board's USB-C socket.
2. Go to https://espressif.github.io/esptool-js/
3. In the "Program" section, click "Connect". Choose the board from the list that appears, and click "Connect" again.
4. Change the flash address to `0x0`. This is important, as the page suggests a different one.
5. Choose the file `flare-board.bin`, and click "Program".
6. When it says that it has finished, unplug the board and plug it in again.

### Adding the ROMs

Put the board's SD card in your PC. Create a folder on it called `systems`, inside that one called `roms`, and inside that one called `flare-one`. Copy the ROM files into the `flare-one` folder, then put the card back in the board and restart it.

If a ROM is missing, the screen tells you which one.

### Updating

To install a newer version, copy its `flare-board.bin` to the board in the same way. This doesn't change the SD card, so you keep your ROMs, disks and settings.

### If it doesn't work

**esptool can't find the board.** Check that the cable is in the USB-C socket, and that it isn't a cable that only charges. If it still fails, tell esptool which port to use. On Windows, Device Manager shows this under "Ports":

```
esptool.exe --port COM3 write-flash 0 flare-board.bin
```

**Linux says "Permission denied".** Type the command below, then log out and log in again:

```
sudo usermod -aG dialout $USER
```

**The port is busy.** Close any other program that is using the board, such as a serial terminal.

## Installing it on Windows

There is nothing to install: the emulator runs from its own folder.

1. Unpack the Windows download into a folder, such as `C:\flare`. Keep `flare.exe` and `SDL3.dll` together, as the program needs both.
2. In that folder, create a folder called `roms`, and inside that a folder called `flare-one`.
3. Copy the ROM files into it. You should now have:

   ```
   C:\flare\flare.exe
   C:\flare\SDL3.dll
   C:\flare\roms\flare1\ ... FL1_ROM0_0000.rom, FL1_ROM1_CC00.rom
   ```

4. Double-click `flare.exe`. It shows "Welcome to Flare One". Press a key, and CP/M starts, if its disk is there.

Windows may warn you that it doesn't recognise the program, because it isn't signed. Click "More info", then "Run anyway".

If the window lists ROMs instead of starting, those files are missing or are the wrong ones. Check them against `roms.md`. It starts by itself once they are all there.

### Using disks and programs

Copy disks (`.dsk`, 720K) and programs (`.fl1`) into a folder called `flare-one` on the SD card, or, on Windows, into the folder with the program. A disk called `system.dsk`, with the ROMs on the SD card or in the program's folder on Windows, goes into the first drive by itself. Press Print Screen for the menu, to choose others.

`usage.md` describes the menu, the keys and the other options.
