#ifndef RESOURCE_DESCRIPTOR_H
#define RESOURCE_DESCRIPTOR_H

struct SharedFileRef;
struct CLPSBlock;

struct ResourceSpec {
    SharedFileRef* model;
    SharedFileRef* collision;
    CLPSBlock* clps;
};

typedef char ResourceDescriptorSizeMustBe0x0c[sizeof(ResourceSpec) == 0x0c ? 1 : -1];

#endif
