# Dragon Computer CLI utilities for Linux
These are a set of PC desktop utilities to use with Dragon Computer CAS and VDK images. The utilities provide listing as well as content reading and writing into the CAS and VDK images. The functionality is split into separate executable, which allows combining them with other common command line tools using redirection and pipes.

## Utilities
```drext -l|-f <name>  -c|-d  [-e]```
Extract a listing or a specifc file given by <name> from a CAS or VDK disk image file.
The name string should be padded with spaces to 8 characters long.
the optional -e switch can be used to display CAS file errors.
The utility reads ```stdin``` and outputs the result to ```stdout``` with errors output to ```stderr```.

```drdtok```
Dragon BASIC detoken'izer accepts a tokenized BASIC program and converts it to readable ASCII.
The utility reads ```stdin``` and outputs to ```stdout``` with errors to ```stderr```.

## Usage examples
Extract a BASIC program called TEST from a CAS file, detokenize into ASCII, and save to local text file:
```cat tape1.cas | drext -f "TEXT" -c | drdtok > my-prog.bas```

List files on a VDK diskette image:
```cat files1.vdk | drext -l -d```

The repository contains sample shell scripts that implement common activities using the above utility programs.

## List output sample
```
49 characters wide:

 F1     F2    F3  F4   F5    F6    F7      F8
-3-|-   8   - 3 |-3-|- 5 -|- 5 -|- 5 -|-   10   -
xxx.xxxxxxxxxxxx.xxx.xxxxx.xxxxx.xxxxx.xxxxxxxxxx
CAS NAME     EXT     $0000 $0000 00000

                 BIN                   no EOF (CAS)
                 ASC                   Checksum! (CAS)
                 DAT                   Protected (VDK)
                 BAS
```

F1 - Source: CAS or VDK file
F2 - File name
F3 - File extension
F4 - File type
F5 - Load address
F6 - Exec address
F7 - File length in bytes
F8 - Errors or information
