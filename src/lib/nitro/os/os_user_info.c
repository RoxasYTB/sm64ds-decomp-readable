#include "base_types.h"
#include "nitro/os/os_shared_work.h"
#include "nitro/spi/spi_user_settings.h"
#include "nitro/mi/mi_memory_ops.h"

#define OS_MAC_ADDRESS_SIZE 6
#define WORD_ALIGN_MASK    3

void OS_GetMacAddress(unsigned char* macAddress)
{
    u8* src;

    src = (u8*)((u32)(OS_GetSystemWork()->nvramUserInfo)
                + ((sizeof(NVRAMConfig) + WORD_ALIGN_MASK) & ~WORD_ALIGN_MASK));
    MI_CpuCopy8(src, macAddress, OS_MAC_ADDRESS_SIZE);
}

typedef struct OSOwnerInfo {
    unsigned char language;
    unsigned char favourite_colour;
    unsigned char birthday_month;
    unsigned char birthday_day;
    unsigned short nick_name[10];
    unsigned short nick_name_length;
    unsigned short comment[26];
    unsigned short comment_length;
} OSOwnerInfo;

void OS_GetOwnerInfo(unsigned char* dst)
{
    NVRAMConfig* src = (NVRAMConfig*)(OS_GetSystemWork()->nvramUserInfo);
    OSOwnerInfo* info = (OSOwnerInfo*)dst;

    info->language = src->ncd.option.language;
    info->favourite_colour = src->ncd.owner.favoriteColor;
    info->birthday_month = src->ncd.owner.birthday.month;
    info->birthday_day = src->ncd.owner.birthday.day;
    info->nick_name_length = src->ncd.owner.nickname.length;
    info->comment_length = src->ncd.owner.comment.length;
    MI_CpuCopy16(src->ncd.owner.nickname.str, info->nick_name, sizeof(info->nick_name));
    MI_CpuCopy16(src->ncd.owner.comment.str, info->comment, sizeof(info->comment));
}
