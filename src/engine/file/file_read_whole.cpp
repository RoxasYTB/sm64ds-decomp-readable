#include "engine/file/file_system.h"
#include "engine/file/file_load.h"
#include "engine/link/wireless_session.h"
#include "nitro/os/os_threads.h"
#include "nitro/os/os_cpu_mode.h"

#define MYFS_PATH_BUF_SIZE 256

char s_my_fs_open_file_direct_name[20] = "myFS_OpenFileDirect";
char s_my_fs_convert_path_to_file_id_name[28] = "myFS_ConvertPathToFileID";

void my_fs_report_failure(const char *call_name) {
    if (link_check_file_result(0) == 0)
        return;
    g_failed_file_call_name = call_name;
    OS_SleepThread(0);
}

int myFS_ConvertPathToFileID(FSFileID *p_file_id, const char *path) {
    int r = FS_ConvertPathToFileID(p_file_id, path);
    if (!r) {
        my_fs_report_failure(s_my_fs_convert_path_to_file_id_name);
        OS_Terminate();
    }
    return r;
}

int myFS_OpenFileDirect(FSFile *p_file, FSArchive *p_arc, u32 image_top, u32 image_bottom,
                        u32 file_index) {
    int r = FS_OpenFileDirect(p_file, p_arc, image_top, image_bottom, file_index);
    if (r == 0) {
        my_fs_report_failure(s_my_fs_open_file_direct_name);
        OS_Terminate();
    }
    return r;
}

int myFS_OpenFileFast(FSFile *p_file, FSFileID id) {
    int r = FS_OpenFileFast(p_file, id);
    if (r == 0) {
        my_fs_report_failure(s_my_fs_open_file_fast_name);
        OS_Terminate();
    }
    return r;
}

int myFS_OpenFile(FSFile *p_file, const char *path) {
    int r = FS_OpenFile(p_file, path);
    if (!r) {
        my_fs_report_failure(s_my_fs_open_file_name);
        OS_Terminate();
    }
    return r;
}

int myFS_ReadFile(FSFile *p_file, void *dst, int len) {
    char buf[MYFS_PATH_BUF_SIZE];
    int r = FS_ReadFile(p_file, dst, len);
    if (r != len) {
        my_fs_report_failure(s_my_fs_read_file_name);
        FS_GetPathName(p_file, buf, MYFS_PATH_BUF_SIZE);
        OS_Terminate();
    }
    return r;
}
