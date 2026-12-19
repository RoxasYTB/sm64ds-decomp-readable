#include "engine/model/model_texture_pattern.h"

#define REBASE(type, p) ((type *)((char *)(p) + base))

void dExtAnmTexPat_c::update_file_offsets(BTPFile& file)
{
    int base = (int)&file;
    int i = 0;
    if (file.tex_records)
        file.tex_records = REBASE(BtpNameRecord, file.tex_records);
    {
        BtpNameRecord* p = file.tex_records;
        while (i < file.num_tex_records) {
            if (p->name)
                p->name = REBASE(char, p->name);
            i++;
            p++;
        }
    }
    if (file.pal_records)
        file.pal_records = REBASE(BtpNameRecord, file.pal_records);
    {
        BtpNameRecord* q = file.pal_records;
        int j = 0;
        while (j < file.num_pal_records) {
            if (q->name)
                q->name = REBASE(char, q->name);
            j++;
            q++;
        }
    }
    if (file.key_frames)
        file.key_frames = REBASE(u16, file.key_frames);
    if (file.key_tex_indices)
        file.key_tex_indices = REBASE(u16, file.key_tex_indices);
    if (file.key_pal_indices)
        file.key_pal_indices = REBASE(u16, file.key_pal_indices);
    if (file.seq_records)
        file.seq_records = REBASE(BtpSeqRecord, file.seq_records);
    {
        BtpSeqRecord* r = file.seq_records;
        int k = 0;
        while (k < file.num_seq_records) {
            if (r->name)
                r->name = REBASE(char, r->name);
            k++;
            r++;
        }
    }
}
