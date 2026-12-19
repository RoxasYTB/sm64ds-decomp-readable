#ifndef ARCHIVE_IDS_H
#define ARCHIVE_IDS_H

/* Only #defines: safe to include anywhere. */
/* gArchiveTable indices (LoadArchive). */
#define ARCHIVE_AR0 0
#define ARCHIVE_EN1 1
#define ARCHIVE_VS1 2
#define ARCHIVE_VS2 3
#define ARCHIVE_VS3 4
#define ARCHIVE_VS4 5
#define ARCHIVE_C2D 6
#define ARCHIVE_AR1 7
#define ARCHIVE_CEE 8  /* the English text */
#define ARCHIVE_CEF 9  /* French */
#define ARCHIVE_CEG 10 /* German */
#define ARCHIVE_CEI 11 /* Italian */
#define ARCHIVE_CES 12 /* Spanish */
#define ARCHIVED_FILE_ID_FIRST 0x8000 /* below: a FAT id */

#define ARCHIVE_NONE 0xbf /* dScStage_c::InitResources: a course without a VS archive */

#endif
