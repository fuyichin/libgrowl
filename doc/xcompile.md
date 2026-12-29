# Cross compile tutorial
author: fuyichin@gmail.com
license: MIT
source: github.com/fuyichin/libgrowl/doc/crosscompile.md

Using Debian linux as an example.

# Windows
$ sudo apt install gcc-mingw-w64-x86-64

Using linux brew:
$ brew install mingw-w64
which includes 64bit and 32bit

$ edit hello.c
#include <stdio.h>

int main() {
	printf("Hello, world.\n");
	return 0;
}

$ x86_64-w64-mingw32-gcc hello.c -o hello.exe
==> hello.exe
$ file hello.exe
hello.exe: PE32+ executable (console) x86-64, for MS Windows, 19 sections

or
$ i686-w64-mingw32-gcc -o hello_win32.exe hello.c
==> hello.exe
$ file hello.exe
hello.exe: PE32 executable (console) Intel 80386, for MS Windows, 16 sections

$ wine hello_win32.exe
==> Hello, world.

WINE
$ wineserver -k
$ wineserver -p20

DLL
Edit hello_dll.c, hello_win.c

$ edit hello_dll.c
// hello_dll.c
#define HELLO_DLL_EXPORTS // Define this when compiling the DLL
#include "hello_dll.h"
#include <stdio.h>

void say_hello() {
    printf("Hello from DLL!\n");
}

$ edit hello_dll.h
void say_hello();

$ edit hello_win.c
// hello_win.c
#include "hello_dll.h" 
#include <stdio.h>

int main() {
    say_hello(); // Call the function from the DLL
    return 0;
}

# to compile
$ x86_64-w64-mingw32-gcc -shared -o hello.dll hello_dll.c -Wl,--out-implib,libhello.a
==> hello.dll, libhello.a

$ x86_64-w64-mingw32-gcc -o hello_win.exe hello_win.c -L. -lhello
==> hello_win.exe

$ wine hello_win.exe 
Hello from DLL!

```
$ edit Makefile
Program = hello.dll hello_win.exe

all:: $(Program)

hello.dll: hello_dll.o
	$(CC) -shared -o hello.dll hello_dll.o -Wl,--out-implib,libhello.a

hello_win.exe: hello_win.o
	$(CC) -o hello_win.exe hello_win.o -L. -lhello

clean:
	@rm -f $(Program)
```
```
$ CC=i686-w64-mingw32-gcc make
==>hello.dll  hello_win.exe

$ file hello.dll hello_win.exe 
hello.dll:     PE32 executable (DLL) (console) Intel 80386, for MS Windows, 17 sections
hello_win.exe: PE32 executable (console) Intel 80386, for MS Windows, 16 sections
```
```
$ wine hello_win.exe 
Hello from DLL!
```