#ifndef ASYNC_JOB_H
#define ASYNC_JOB_H

#define ASYNC_JOB_SCENE_PRIORITY   0xf
#define ASYNC_JOB_SCENE_STACK_SIZE 0x1000

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*AsyncJobCallback)(int argument);

int async_job_start(AsyncJobCallback callback, int argument, int priority, void *stack_base,
                  int stackSize);

void run_boot_job(int unused);
void load_multi_boot_resources(int unused);

#ifdef __cplusplus
}
#endif
#endif
