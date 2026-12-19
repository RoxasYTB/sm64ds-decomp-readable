#include "menu/gfx2d/sprite_bank.h"
#include "menu/gfx2d/packed_file.h"
#include "menu/core/menu_memory.h"
#include "nitro/gx/gx_shared.h"
#include "menu/gfx2d/gfx2d.h"

typedef struct Ov007CountedList {
    u32 count;
    u8 first_entry;
} Ov007CountedList;

typedef struct Ov007OamRecord {
    s16 x;
    s16 y;
    u8 pad_04;
    u8 affine_index;
    u8 h_flip;
    u8 v_flip;
    u8 affine_mode;
    u8 objMode;
    u8 mosaic;
    u8 colorMode;
    u8 shape;
    u8 size;
    u8 priority;
    u8 palette;
    u16 tile;
    u16 pad_12;
} Ov007OamRecord;

typedef struct Ov007CellAnimHeader {
    u8 pad_00[8];
    u8 frameCount;
    u8 pad_09[3];
} Ov007CellAnimHeader;

typedef struct Ov007CellAnimFrame {
    u16 cell;
    u16 duration;
    u8 pad_04[0x14];
} Ov007CellAnimFrame;

typedef char Ov007CellAnimHeaderSizeMustBe0xc[sizeof(Ov007CellAnimHeader) == 0xc ? 1 : -1];
typedef char Ov007CellAnimFrameSizeMustBe0x18[sizeof(Ov007CellAnimFrame) == 0x18 ? 1 : -1];
typedef char Ov007OamRecordSizeMustBe0x14[sizeof(Ov007OamRecord) == 0x14 ? 1 : -1];

Ov007SpriteBank* Ov007SpriteBank::create_from_file(int sprite_file)
{
    Ov007SpriteBank* sprite_bank;
    u32 i;
    u32 cell_count;
    u32 anim_count;
    u32 oam_count;
    const char* alloc_name = 0;
    GXOamAttr attrs;
    Ov007BinFile file;
    u32 j;
    u8* cursor;

    bin_file_index(&file, sprite_file);
    cell_count = ((Ov007CountedList*)file.block_data[0])->count;
    anim_count = ((Ov007CountedList*)file.block_data[3])->count;
    sprite_bank = Ov007SpriteBank::create(cell_count, anim_count);

    cursor = &((Ov007CountedList*)file.block_data[0])->first_entry;
    for (i = 0; i < cell_count; i++) {
        Ov007Cell* cell;
        oam_count = *cursor;
        cursor = cursor + OV007_CELL_COUNT_WORD_BYTES;
        cell = &sprite_bank->cells[i];
        cell->oam = (Ov007CellEntry*)menu_mem_alloc(alloc_name, oam_count * sizeof(Ov007CellEntry));
        cell->count = oam_count;
        for (j = 0; j < oam_count; j++) {
            s16 x;
            u32 mode_flip;
            u32 shape_size;
            u8 priority;
            u32 tile;
            u8 objMode;
            u8 mosaic;
            u8 colorMode;
            u32 palette;
            Ov007OamRecord* oam_record;
            s16 y;
            u8 affine_index;
            oam_record = (Ov007OamRecord*)cursor;
            mode_flip = ((u32)oam_record->affine_mode << 8) | ((u32)oam_record->h_flip << 28)
                    | ((u32)oam_record->v_flip << 29);
            shape_size = ((u32)oam_record->shape << 14) | ((u32)oam_record->size << 30);
            cursor = cursor + sizeof(Ov007OamRecord);
            palette = oam_record->palette;
            tile = oam_record->tile;
            affine_index = oam_record->affine_index;
            colorMode = oam_record->colorMode;
            mosaic = oam_record->mosaic;
            objMode = oam_record->objMode;
            priority = oam_record->priority;
            y = oam_record->y;
            x = oam_record->x;
            if (mode_flip == OAM_ATTR0_AFFINE || mode_flip == OAM_ATTR0_AFFINE_DOUBLE) {
                if (objMode == OAM_OBJ_MODE_BITMAP) {
                    attrs.attr01 = mode_flip
                            | ((shape_size
                                | ((y & OAM_Y_MASK) | (affine_index << OAM_AFFINE_INDEX_SHIFT_IN_ATTR01)
                                   | (objMode << 10) | (mosaic << 12)))
                               | ((x & OAM_X_MASK) << OAM_X_SHIFT_IN_ATTR01));
                } else {
                    attrs.attr01 = mode_flip
                            | ((shape_size
                                | ((y & OAM_Y_MASK)
                                   | ((affine_index << OAM_AFFINE_INDEX_SHIFT_IN_ATTR01) | (colorMode << 13))
                                   | (objMode << 10) | (mosaic << 12)))
                               | ((x & OAM_X_MASK) << OAM_X_SHIFT_IN_ATTR01));
                }
            } else {
                if (objMode == OAM_OBJ_MODE_BITMAP) {
                    attrs.attr01 = mode_flip
                            | ((shape_size | ((y & OAM_Y_MASK) | (objMode << 10) | (mosaic << 12)))
                               | ((x & OAM_X_MASK) << OAM_X_SHIFT_IN_ATTR01));
                } else {
                    attrs.attr01 = mode_flip
                            | ((shape_size
                                | ((y & OAM_Y_MASK) | (colorMode << 13) | (objMode << 10) | (mosaic << 12)))
                               | ((x & OAM_X_MASK) << OAM_X_SHIFT_IN_ATTR01));
                }
            }
            attrs.attr2 = tile | (priority << 10) | (palette << 12);
            cell->oam[j].attr0 = attrs.attr0;
            cell->oam[j].attr1 = attrs.attr1;
            cell->oam[j].attr2 = attrs.attr2;
        }
    }

    {
        u32 anim_index;
        Ov007CellAnim* anim;
        u32 frame_index;
        u32 frameCount;
        cursor = &((Ov007CountedList*)file.block_data[3])->first_entry;
        for (anim_index = 0; anim_index < anim_count; anim_index++) {
            frameCount = ((Ov007CellAnimHeader*)cursor)->frameCount;
            anim = &sprite_bank->anims[anim_index];
            cursor = cursor + sizeof(Ov007CellAnimHeader);
            anim->Alloc(frameCount, 0, 0);
            for (frame_index = 0; frame_index < frameCount; frame_index++) {
                Ov007CellAnimFrame* frame = (Ov007CellAnimFrame*)cursor;
                cursor = cursor + sizeof(Ov007CellAnimFrame);
                anim->frames[frame_index] = &sprite_bank->cells[frame->cell];
                anim->durations[frame_index] = frame->duration;
            }
        }
    }
    return sprite_bank;
}
