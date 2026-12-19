#ifndef ACTORBASE__SCENENODE_H
#define ACTORBASE__SCENENODE_H
#include "base_types.h"

struct ActorBase__SceneNode {
    s32 parent;
    s32 child;
    s32 prev;
    s32 next;
};

#endif
