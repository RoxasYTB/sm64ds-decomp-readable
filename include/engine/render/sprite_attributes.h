#ifndef OAMATTR_H
#define OAMATTR_H

#define OAM_ATTR3_LAST 0xffff

struct OamEntry {
    unsigned short attr0;
    unsigned short attr1;
    unsigned short attr2;
    unsigned short attr3;
};

#endif
