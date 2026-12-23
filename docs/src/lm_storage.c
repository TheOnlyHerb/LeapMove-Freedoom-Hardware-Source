#include "lm_storage.h"

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

struct LM_StorageFile {
    FILE *stream;
    uint32_t length;
};

LM_StorageFile *LM_StorageOpen(const char *path)
{
    FILE *stream;
    long length;
    LM_StorageFile *file;

    stream = fopen(path, "rb");
    if (stream == NULL)
        return NULL;

    if (fseek(stream, 0, SEEK_END) != 0) {
        fclose(stream);
        return NULL;
    }

    length = ftell(stream);
    if (length < 0 || (unsigned long) length > UINT32_MAX) {
        fclose(stream);
        return NULL;
    }

    if (fseek(stream, 0, SEEK_SET) != 0) {
        fclose(stream);
        return NULL;
    }

    file = malloc(sizeof(*file));
    if (file == NULL) {
        fclose(stream);
        return NULL;
    }

    file->stream = stream;
    file->length = (uint32_t) length;
    return file;
}

int LM_StorageRead(LM_StorageFile *file, uint32_t offset,
                   void *buffer, size_t length)
{
    if (file == NULL || buffer == NULL ||
        offset > file->length ||
        length > (size_t)(file->length - offset))
        return -1;

    if (fseek(file->stream, (long) offset, SEEK_SET) != 0)
        return -1;

    return fread(buffer, 1, length, file->stream) == length ? 0 : -1;
}

void LM_StorageClose(LM_StorageFile *file)
{
    if (file == NULL)
        return;

    fclose(file->stream);
    free(file);
}

uint32_t LM_StorageLength(LM_StorageFile *file)
{
    return file != NULL ? file->length : 0;
}