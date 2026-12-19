# N16: interior labels nothing references

`config/arm9/**/symbols.txt` carried 2,130 address-named data labels (`data_...`) that
sit strictly inside an object a source file defines (its extent in
`build/final_link.o.xMAP`), and that no relocation in any module targets
(`relocs.txt`). They were labels the extraction had placed at interior offsets
(`FX_SinCosTable_+0x820`, `sCardHudSprite1+0x20`, rows of the per-level texture
animation tables). The program never addresses them on their own: the code that
reads those bytes goes through the object's own name, so there is no use to name
them after. N16 removed them instead of inventing names, and the stats count them
apart (`removed interior labels`). The matching ROM is unchanged (SHA-1 gate) and
so is the shift test.

The address-named data symbols that are left are renamed after their use in
`symbols/renames/N16*.tsv`.
