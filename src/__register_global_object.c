typedef struct DestructorChain {
    struct DestructorChain *next;
    void *destructor;
    void *object;
} DestructorChain;

extern DestructorChain *__global_destructor_chain;

void __register_global_object(void *object, void *destructor, void **regmem) {
    DestructorChain *node = (DestructorChain *)regmem;

    node->next = __global_destructor_chain;
    node->destructor = destructor;
    node->object = object;
    __global_destructor_chain = node;
}
