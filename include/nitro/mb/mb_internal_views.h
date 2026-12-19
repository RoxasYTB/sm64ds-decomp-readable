#ifndef PRIVATE_MB_VIEWS_H
#define PRIVATE_MB_VIEWS_H

typedef struct MBUserInfo {
    unsigned char favoriteColor : 4;
    unsigned char playerNo : 4;
    unsigned char nameLength;
    unsigned short name[10];
} MBUserInfo;

typedef char MBUserInfo_size_must_be_0x16[sizeof(MBUserInfo) == 0x16 ? 1 : -1];

typedef struct MBGameRegistry {
    const char *romFilePathp;
    const unsigned short *gameNamep;
    const unsigned short *gameIntroductionp;
    const char *iconCharPathp;
    const char *iconPalettePathp;
    int ggid;
    unsigned char maxPlayerNum;
} MBGameRegistry;

typedef struct MBGameInfoFixed {
    char icon[0x220];
    MBUserInfo parent;
    unsigned char maxPlayerNum;
    unsigned char pad_237;
    unsigned short gameName[0x30];
    unsigned short gameIntroduction[0x60];
} MBGameInfoFixed;

typedef struct MBGameInfoVolatile {
    unsigned char nowPlayerNum;
    unsigned char pad_359;
    unsigned short nowPlayerFlag;
    unsigned short changePlayerFlag;
    MBUserInfo member[15];
    unsigned short broadcastedPlayerFlag;
} MBGameInfoVolatile;

typedef struct MBGameInfo {
    MBGameInfoFixed fixed;
    MBGameInfoVolatile volat;
    unsigned char dataAttr;
    unsigned char seqNoFixed;
    unsigned char seqNoVolat;
    unsigned char fileNo;
    char pad_4ae[2];
    unsigned int ggid;
    struct MBGameInfo *nextp;
} MBGameInfo;

typedef char MBGameInfo_size_must_be_0x4b8[sizeof(MBGameInfo) == 0x4b8 ? 1 : -1];

#endif
