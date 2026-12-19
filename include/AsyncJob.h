#ifndef ASYNC_JOB_H
#define ASYNC_JOB_H

#define ASYNC_JOB_SCENE_PRIORITY   0xf    /* the scenes' loading jobs */
#define ASYNC_JOB_SCENE_STACK_SIZE 0x1000

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*AsyncJobCallback)(int argument);

/* Runs immediately when the worker is already occupied. Returns 1 when the
 * callback completed synchronously, or 0 when a worker was started.
 * stackBase is the stack's base address; zero requests an allocated stack. */
int AsyncJob_Start(AsyncJobCallback callback, int argument, int priority, void *stackBase,
                  int stackSize);

/* These jobs ignore the worker argument. */
void RunBootJob(int unused);
void LoadMultiBootResources(int unused);

#ifdef __cplusplus
}
#endif
#endif
