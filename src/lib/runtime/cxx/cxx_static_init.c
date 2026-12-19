#include "base_types.h"

struct DestructorChain {
    struct DestructorChain *next;
    void (*fn)(void *object, int v);
    void *object;
};
extern struct DestructorChain *__global_destructor_chain;

typedef void (*fn_t)(void);

extern fn_t ARM9_CTOR_START[];

void __call_static_initializers(void) {
    fn_t *p = ARM9_CTOR_START;
    fn_t f;
    while (p != 0 && (f = *p) != 0) {
        f();
        p++;
    }
}

void __destroy_global_chain(void) {
    struct DestructorChain *head = __global_destructor_chain;
    if (head == 0)
        return;
    do {
        __global_destructor_chain = head->next;
        head->fn(head->object, -1);
        head = __global_destructor_chain;
    } while (head != 0);
}
