/* The game's checked wrappers around the NitroSDK FS calls. Each forwards its
 * arguments to the SDK function and, on failure, hands its own name string to
 * myFS_ReportFailure and crashes. The names come from those strings:
 *   sMyFSOpenFileName "myFS_OpenFile"   sMyFSOpenFileFastName "myFS_OpenFileFast"
 *   sMyFSReadFileName "myFS_ReadFile"   sMyFSOpenFileDirectName "myFS_OpenFileDirect"
 *   sMyFSConvertPathToFileIDName "myFS_ConvertPathToFileID"
 * myFS_ReportFailure records the string in gFailedFileCallName and sleeps the thread
 * when Link_CheckFileResult(0) is nonzero. myFS_ReadFile treats a short read as a
 * failure. */
#include "types.h"
#include "nitro/fs/file.h"
#include "nitro/os/thread.h"
#include "nitro/os/system.h"

#define MYFS_PATH_BUF_SIZE 256 /* the buffer the failing file path is read into */

extern int Link_CheckFileResult(int);
extern void *gFailedFileCallName;
char sMyFSOpenFileDirectName[20] = "myFS_OpenFileDirect";
char sMyFSConvertPathToFileIDName[28] = "myFS_ConvertPathToFileID";
extern char sMyFSOpenFileFastName;
extern int sMyFSOpenFileName[];
extern char sMyFSReadFileName;

void myFS_ReportFailure(void *c) {
    if (Link_CheckFileResult(0) == 0)
        return;
    gFailedFileCallName = c;
    OS_SleepThread(0);
}

/* recovered: the ROM reaches FS_ConvertPathToFileID with r0 and r1 still holding this
 * function's own two arguments (push {r4, lr} / bl FS_ConvertPathToFileID / movs r4, r0),
 * so both parameters are real and are forwarded. Every caller in the image
 * already passes two: LoadFileByPath, ReadFileByPath, ConvertPathToFileID. */
int myFS_ConvertPathToFileID(FSFileID *p_file_id, const char *path) {
    int r = FS_ConvertPathToFileID(p_file_id, path);
    if (!r) {
        myFS_ReportFailure(sMyFSConvertPathToFileIDName);
        OS_Terminate();
    }
    return r;
}

int myFS_OpenFileDirect(FSFile *p_file, FSArchive *p_arc, u32 image_top, u32 image_bottom,
                        u32 file_index) {
    int r = FS_OpenFileDirect(p_file, p_arc, image_top, image_bottom, file_index);
    if (r == 0) {
        myFS_ReportFailure(&sMyFSOpenFileDirectName);
        OS_Terminate();
    }
    return r;
}

int myFS_OpenFileFast(FSFile *p_file, FSFileID id) {
    int r = FS_OpenFileFast(p_file, id);
    if (r == 0) {
        myFS_ReportFailure(&sMyFSOpenFileFastName);
        OS_Terminate();
    }
    return r;
}

/* recovered: both arguments ride through. The body is push {r4, lr} / bl
 * FS_OpenFile / movs r4, r0, so r0 (the FSFile) and r1 (the path) reach the
 * callee untouched. MountArchiveFromPath already calls this with two. */
int myFS_OpenFile(FSFile *p_file, const char *path) {
    int r = FS_OpenFile(p_file, path);
    if (!r) {
        myFS_ReportFailure(sMyFSOpenFileName);
        OS_Terminate();
    }
    return r;
}

int myFS_ReadFile(FSFile *p_file, void *dst, int len) {
    char buf[MYFS_PATH_BUF_SIZE];
    int r = FS_ReadFile(p_file, dst, len);
    if (r != len) {
        myFS_ReportFailure(&sMyFSReadFileName);
        FS_GetPathName(p_file, buf, MYFS_PATH_BUF_SIZE);
        OS_Terminate();
    }
    return r;
}
