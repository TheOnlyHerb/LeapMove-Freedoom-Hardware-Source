 
#ifndef LM_STORAGE_H
#define LM_STORAGE_H

#include <stddef.h>
#include <stdint.h>

typedef struct LM_StorageFile LM_StorageFile;

LM_StorageFile *LM_StorageOpen(const char *path);
int LM_StorageRead(LM_StorageFile *file, uint32_t offset,
                   void *buffer, size_t length);
void LM_StorageClose(LM_StorageFile *file);
uint32_t LM_StorageLength(LM_StorageFile *file);

#endif
