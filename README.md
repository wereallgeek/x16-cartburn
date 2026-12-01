# CX16 Cartridge Burn Utility

Utility derived from [x16-flash](https://github.com/FlightControl-User/x16-flash) (GPL-3.0, Sven Van de Velde and
contributors) to burn the ROM chips of a ROM expansion cartridge.

* Only the cartridge chips ROM1 .. ROM7 are detected and written. The main ROM (ROM0), the VERA and the SMC are not
  referenced at all. As a last safety net, `rom_write_byte()` refuses any write below address 0x80000 (ROM0).
* For each detected chip, a list of the `.BIN` files of the current SDCard folder is shown. Pick one with
  UP/DOWN + RETURN, or press S / ESC to skip the chip. The file name does not matter.
* A file is accepted if it can be read, its size is a multiple of 16KB ($4000) and it is not larger than the chip.
  (Original: files larger than the chip were silently truncated; here they are refused.)
  The version inside the file is NOT validated. After a refused file you can pick another one.
* Same screens, status colors, Y/N confirmation, compare / erase / burn display as the original.
* At the end: colored border (green = success, red = error, yellow = issue, black = nothing burned),
  "It is done!", then **[R] Reboot now** or **[E] Exit to BASIC**. No countdown.

## Build

I had to clone and build KickC, and then use it to compile the original software, then alter it to what this Cartridge Utility is now. 
Lots of iterations later, this is the commandline I used for the build:

java -jar C:\sware\kickc\jar\kickc-0.8.6.jar -I ..\x16-code\x16-inc -I C:\Projects\GitHub\kickc\src\main\kc\include -L ..\x16-code\x16-lib -L C:\Projects\GitHub\kickc\src\main\kc\lib -F C:\Projects\GitHub\kickc\src\main\fragment -P C:\Projects\GitHub\kickc\src\main\kc\target -t cx16 -Ocoalesce -odir build src\cx16-cartburn.c -a -o CX16-CARTBURN.PRG


## Screenshots
<p align="center">
  <img src="https://raw.githubusercontent.com/wereallgeek/x16-cartburn/main/images/CARTBURN-1.jpg">
</p>


<p align="center">
  <img src="https://raw.githubusercontent.com/wereallgeek/x16-cartburn/main/images/CARTBURN-2.jpg">
</p>


## Status: compiled, tested for ROM1 carts

This software ahs been tested on my own OtterX X16 with my own X16 cartridges.
I did not test with multi-chip cartridges as I don't have any available for testing.
