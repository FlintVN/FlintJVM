
#include <string.h>
#include "flint_common.h"
#include "flint_execution.h"
#include "flint_java_class.h"

typedef struct {
    FieldsData fields;
    const char *typeName;
    ClassLoader *classLoader;
} InternalData;

JClass::JClass(const char *typeName, ClassLoader *loader) : JObject(sizeof(FieldsData), NULL) {
    ((InternalData *)data)->typeName = typeName;
    ((InternalData *)data)->classLoader = loader;
}

const char *JClass::getTypeName(void) const {
    return ((InternalData *)data)->typeName;
}

ClassLoader *JClass::getClassLoader(void) const {
    return ((InternalData *)data)->classLoader;
}

char JClass::isPrimitive(const char *typeName, uint16_t length) {
    switch (Hash(typeName, length)) {
        case Hash("int"): return strncmp(typeName, "int", length) == 0 ? 'I' : 0;
        case Hash("void"): return strncmp(typeName, "void", length) == 0 ? 'V' : 0;
        case Hash("byte"): return strncmp(typeName, "byte", length) == 0 ? 'B' : 0;
        case Hash("char"): return strncmp(typeName, "char", length) == 0 ? 'C' : 0;
        case Hash("long"): return strncmp(typeName, "long", length) == 0 ? 'J' : 0;
        case Hash("float"): return strncmp(typeName, "float", length) == 0 ? 'F' : 0;
        case Hash("short"): return strncmp(typeName, "short", length) == 0 ? 'S' : 0;
        case Hash("double"): return strncmp(typeName, "double", length) == 0 ? 'D' : 0;
        case Hash("boolean"): return strncmp(typeName, "boolean", length) == 0 ? 'Z' : 0;
        default: return 0;
    }
}

bool JClass::isPrimitive(void) const {
    return getClassLoader() == NULL;
}

bool JClass::isArray(void) const {
    const char *typeName = getTypeName();
    return typeName[0] == '[';
}

JClass *JClass::getNestHost(FExec *ctx) {
    if (isArray() || isPrimitive()) return this;
    return getClassLoader()->getNestHost(ctx);
}

uint16_t JClass::getNestMembersCount(void) const {
    return getClassLoader()->getNestMembersCount();
}

JClass *JClass::getNestMember(FExec *ctx, uint16_t index) {
    return getClassLoader()->getNestMember(ctx, index);
}

uint8_t JClass::componentSize() const {
    const char *typeName = getTypeName();
    if (typeName[0] != '[')
        return 0;
    switch (typeName[1]) {
        case 'Z':
        case 'B':
            return 1;
        case 'C':
        case 'S':
            return 2;
        case 'J':
        case 'D':
            return 8;
        case 'L':
        case '[':
            return sizeof(JObject *);
        default:
            return 4;
    }
}

uint32_t JClass::size(void) {
    return sizeof(JClass) + sizeof(InternalData);
}
