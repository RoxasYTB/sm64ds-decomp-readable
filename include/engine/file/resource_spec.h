#ifndef RESOURCE_DESCRIPTOR_H
#define RESOURCE_DESCRIPTOR_H

struct SharedFilePtr;
struct CLPSBlock;

struct ResourceDescriptor {
    SharedFilePtr *model;
    SharedFilePtr *collision;
    CLPSBlock *clps;
};

typedef char ResourceDescriptorSizeMustBe0x0c[sizeof(ResourceDescriptor) == 0x0c ? 1 : -1];

#endif
