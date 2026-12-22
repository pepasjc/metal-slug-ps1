# Edits to MET.EXE · SLPS-00950 · 1.0

[MET.S](MET.S) lists the edits outside the replaced function bodies, in GNU MIPS assembly with the final addresses of the Japanese 1.0 release. Each section corresponds to one write. The eight hex digits after `.p` give the destination in RAM.

The listing has 37 code sites and 22 entries of the sound table. The English version adds text and the arcade's prisoner names to the same file.

## Inspect a site

```sh
mipsel-none-elf-as -EL -march=r3000 -o met.o MET.S
mipsel-none-elf-objdump -d -j .p80021DBC --adjust-vma=0x80021DBC met.o
```

To find the bytes in MET.EXE, subtract `0x80021200` and add the 0x800-byte header. Some sections replace one instruction and keep the one in its delay slot.

The jump targets assume the [1.0 memory layout](../docs/architecture.md). These sections alone would leave calls to code that is not on the disc. The [builder](https://pepasjc.github.io/metal-slug-ps1/) installs the linked code and the sprite banks.

## Replaced function bodies

Ten original routines are no longer reached, or are replaced as a whole. The patch puts its own code in their place.

| Address | Bytes available | Section | Contents |
| --- | ---: | --- | --- |
| `0x800222C4` | 164 | `.hint` | Look up strips needed by a coming effect |
| `0x80023B40` | 776 | `.fix` | Sprite offsets, held pictures and tile runs |
| `0x80025990` | 452 | `.quad` | Tile drawing |
| `0x80026BD8` | 460 | `.packet`, `.groups` | Draw packets and effect list |
| `0x80073FD0` | 80 | `.river` | Mission 2 background |
| `0x800A9F38` | 120 | `.flash` | Vehicle muzzle flash |
| `0x80073AA8` | 72 | `.auto` | Repeat of a held shoot button |
| `0x8007BD68` | 100 | `.turret` | The same for the Slug and the mounted gun |
| `0x8008C520` | 100 | `.close` | Title and close routine of EX OPTIONS |
| `0x800AC4C8` | 124 | `.loading` | NOW DATA LOADING before the read in Full |

## Hook sources

| Subsystem | Files |
| --- | --- |
| Startup and shared state | [mslug_boot.S](../hooks/mslug_boot.S), [mslug_state.h](../hooks/mslug_state.h) |
| Files, video memory cache, frame pacing, music | [mslug_hooks.c](../hooks/mslug_hooks.c), [xa_loops_table.h](../hooks/xa_loops_table.h) |
| Tile drawing on 2 MB | [mslug_quad.S](../hooks/mslug_quad.S) |
| Saves, pause menu, achievements | [mslug_ex.c](../hooks/mslug_ex.c), [ex_mc_common.h](../hooks/ex_mc_common.h), [ex_ach_dict.h](../hooks/ex_ach_dict.h), [ms1_ach_data.h](../hooks/ms1_ach_data.h) |
| Decoders | [mslug_dsm.S](../hooks/mslug_dsm.S), [mslug_row8.S](../hooks/mslug_row8.S), [mslug_msn3.S](../hooks/mslug_msn3.S), [mslug_msn4.S](../hooks/mslug_msn4.S), [mslug_msp4.S](../hooks/mslug_msp4.S), [mslug_mix.S](../hooks/mslug_mix.S), [ms4_lab2.S](../hooks/ms4_lab2.S), [mslug_predict.inc](../hooks/mslug_predict.inc) |
| Full on 2 MB, carried in the mission banks | [mslug_ahead.S](../hooks/mslug_ahead.S), [mslug_city.S](../hooks/mslug_city.S), [mslug_boat.S](../hooks/mslug_boat.S), [mslug_wreck.S](../hooks/mslug_wreck.S), [mslug_full_hud.S](../hooks/mslug_full_hud.S) |

The sources depend on the RAM probe, the popup renderer and the MSN1 decoder from pepa-tools. The build assigns linker symbols and packs the banks. Those dependencies and the Python tools are outside this snapshot.
