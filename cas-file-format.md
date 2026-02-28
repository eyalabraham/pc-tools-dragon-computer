# CAS file format
Main resource: https://retrocomputing.stackexchange.com/questions/150/what-format-is-used-for-coco-cassette-tapes/153#153
Most of this info comes from the Color Computer 3 Service Manual (26-3334), except for the actual frequencies used on the cassette:
On the tape, frequency shift keying is used, with a zero bit encoded by a single 1200 Hz sine wave, and a one bit encoded by a single 2400 Hz sine wave.

# Each file saved on tape
consists of six discrete items:
- A leader, 128 bytes of 0x55
- A Namefile block, containing the file name
- Approximately 0.5 seconds of blank space with no audio, which is meant to give the CoCo enough time to process the Namefile block
- Another leader, 128 bytes of 0x55
- One or more data blocks
- An end of file block

## Data blocks, Namefile blocks and end of file blocks
Have a common format:
- Leader byte 0x55
- Sync byte 0x3c
- A block type byte: 0x00 = Namefile block, 0x01 = data block, 0xff = end of file block
- Block length byte
- Data (up to 255 bytes)
- Checksum: the sum of all data bytes plus block type and block length bytes
- Trailer byte 0x55

## The data in the Namefile block
Consists of:
- An 8 byte program name
- A file ID byte where:
  - 0x00=BASIC program
  - 0x01=Data file
  - 0x02=Binary file
- An ASCII flag where:
  - 0x00=Binary file
  - 0xff=ASCII file
- A gap flag to indicate whether the
  - data stream is continuous (0x00) as in binary or BASIC files, or
  - in blocks where the tape keeps stopping (0xff) as in data files.
- Two bytes for the default EXEC address of a binary file.
- Two bytes for the default load address of a binary file.

The original Color Computer Technical Reference Manual (26-3193) has more detail on the hardware implementation of the cassette interface, if you find this necessary.

## Other resources 
- [Specifics on the Dragon tape format](https://archive.worldofdragon.org/index.php?title=Tape%5CDisk_Preservation#CAS_File_Format)
- [on page 39](https://colorcomputerarchive.com/repo/Documents/Manuals/Hardware/Color%20Computer%20Technical%20Reference%20Manual%20(Tandy).pdf)
- https://retrocomputing.stackexchange.com/questions/15096/length-of-leader-block-in-coco-and-dragon-cassette-tape-header-and-cas-tape-ima

# Sample CAS file
```
00000000  55 55 55 55 55 55 55 55  55 55 55 55 55 55 55 55  |UUUUUUUUUUUUUUUU|
*
00000080  55 3c 00 0f 44 45 56 2d  54 52 49 20 00 00 00 00  |U<..DEV-TRI ....|
00000090  96 4c cb d7 55 00 00 56  55 55 55 55 55 55 55 55  |.L..U..VUUUUUUUU|
000000a0  55 55 55 55 55 55 55 55  55 55 55 55 55 55 55 55  |UUUUUUUUUUUUUUUU|
*
00000110  55 55 55 55 55 55 55 51  f1 04 fc 7b 20 00 28 80  |UUUUUUUQ...{ .(.|
00000120  c2 00 78 d8 00 30 00 82  60 2d c3 80 f0 82 d4 c0  |..x..0..`-......|
00000130  d0 80 04 83 dc e8 1c 02  61 b1 88 84 89 85 8d d5  |........a.......|
00000140  cd 89 ec fc 47 a2 c4 c8  e0 a4 ec e8 2c 82 60 01  |....G.......,.`.|
00000150  78 84 01 38 00 82 60 2d  c7 dc c0 80 f0 82 c8 e4  |x..8..`-........|
00000160  e4 80 04 83 cc c8 e8 1c  02 61 b1 fc 83 a2 c4 c8  |.........a......|
00000170  b0 c4 c8 e0 a4 ec e8 2c  82 60 01 78 24 02 40 1c  |.......,.`.x$.@.|
00000180  02 c5 dc c0 b0 fc 83 a2  c4 c8 b0 c8 d4 c8 a4 ec  |................|
00000190  e8 1c 02 c9 e4 e0 b0 fc  83 a2 c4 c8 b0 c8 d0 cc  |................|
000001a0  a4 ec 00 78 bc 02 48 1c  02 c9 c0 d4 b0 88 90 95  |...x..H.........|
000001b0  d9 a5 b1 cd 89 ec e8 1c  02 c9 d8 e0 b0 88 d0 c9  |................|
000001c0  a5 85 b9 9d b1 95 89 ec  00 78 ec 02 4c 88 82 c8  |.........x..L...|

...

00005d10  77 f2 19 82 85 20 41 24  cb 22 59 22 bf 20 90 3a  |w.... A$."Y". .:|
00005d20  a0 30 3a 81 bc 20 31 33  30 00 77 fe 19 c8 81 bc  |.0:.. 130.w.....|
00005d30  20 36 36 30 30 00 00 00  5c 55 55 3c ff 00 ff 55  | 6600...\UU<...U|
00005d40  00 00 00 00 00 00                                 |......|
```