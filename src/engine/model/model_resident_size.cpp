#include "engine/model/model_file.h"

int model_file_get_kept_size(const BMDFile *file)
{
    return file->kept_size;
}
