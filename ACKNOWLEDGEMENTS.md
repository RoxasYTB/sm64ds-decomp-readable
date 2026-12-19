# Acknowledgements

The ROM decides the bytes: what each function compiles to, the data, the order
the objects sit in. The first people to find C that compiles to those bytes did
it in a community decompilation, and this repository started from it. Since
then, everything a person chooses here has been written again: the file tree,
the file names, every free name, the source format, the tools and the build.
[notes/rewrite-audit.md](notes/rewrite-audit.md) measures what is still shared
with that tree, and why.

## Knowledge this work rests on

- **SplattyDS**: [DynamicAllocationDecomp](https://github.com/SplattyDS/DynamicAllocationDecomp)
  and [SM64DS-ASM-Reference](https://github.com/SplattyDS/SM64DS-ASM-Reference),
  for symbol names and structure layouts of the European build.
- **[Gota7](https://github.com/Gota7)**, **[pants64DS](https://github.com/pants64DS)**
  and **[hayashi-stl](https://github.com/hayashi-stl)**, whose documentation of the
  game, its objects and its file formats those references build on.
- **[Arisotura](https://github.com/Arisotura)**, for SM64DSe.

## Matching work in the decompilation this started from

Functions matched by hand, checked byte for byte:
[Ryan Copley](https://github.com/RyanCopley),
[Andrew Boudreau](https://github.com/andrewboudreau),
[Moundistz](https://github.com/Moundistz),
[lplaat](https://github.com/lplaat),
[lunavyqo](https://github.com/lunavyqo),
[ruspecial](https://github.com/ruspecial),
[natbree](https://github.com/natbree),
[ai-tdd-labs](https://github.com/ai-tdd-labs),
[mitchellcairns](https://github.com/mitchellcairns),
[NitroShellMKDS](https://github.com/NitroShellMKDS),
[mitch030504](https://github.com/mitch030504) and
[liveteklol](https://github.com/liveteklol).

Tools and documentation: [webheadvr](https://github.com/webheadvr) (relocations
resolved per module), [Andrew Boudreau](https://github.com/andrewboudreau)
(relocation destination checks), [mitchellcairns](https://github.com/mitchellcairns)
(C++ language mode, setup) and [Alberto12345678999](https://github.com/Alberto12345678999)
(documentation).

None of them is involved in this repository.
