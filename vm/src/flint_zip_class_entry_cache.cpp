
#include <new>
#include <string.h>
#include "flint.h"
#include "flint_common.h"
#include "flint_system_api.h"
#include "flint_zip_class_entry_cache.h"

#if FLINT_ZIP_CLASS_ENTRY_CACHE_ENABLED

ZipClassEntryCache::ZipClassEntryCache(void) {

}

bool ZipClassEntryCache::add(const char *jar) {
    char buff[FILE_NAME_BUFF_SIZE];
    ZipFileReader zip(NULL, jar);
    if (zip.open()) {
        ZipEntry *entry;
        zip.reset();
        while ((entry = zip.nextEntry()) != NULL) {
            uint32_t len = entry->getNameLength();
            if (len <= 6)
                continue;
            if (!zip.readEntryName(buff, sizeof(buff))) {
                zip.close();
                return false;
            }
            if (strncmp(&buff[len - 6], ".class", 6) == 0) {
                ZipEntryDictNode *node = (ZipEntryDictNode *)FlintAPI::System::malloc(sizeof(ZipEntryDictNode) + (len - 6 + 1));
                if (node == NULL) {
                    zip.close();
                    return false;
                }
                new (node)ZipEntryDictNode(entry, buff, len - 6);
                entryCache.add(node);
            }
        }
        return zip.close();
    }
    return false;
}

ZipEntry *ZipClassEntryCache::find(const char *clsName, uint16_t length) {
    ZipEntryDictNode *node = entryCache.find(clsName, length);
    if (node == NULL)
        return NULL;
    return node->getEntry();
}

void ZipClassEntryCache::removeAll(void) {
    entryCache.forEach([](ZipEntryDictNode *item) { FlintAPI::System::free(item); });
    entryCache.clear();
}

#endif /* FLINT_ZIP_CLASS_ENTRY_CACHE_ENABLED */
