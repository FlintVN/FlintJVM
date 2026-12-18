
#ifndef __FLINT_ZIP_CLASS_ENTRY_CACHE_H
#define __FLINT_ZIP_CLASS_ENTRY_CACHE_H

#include "flint_default_conf.h"

#if FLINT_ZIP_CLASS_ENTRY_CACHE_ENABLED

#include <string.h>
#include "flint_dictionary.h"
#include "flint_zip_file_reader.h"

class ZipEntryDictNode : public DictNode {
private:
    ZipEntry entry;
    uint32_t hash;
    char entryName[];

    ZipEntryDictNode(ZipEntry *entry, const char *name, uint32_t nameLen) {
        this->entry = *entry;
        this->hash = Hash(name, nameLen);
        this->entryName[nameLen] = 0;
        memcpy(this->entryName, name, nameLen);
    }
public:
    uint32_t getHashKey(void) const override {
        return hash;
    }

    int32_t compareKey(const char *key, uint16_t length) const override {
        return strncmp(entryName, key, length);
    }

    int32_t compareKey(DictNode *other) const override {
        return strcmp(entryName, ((ZipEntryDictNode *)other)->entryName);
    }

    ZipEntry *getEntry(void) {
        return &entry;
    }
private:
    ZipEntryDictNode(const ZipEntryDictNode &) = delete;
    void operator=(const ZipEntryDictNode &) = delete;

    friend class ZipClassEntryCache;
};

class ZipClassEntryCache {
private:
    FDict<ZipEntryDictNode> entryCache;
public:
    ZipClassEntryCache(void);

    bool add(const char *jar);
    ZipEntry *find(const char *clsName, uint16_t length = 0xFFFF);

    void removeAll(void);

    ZipClassEntryCache(const ZipClassEntryCache &) = delete;
    void operator=(const ZipClassEntryCache &) = delete;
};

#endif /* FLINT_ZIP_CLASS_ENTRY_CACHE_ENABLED */

#endif /* __FLINT_ZIP_CLASS_ENTRY_CACHE_H */
