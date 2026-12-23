#include <stdlib.h>

#include "w_file.h"
#include "lm_storage.h"

typedef struct {
    wad_file_t wad;
    LM_StorageFile *storage;
} leapmove_wad_file_t;

static wad_file_t *LM_WAD_Open(char *path);
static void LM_WAD_Close(wad_file_t *wad);
static size_t LM_WAD_Read(wad_file_t *wad,
                          unsigned int offset,
                          void *buffer,
                          size_t length);

wad_file_class_t leapmove_wad_file = {
    LM_WAD_Open,
    LM_WAD_Close,
    LM_WAD_Read
};

static wad_file_t *LM_WAD_Open(char *path)
{
    leapmove_wad_file_t *file;

    file = malloc(sizeof(*file));
    if (file == NULL)
        return NULL;

    file->storage = LM_StorageOpen(path);

    if (file->storage == NULL) {
        free(file);
        return NULL;
    }

    file->wad.file_class = &leapmove_wad_file;
    file->wad.mapped = NULL;
    file->wad.length = LM_StorageLength(file->storage);

    return &file->wad;
}

static void LM_WAD_Close(wad_file_t *wad)
{
    leapmove_wad_file_t *file;

    if (wad == NULL)
        return;

    file = (leapmove_wad_file_t *) wad;

    LM_StorageClose(file->storage);
    free(file);
}

static size_t LM_WAD_Read(wad_file_t *wad,
                          unsigned int offset,
                          void *buffer,
                          size_t length)
{
    leapmove_wad_file_t *file;

    if (wad == NULL)
        return 0;

    file = (leapmove_wad_file_t *) wad;

    if (LM_StorageRead(file->storage, offset, buffer, length) != 0)
        return 0;

    return length;
}