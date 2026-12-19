#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"
#include "menu/core/menu_transitions.h"

void Ov007Display::destroy()
{
    Ov007Transition** transitions;
    Ov007CharRecord** characters;
    Ov007Palette** palettes;
    Ov007SpriteBank** sprite_banks;
    Ov007OamNode** oam_nodes;
    Ov007BgLayer** bg_layers;
    int i;

    menu_mem_free(oam_main);
    menu_mem_free(oam_sub);
    oam_list_free(oam_list_main);
    oam_list_free(oam_list_sub);
    bg_list_free(bg_list_main);
    bg_list_free(bg_list_sub);

    if (transition_count > 0) {
        transitions = this->transitions;
        for (i = 0; i < transition_count; i++)
            if (transitions[i])
                transition_destroy(transitions[i]);
        menu_mem_free(transitions);
    }

    if (character_count > 0) {
        characters = this->characters;
        for (i = 0; i < character_count; i++)
            if (characters[i])
                char_record_free(characters[i]);
        menu_mem_free(characters);
    }

    if (palette_count > 0) {
        palettes = this->palettes;
        for (i = 0; i < palette_count; i++)
            if (palettes[i])
                palette_free(palettes[i]);
        menu_mem_free(palettes);
    }

    if (sprite_bank_count > 0) {
        sprite_banks = this->sprite_banks;
        for (i = 0; i < sprite_bank_count; i++)
            if (sprite_banks[i])
                sprite_banks[i]->destroy();
        menu_mem_free(sprite_banks);
    }

    if (oam_node_count > 0) {
        oam_nodes = this->oam_nodes;
        for (i = 0; i < oam_node_count; i++)
            if (oam_nodes[i])
                oam_nodes[i]->destroy();
        menu_mem_free(oam_nodes);
    }

    if (bg_layer_count > 0) {
        bg_layers = this->bg_layers;
        for (i = 0; i < bg_layer_count; i++)
            if (bg_layers[i])
                bg_layer_free(bg_layers[i]);
        menu_mem_free(bg_layers);
    }

    menu_mem_free(this);
}
