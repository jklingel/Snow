# Snow

In order to learn how the Oscar64 cross-compiler and its libraries work, I wrote this little program, an animated Christmas card. The code is 99% C for Oscar64, with just one line of assembly. The code was developed on a Linux PC with Oscar64 version 1.32.273 installed. That's it, no IDE, no AI vibe coding. The resulting MOS 6502 machine language file was tested with Frodo on the same PC, but runs well on a real Commodore 64.

Compile and link with

$ oscar64 -psci -tm=c64 -o=snow.prg snow.c

Note that the -tm=c64 parameter is important, otherwise Oscar64 does not create a BASIC stub "10 SYS2061" and the program cannot be started. Also, the parameter -psci is important, otherwise all output (using i.e. printf()) will be corrupt.
