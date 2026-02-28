# VDK File Format

The [VDK file format](https://worldofdragon.org/index.php?title=Tape%5CDisk_Preservation#JVC.2FDSK_File_Format) was introduced for the PC-Dragon emulator (v2.05) as an evolution of original work by Stewart Orchard. Similar to the JVC/DSK format, this format contains a header followed by a raw dump of sector data. Data is in track, then side, then sector number order.

Header information

| Byte Offset   | Description                       |
|:--------------|:----------------------------------|
| 0, 1          | 'd', 'k'                          |
| 2, 3          | Header size (little-endian)       |
| 4             | Version of VDK format             |
| 5             | Backwards compatibility version   |
| 6             | Identity of file source           |
| 7             | Version of file source            |
| 8             | Number of tracks                  |
| 9             | Number of sides                   |
| 10            | Flags                             |
| 11            | Compression flags and name length |