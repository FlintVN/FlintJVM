
#ifndef __FLINT_JAVA_OBJECT_H
#define __FLINT_JAVA_OBJECT_H

#include "flint_std.h"
#include "flint_list.h"
#include "flint_fields_data.h"

class JObject : public ListNode {
protected:
    const uint32_t size : 30;
private:
    uint32_t prot : 2;
public:
    class JClass * const type;  /* NULL if JClass */
private:
    uint32_t monitorCount;
    uintptr_t ownId;
protected:
    uint8_t data[];
public:
    const char *getTypeName(void) const;

    bool initFields(class Flint *flint, class FExec *ctx, class ClassLoader *loader);

    FieldValue *getField(class FExec *ctx, ConstField *field) const;
    FieldValue *getField(class FExec *ctx, const char *name) const;
    FieldValue *getFieldByIndex(uint32_t index) const;
    uint16_t getFieldsCount(void) const;

    void clearData(void);

    bool isArray(void) const;
    char isArrayOfPrimative(void) const;
    
    inline __attribute__((always_inline)) void clearProtected(void) {
        prot = 0;
    }

    inline __attribute__((always_inline)) void setProtected(void) {
        prot = 1;
    }

    inline __attribute__((always_inline)) uint8_t getProtected(void) const {
        return prot;
    }
protected:
    JObject(uint32_t size, class JClass *type);
    JObject(const JObject &) = delete;
    void operator=(const JObject &) = delete;

    void destroy(class Flint *flint);

    friend class Flint;
    friend class FExec;
    friend class FDbg;
};

#endif /* __FLINT_JAVA_OBJECT_H */
