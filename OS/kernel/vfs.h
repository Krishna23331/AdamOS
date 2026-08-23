#ifndef VFS_H
#define VFS_H

#include "types.h"

#define MAX_FILES 32
#define MAX_FILENAME 64
#define MAX_FILE_SIZE 4096

typedef struct {
    char name[MAX_FILENAME];
    char path[MAX_FILENAME];
    uint8_t *data;
    size_t size;
    size_t capacity;
    bool is_directory;
    bool is_readonly;
} vfs_node_t;

void vfs_init(void);
bool vfs_create(const char *path, const uint8_t *content, size_t size, bool readonly);
bool vfs_write(const char *path, const uint8_t *content, size_t size);
int  vfs_read(const char *path, uint8_t *buffer, size_t max_size);
bool vfs_delete(const char *path);
bool vfs_exists(const char *path);
vfs_node_t *vfs_get_node(const char *path);
vfs_node_t *vfs_get_by_index(size_t index);
size_t vfs_get_count(void);

#endif /* VFS_H */
