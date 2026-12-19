#ifndef DCAPENEMY_C_H
#define DCAPENEMY_C_H

#define CAP_ID_MASK           7
#define CAP_ID_BANK_MASK      15
#define CAP_ID_NONE           6
#define CAPS_PER_BANK         3
#define CAP_ID_RELEASED_BANK1 0x08
#define CAP_ID_HIDDEN         0x80
#define CAP_STATE_DORMANT 0
#define CAP_STATE_WOKEN   1
#define CAP_STATE_ACTIVE  2

#include "base_types.h"
#include "game/actor/enemy.h"
#include "menu/hud/cap_status_icon.h"
#include "engine/model/model_simple.h"

struct Vector3;
struct Vector3_16;

struct dCapEnemy_c : dEnemyBase_c {
    u8  mCapBank;

    u8  mIsDormant;

    u8  mHadBank1Cap;

    u8  mCapId;
    dExtSimpleModel_c mModel;
    dCapIcon_c mCapIcon;

    dCapEnemy_c();
    virtual ~dCapEnemy_c();

    int AddCap(unsigned int param);
    int DestroyIfCapNotNeeded();
    int GetCapEatenOffIt(const Vector3 & v_);
    int GetCapState();
    struct dActor_c * ReleaseCap(const Vector3 & v_);
    struct dActor_c * RespawnIfHasCap();
    void RenderCapModel(const Vector3 * v);
    void UnloadCapModel();
    void RefreshCapOwnership();
    void UpdateCapPos(const Vector3 & pos, const Vector3_16 & rot);

    int IsCapCharacterInPlay();
    void UnlinkCapIcon();
};

typedef char dCapEnemy_c_size_must_be_0x180[sizeof(dCapEnemy_c) == 0x180 ? 1 : -1];

#endif
