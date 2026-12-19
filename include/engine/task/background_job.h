#ifndef ASYNC_JOB_H
#define ASYNC_JOB_H

#define ASYNC_JOB_SCENE_PRIORITY   0xf
#define ASYNC_JOB_SCENE_STACK_SIZE 0x1000

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*AsyncJobCallback)(int argument);

int AsyncJob_Start(AsyncJobCallback callback, int argument, int priority, void *stackBase,
                  int stackSize);

void RunBootJob(int unused);
void LoadMultiBootResources(int unused);

#ifdef __cplusplus
}
#endif
#endif
