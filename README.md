# my_printf
Aims to provide "bug free" printf/sprintf/snprintf/fprintf functions even when the compiler supplied version has issues (bugs and/or limited functionality).

When using the Winlib gcc under Windows these functions examine the format string and use either use the UCRT library or the mingw library version as appropiate.

This also allows long doubles to be correctly printed in situations where it would not otherwise work (see e.g. https://stackoverflow.com/questions/77806794/are-long-doubles-broken-using-mingw-w64 ).

Known bugs in the UCRT printf  are that %#.0f prints incorrectly (e.g. "n.an") [reported to Microsoft in 2023 see https://developercommunity.visualstudio.com/t/UCRTs-formatting-functions-may-incorrec/10519861]   and still not fixed as of 1/2026 .
I found similar bugs in %#.0F , %#.0e , %#.0E, %#.0a and %#.0A which are all resolved here.

The same approach allows %w from the recent C23 standard to be implemented where it would otherwise fail.

# Provided functions
~~~
 int my_sprintf(char *outs, const char *zfmt,...) ;
 int my_snprintf(char *outs, size_t num,const char *zfmt,...);
 int my_printf(const char *zfmt,...);
 int my_fprintf(FILE *fo,const char *zfmt,...);
~~~
# Installation
Place the files in a directory named my_printf

There is no separate test program for my_printf, but the test program in double-double is suitable.

These files have been tested with:

* WinLibs gcc 15.2.0 for W64 and W32 with both the UCRT and MSVCRT.
* gcc (Ubuntu 13.3.0-6ubuntu 2~24.04) under Linux / WSL2
* Embarcadero C++ Builder 12.1 Community edition Version 29.0.52631.8427 (all 3 supplied compilers, 32 bit, 64bit and 64 bit (Modern)).
