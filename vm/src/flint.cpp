
#include <new>
#include <string.h>
#include <stdlib.h>
#include "flint.h"
#include "flint_utf8.h"
#include "flint_system_api.h"
#include "flint_fields_data.h"
#include "flint_file_reader.h"
#include "flint_zip_file_reader.h"

alignas(4) static const char outOfMemoryErrorTypeName[] = "java/lang/OutOfMemoryError";

#if FLINT_ZIP_CLASS_ENTRY_CACHE_ENABLED
static ZipClassEntryCache systemEntryCache;
#endif /* FLINT_ZIP_CLASS_ENTRY_CACHE_ENABLED */

static uint32_t getDimensions(const char *typeName) {
    const char *text = typeName;
    while (*text == '[') text++;
    return (uint32_t)(text - typeName);
}

static bool isPrimitiveTypes(const char *typeName) {
    if (typeName[1] == 0) switch (typeName[0]) {
        case 'Z':
        case 'C':
        case 'F':
        case 'D':
        case 'B':
        case 'S':
        case 'I':
        case 'J':
        case 'V': return true;
        default:  return false;
    }
    return false;
}

static int32_t compareArrayClassName(const char *clsName, uint32_t dimensions, const char *arrayClsName) {
    for (uint8_t i = 0; i < dimensions; i++)
        if ('[' != arrayClsName[i]) return (uint8_t)'[' - (uint8_t)arrayClsName[i];
    arrayClsName += dimensions;
    bool isObjectType = !isPrimitiveTypes(clsName) && clsName[0] != '[';
    if (isObjectType) {
        if ('L' != *arrayClsName) return (uint8_t)'L' - (uint8_t)*arrayClsName;
        arrayClsName++;
    }
    while (*clsName && *arrayClsName) {
        if (*clsName != *arrayClsName) return (uint8_t)*clsName - (uint8_t)*arrayClsName;
        clsName++;
        arrayClsName++;
    }
    if (isObjectType) if (*clsName == 0) return (uint8_t)';' - (uint8_t)*arrayClsName;
    return 0;
}

bool Flint::init(void) {
#if FLINT_ZIP_CLASS_ENTRY_CACHE_ENABLED
    for (uint32_t i = 0; true; i++) {
        const char *clsPath = FlintAPI::System::getClassPath(i);
        if (clsPath == NULL) break;
        if (!systemEntryCache.add(clsPath)) return false;
    }
#endif /* FLINT_ZIP_CLASS_ENTRY_CACHE_ENABLED */
    return true;
}

#if FLINT_ZIP_CLASS_ENTRY_CACHE_ENABLED
Flint::Flint(void) : flintLock(), programEntryCache(), loaders(), classes(), utf8s(), constStr(), execs(), objs(), globalObjs(), shutdownHook() {
#else
Flint::Flint(void) : flintLock(), loaders(), classes(), utf8s(), constStr(), execs(), objs(), globalObjs(), shutdownHook() {
#endif
    this->dbg = NULL;
    this->cwd = NULL;
    this->program = NULL;

    this->classOfClass = NULL;
    this->classOfObject = NULL;
    this->classOfString = NULL;
    this->classOfCloneable = NULL;
    this->classOfSerializable = NULL;
    for (uint8_t i = 0; i < LENGTH(classOfPrimArray); i++)
        this->classOfPrimArray[i] = NULL;

    this->heapCount = 0;
    this->objectCountToGc = 0;
    this->heapStart = (void *)0xFFFFFFFF;
    this->headEnd = (void *)0x00;

    this->exitCode = 0;
    this->termCb = NULL;
}

void Flint::updateHeapRegion(void *p) {
    if (p < heapStart)
        heapStart = p;
    if (p > headEnd)
        headEnd = p;
}

void Flint::resetHeapRegion(void) {
    heapStart = (void *)UINTPTR_MAX;
    headEnd = (void *)0x00;
}

bool Flint::isHeapPointer(void *p) {
    return (((uintptr_t)p & 0x03) == 0) && (heapStart <= p) && (p <= headEnd);
}

JObject *Flint::allocObject(FExec *ctx, uint32_t size) {
    if (++objectCountToGc >= OBJECT_COUNT_TO_GC)
        gc();
    return (JObject *)malloc(ctx, size);
}

void *Flint::malloc(FExec *ctx, uint32_t size) {
    void *p = FlintAPI::System::malloc(size);
    if (p == NULL) {
        gc();
        p = FlintAPI::System::malloc(size);
    }
    if (p == NULL) {
        if (ctx != NULL) {
            JClass *excpCls = ctx->getFlint()->findClass(NULL, outOfMemoryErrorTypeName);
            if (excpCls != NULL)
                ctx->throwNew(excpCls);
            else
                ctx->excp = (JThrowable *)((uintptr_t)outOfMemoryErrorTypeName | 0x01);
        }
    }
    else {
        updateHeapRegion(p);
        heapCount++;
    }
    return p;
}

void *Flint::realloc(FExec *ctx, void *p, uint32_t size) {
    p = FlintAPI::System::realloc(p, size);
    if (p == NULL) {
        gc();
        p = FlintAPI::System::malloc(size);
    }
    if (p == NULL) {
        if (ctx != NULL) {
            JClass *excpCls = ctx->getFlint()->findClass(NULL, outOfMemoryErrorTypeName);
            if (excpCls != NULL)
                ctx->throwNew(excpCls);
            else
                ctx->excp = (JThrowable *)((uintptr_t)outOfMemoryErrorTypeName | 0x01);
        }
    }
    else
        updateHeapRegion(p);
    return p;
}

void Flint::free(void *p) {
    FlintAPI::System::free(p);
    heapCount--;
}

void Flint::lock(void) {
    flintLock.lock();
}

void Flint::unlock(void) {
    flintLock.unlock();
}

FDbg *Flint::getDebugger(void) {
    return Flint::dbg;
}

void Flint::setDebugger(FDbg *dbg) {
    Flint::dbg = dbg;
}

void Flint::consoleWrite(uint8_t *utf8, uint32_t length) {
    if (dbg)
        dbg->consoleWrite(utf8, length);
    else
        FlintAPI::System::consoleWrite(utf8, length);
}

void Flint::print(int64_t num) {
    uint8_t buff[22] = {0};
    int8_t index = sizeof(buff) - 1;
    bool isNagative = num < 0;
    do {
        buff[--index] = (num % 10) + '0';
        num /= 10;
    } while (num);
    if (isNagative)
        buff[--index] = '-';
    consoleWrite(&buff[index], sizeof(buff) - index - 1);
}

void Flint::print(const char *ascii) {
    consoleWrite((uint8_t *)ascii, strlen(ascii));
}

void Flint::print(JString *str) {
    if (str == NULL) return;
    char buff[16];
    uint32_t length = str->getLength();
    uint32_t count = 0;
    for (uint32_t i = 0; i < length; i++) {
        uint16_t c = str->getCharAt(i);
        if ((count + Utf8EncodeSize(c)) > sizeof(buff)) {
            consoleWrite((uint8_t *)buff, count);
            count = 0;
        }
        count += Utf8EncodeOneChar(c, &buff[count]);
    }
    if (count)
        consoleWrite((uint8_t *)buff, count);
}

void Flint::println(void) {
    consoleWrite((uint8_t *)"\n", 1);
}

void Flint::println(int64_t num) {
    print(num);
    println();
}

void Flint::println(const char *ascii) {
    print(ascii);
    println();
}

void Flint::println(JString *str) {
    print(str);
    println();
}

const char *Flint::getCwd(void) {
    return cwd;
}

void Flint::setCwd(const char *path) {
    cwd = path;
}

bool Flint::setProgram(const char *jarPath, uint16_t length) {
    if (jarPath == NULL) return false;
    if (Flint::isRunning()) return false;
    program = Flint::getUtf8(NULL, jarPath, length);
    if (program == NULL) return false;
#if FLINT_ZIP_CLASS_ENTRY_CACHE_ENABLED
    programEntryCache.removeAll();
    return programEntryCache.add(program);
#else
    return true;
#endif /* FLINT_ZIP_CLASS_ENTRY_CACHE_ENABLED */
}

const char *Flint::getProgram(void) {
    return program;
}

char Flint::getPathSeparator(void) {
#ifdef _WIN32
    return '\\';
#else
    return '/';
#endif
}

uint16_t Flint::isAbsolutePath(const char *path, uint16_t length) {
#ifdef _WIN32
    if (length < 3) return 0;
    if (!(('a' <= path[0] && path[0] <= 'z') || ('A' <= path[0] && path[0] <= 'Z'))) return 0;
    if (path[1] != ':') return 0;
    if (path[2] != getPathSeparator()) return 0;
    return 3;
#else
    return ((length > 0) && (path[0] == getPathSeparator())) ? 1 : 0;
#endif
}

static int16_t append(char *buff, int32_t index, uint16_t buffSize, const char *str, uint16_t len = 0xFFFF) {
    if (index >= buffSize) return -1;
    while (*str && len--) {
        buff[index++] = *str++;
        if (index >= buffSize) return -1;
    }
    buff[index] = 0;
    return index;
}

int16_t Flint::resolvePath(const char *path, uint16_t length, char *buff, uint16_t buffSize) {
    int16_t index = 0;
    if (!isAbsolutePath(path, length)) {
        const char *cwd = Flint::getCwd();
        if (cwd != NULL) {
            if (index = append(buff, index, buffSize, cwd); index == -1) return -1;
            char separatorChar = getPathSeparator();
            if (buff[index - 1] != separatorChar) {
                if (index >= buffSize) return -1;
                buff[index++] = separatorChar;
            }
        }
    }
    return append(buff, index, buffSize, path, length);
}

const char *Flint::getUtf8(FExec *ctx, const char *utf8, uint16_t length) {
    lock();

    Utf8DictNode *utf8Node = utf8s.find(utf8, length);
    if (utf8Node != NULL) { unlock(); return utf8Node->getValue(); }

    uint16_t len = strnlen(utf8, length);

    utf8Node = (Utf8DictNode *)Flint::malloc(ctx, sizeof(Utf8DictNode) + len + 1);
    if (utf8Node == NULL) { unlock(); return NULL; }
    new (utf8Node)Utf8DictNode(utf8, len);
    utf8s.add(utf8Node);

    unlock();
    return utf8Node->getValue();
}

const char *Flint::getArrayClassName(FExec *ctx, const char *clsName, uint8_t dimensions) {
    lock();

    uint32_t hash = 0;
    bool isObjectType = !isPrimitiveTypes(clsName) && clsName[0] != '[';
    Utf8DictNode *utf8Node = NULL;
    do {
        if (utf8s.root == NULL) break;
        for (uint8_t i = 0; i < dimensions; i++) hash = Hash("[", 1, hash);
        if (isObjectType) hash = Hash("L", 1, hash);
        hash = Hash(clsName, 0xFFFF, hash);
        if (isObjectType) hash = Hash(";", 1, hash);
        Utf8DictNode *node = (Utf8DictNode *)utf8s.root;
        while (node) {
            int32_t cmp = hash - node->getHashKey();
            if (cmp == 0) cmp = compareArrayClassName(clsName, dimensions, node->value);
            if (cmp == 0) { utf8Node = node; break; }
            else if (cmp < 0) node = (Utf8DictNode *)node->left;
            else node = (Utf8DictNode *)node->right;
        }
    } while (false);
    if (utf8Node != NULL) { unlock(); return utf8Node->getValue(); }

    uint32_t len = strlen(clsName);
    utf8Node = (Utf8DictNode *)Flint::malloc(ctx, sizeof(Utf8DictNode) + dimensions + len + 1 + (isObjectType ? 2 : 0));
    if (utf8Node == NULL) { unlock(); return NULL; }
    new (utf8Node)Utf8DictNode();
    utf8Node->hash = hash;
    char *txt = utf8Node->value;
    while (dimensions--) *txt++ = '[';
    if (isObjectType) *txt++ = 'L';
    while (*clsName) *txt++ = *clsName++;
    if (isObjectType) *txt++ = ';';
    *txt = 0;
    utf8s.add(utf8Node);

    unlock();
    return utf8Node->getValue();
}

bool Flint::isInstanceof(FExec *ctx, JObject *obj, JClass *type) {
    if (obj == NULL) return false;
    JClass *objType = (obj->type != NULL) ? obj->type : getClassOfClass(ctx);
    return isAssignableFrom(ctx, objType, type);
}

bool Flint::isAssignableFromInterface(FExec *ctx, JClass *fromType, JClass *toIfType) {
    while (fromType != NULL) {
        ClassLoader *loader = fromType->getClassLoader();
        uint16_t ifCount = loader->getInterfacesCount();

        for (uint32_t i = 0; i < ifCount; i++) {
            JClass *iface = loader->getInterface(ctx, i);
            if (iface == NULL) return false;
            if (iface == toIfType) return true;
            if (isAssignableFromInterface(ctx, iface, toIfType)) return true;
        }

        fromType = loader->getSuperClass(ctx);
    }
    return false;
}

bool Flint::findAndOpenClassFile(FExec *ctx, const char *clsName, uint16_t length, FileReader *reader) {
    if (length == 0xFFFF) length = strlen(clsName);
#if FLINT_ZIP_CLASS_ENTRY_CACHE_ENABLED
    ZipEntry *entry = systemEntryCache.find(clsName, length);
    if (entry != NULL) {
        ZipFileReader zip(ctx, entry->getZipFilePath());
        if (zip.open()) {
            if (zip.openEntry(entry)) {
                memcpy(reader, &zip, sizeof(FileReader));
                return true;
            }
            zip.close();
        }
    }
    entry = programEntryCache.find(clsName, length);
    if (entry != NULL) {
        ZipFileReader zip(ctx, entry->getZipFilePath());
        if (zip.open()) {
            if (zip.openEntry(entry)) {
                memcpy(reader, &zip, sizeof(FileReader));
                return true;
            }
            zip.close();
        }
    }
#else
    const char *jar;
    for (uint32_t i = 0; true; i++) {
        jar = FlintAPI::System::getClassPath(i);
        if (jar == NULL) break;
        ZipFileReader zip(ctx, jar);
        if (zip.open()) {
            if (zip.openClassFileEntry(clsName, length)) {
                memcpy((void *)reader, (const void *)&zip, sizeof(FileReader));
                return true;
            }
            zip.close();
        }
    }
    jar = getProgram();
    if (jar != NULL) {
        ZipFileReader zip(ctx, jar);
        if (zip.open()) {
            if (zip.openClassFileEntry(clsName, length)) {
                memcpy((void *)reader, (const void *)&zip, sizeof(FileReader));
                return true;
            }
            zip.close();
        }
    }
#endif
    return false;
}

static JClass *getBaseCompType(Flint *flint, FExec *ctx, JClass *arrayType) {
    const char *name = arrayType->getTypeName();
    uint32_t len = 0;
    while (*name == '[') name++;
    if (*name == 'L') name++;
    while (name[len] && name[len] != ';') len++;
    if (len == 1) switch (*name) {
        case 'Z': return flint->getPrimitiveClass(ctx, "boolean");
        case 'C': return flint->getPrimitiveClass(ctx, "char");
        case 'F': return flint->getPrimitiveClass(ctx, "float");
        case 'D': return flint->getPrimitiveClass(ctx, "double");
        case 'B': return flint->getPrimitiveClass(ctx, "byte");
        case 'S': return flint->getPrimitiveClass(ctx, "short");
        case 'I': return flint->getPrimitiveClass(ctx, "int");
        case 'J': return flint->getPrimitiveClass(ctx, "long");
        case 'V': return flint->getPrimitiveClass(ctx, "void");
        default: break;
    }
    return flint->findClass(ctx, name, len);
}

bool Flint::isAssignableFrom(FExec *ctx, JClass *fromType, JClass *toType) {
    if (fromType == toType) return true;

    uint8_t dim1 = getDimensions(fromType->getTypeName());
    uint8_t dim2 = getDimensions(toType->getTypeName());

    if (dim1 > 0) {
        fromType = getBaseCompType(this, ctx, fromType);
        if (fromType == NULL) return false;
    }
    if (dim2 > 0) {
        toType = getBaseCompType(this, ctx, toType);
        if (toType == NULL) return false;
    }

    if (dim1 > 0 && dim1 >= dim2) {
        if ((dim1 > dim2) || !fromType->isPrimitive()) {
            JClass *tmp;
            if ((tmp = getClassOfObject(ctx)) == NULL) return false;
            if (toType == tmp) return true;

            if ((tmp = getClassOfCloneable(ctx)) == NULL) return false;
            if (toType == tmp) return true;

            if ((tmp = getClassOfSerializable(ctx)) == NULL) return false;
            if (toType == tmp) return true;
        }
        else
            return false;
    }
    if (dim1 != dim2) return false;

    if (fromType->isPrimitive() || toType->isPrimitive())
        return fromType == toType;

    if (toType->getClassLoader()->getAccessFlag() & CLASS_INTERFACE)
        return isAssignableFromInterface(ctx, fromType, toType);
    else {
        while (fromType != NULL) {
            fromType = fromType->getClassLoader()->getSuperClass(ctx);
            if (fromType == toType) return true;
        }
        return false;
    }
}

FExec *Flint::newExecution(FExec *ctx, JThread *owner, uint32_t stackSize) {
    if (owner != NULL && owner->getStackSize() >= 64)
        stackSize = owner->getStackSize();

    FExec *newExec = (FExec *)Flint::malloc(ctx, sizeof(FExec) + stackSize);
    if (newExec == NULL) return NULL;

    if (owner == NULL) {
        owner = (JThread *)newObject(ctx, findClass(ctx, "java/lang/Thread"));
        if (owner == NULL) {
            Flint::free(newExec);
            return NULL;
        }
        owner->setPriority(5);
    }
    owner->setHandle(NULL);
    owner->clearInterrupt();
    owner->setStackSize(stackSize);

    new (newExec)FExec(this, owner, stackSize);
    lock();
    execs.add(newExec);
    unlock();
    return newExec;
}

void Flint::freeExecution(FExec *exec) {
    bool isDaemon = exec->getOwnerThread()->isDaemon();
    lock();

    exec->getOwnerThread()->setHandle(NULL);
    execs.remove(exec);
    Flint::free(exec);

    if (isDaemon == false) {
        bool hasNoneDaemon = false;
        for (ListNode *node = execs.root; node != NULL; node = node->next) {
            if (((FExec *)node)->getOwnerThread()->isDaemon() == false) {
                hasNoneDaemon = true;
                break;
            }
        }
        if (!hasNoneDaemon) terminateRequest();
    }

    unlock();

    if (termCb != NULL && !isRunning()) {
        if (dbg == NULL || !dbg->restartRequested())
            termCb(this);
    }
}

JObject *Flint::newObject(FExec *ctx, JClass *type) {
    if (type == NULL) return NULL;
    JObject *newObj = allocObject(ctx, sizeof(JObject) + sizeof(FieldsData));
    if (newObj == NULL) return NULL;
    new (newObj)JObject(sizeof(FieldsData), type);

    if (newObj->initFields(this, ctx, type->getClassLoader()) == false) { Flint::free(newObj); return NULL; }

    lock();
    objs.add(newObj);
    unlock();

    return newObj;
}

JObject *Flint::newArray(FExec *ctx, JClass *type, uint32_t count) {
    if (type == NULL) return NULL;
    uint8_t compSz = type->componentSize();
    if (compSz == 0) {
        if (ctx != NULL)
            ctx->throwNew(ctx->getFlint()->findClass(ctx, "java/lang/IllegalArgumentException"));
        return NULL;
    }
    JObject *newObj = allocObject(ctx, sizeof(JObject) + compSz * count);
    if (newObj == NULL) return NULL;
    new (newObj)JObject(compSz * count, type);
    newObj->clearData();

    lock();
    objs.add(newObj);
    unlock();

    return newObj;
}

JObject *Flint::newMultiArray(FExec *ctx, JClass *type, int32_t *counts, uint8_t depth) {
    JObject *array = newArray(ctx, type, *counts);
    if (array == NULL) return NULL;
    const char *compTypeName = &type->getTypeName()[1];
    depth--;
    if (compTypeName[0] == '[' && depth > 0) {
        uint32_t length = *counts;
        JObject **objData = ((JObjectArray *)array)->getData();
        JClass *compType = Flint::findClass(ctx, compTypeName);
        if (compType == NULL) { freeObject(array); return NULL; }
        counts++;
        for (uint32_t i = 0; i < length; i++) {
            JObject *tmp = newMultiArray(ctx, compType, counts, depth);
            if (tmp == NULL) {
                while (i-- > 0) freeObject(objData[i]);
                freeObject(array);
                return NULL;
            }
            objData[i] = tmp;
        }
    }
    return array;
}

JObject *Flint::newMultiArray(FExec *ctx, JClass *type, intptr_t *counts, uint8_t depth) {
    JObject *array = newArray(ctx, type, *counts);
    if (array == NULL) return NULL;
    const char *compTypeName = &type->getTypeName()[1];
    depth--;
    if (compTypeName[0] == '[' && depth > 0) {
        uint32_t length = *counts;
        JObject **objData = ((JObjectArray *)array)->getData();
        JClass *compType = Flint::findClass(ctx, compTypeName);
        if (compType == NULL) { freeObject(array); return NULL; }
        counts++;
        for (uint32_t i = 0; i < length; i++) {
            JObject *tmp = newMultiArray(ctx, compType, counts, depth);
            if (tmp == NULL) {
                while (i-- > 0) freeObject(objData[i]);
                freeObject(array);
                return NULL;
            }
            objData[i] = tmp;
        }
    }
    return array;
}

JString *Flint::newString(FExec *ctx, const char *utf8) {
    JString *str = (JString *)newObject(ctx, getClassOfString(ctx));
    if (str == NULL) return NULL;
    str->setUtf8(this, ctx, utf8);
    return str;
}

JString *Flint::newAscii(FExec *ctx, const char *format, ...) {
    va_list args;
    va_start(args, format);
    JString *str = newAscii(ctx, format, args);
    va_end(args);
    return str;
}

JString *Flint::newAscii(FExec *ctx, const char *format, va_list args) {
    JString *str = (JString *)newObject(ctx, getClassOfString(ctx));
    if (str == NULL) return NULL;
    str->setAscii(this, ctx, format, args);
    return str;
}

static bool verifyComponentType(Flint *flint, FExec *ctx, const char *clsName, uint16_t length) {
    uint16_t start = 0;
    while (start < length && clsName[start] == '[') start++;
    uint16_t end = start;
    while (end < length && clsName[end]) end++;
    int32_t len = end - start;
    bool isVaild = true;
    if (clsName[start] == 'L') {
        start++;
        if (clsName[end - 1] == ';') end--;
        else isVaild = false;
        if (isVaild == true) {
            len = end - start;
            if (len <= 0) isVaild = false;
            /* findLoader checked ClassNotFoundException can return immediately if error */
            else if (flint->findLoader(ctx, &clsName[start], len) == NULL) return false;
        }
    }
    else if (len == 1) {
        switch (clsName[start]) {
            case 'Z':
            case 'C':
            case 'F':
            case 'D':
            case 'B':
            case 'S':
            case 'I':
            case 'J':
            case 'V':
                break;
            default:
                isVaild = false;
        }
    }
    else isVaild = false;
    if (isVaild == false) {
        if (ctx != NULL) {
            JClass *excpCls = ctx->findClass("java/lang/ClassNotFoundException");
            ctx->throwNew(excpCls, "%.*s", length, clsName);
        }
    }
    return isVaild;
}

JClass *Flint::newClass(FExec *ctx, const char *clsName, uint16_t length, uint8_t flag) {
    ClassLoader *loader = NULL;
    if (!(flag & 0x01)) {        /* Check primitive flag - if not primitive type */
        if (clsName[0] == '[') {
            if (flag & 0x02)     /* Check verify component type name flag */
                if (verifyComponentType(this, ctx, clsName, length) == false) return NULL;
            loader = findLoader(ctx, "java/lang/Object");
        }
        else
            loader = findLoader(ctx, clsName, length);
        if (loader == NULL) return NULL;
    }

    JClass *clsOfCls = getClassOfClass(ctx);
    if (clsOfCls == NULL) return NULL;
    ClassLoader *jClsLoader = clsOfCls->getClassLoader();
    if (jClsLoader == NULL) return NULL;

    JClass *cls = (JClass *)allocObject(ctx, JClass::size());
    if (cls == NULL) return NULL;
    /* Make sure clsName string is managed */
    clsName = ((flag & 0x01) || clsName[0] == '[') ? getUtf8(ctx, clsName, length) : loader->getName();
    if (clsName == NULL) return NULL;
    new (cls)JClass(clsName, loader);

    if (cls->initFields(this, ctx, jClsLoader) == false) { Flint::free(cls); return NULL; }

    globalObjs.add(cls);
    cls->clearProtected();
    return cls;
}

JClass *Flint::newClassOfArray(FExec *ctx, const char *clsName, uint8_t dimensions) {
    clsName = getArrayClassName(ctx, clsName, dimensions);
    if (clsName == NULL) return NULL;
    return newClass(ctx, clsName);
}

JClass *Flint::newClassOfClass(FExec *ctx) {
    ClassLoader *jClsLoader = findLoader(ctx, "java/lang/Class");
    if (jClsLoader == NULL) return NULL;

    JClass *cls = (JClass *)allocObject(ctx, JClass::size());
    if (cls == NULL) return NULL;
    new (cls)JClass(jClsLoader->getName(), jClsLoader);

    if (cls->initFields(this, ctx, jClsLoader) == false) { Flint::free(cls); return NULL; }

    globalObjs.add(cls);
    return cls;
}

ClassLoader *Flint::findLoader(FExec *ctx, const char *clsName, uint16_t length) {
    lock();
    ClassLoader *loader = loaders.find(clsName, length);
    if (loader == NULL) {
        FileReader reader;
        loader = findAndOpenClassFile(ctx, clsName, length, &reader) ? ClassLoader::load(this, ctx, &reader) : NULL;
        if (loader == NULL) {
            unlock();
            if (ctx != NULL) {
                JClass *excpCls = ctx->getFlint()->findClass(NULL, "java/lang/ClassNotFoundException");
                if (excpCls == NULL) {
                    alignas(4) static const char *errMsg = "Cannot load java/lang/ClassNotFoundException";
                    ctx->excp = (JThrowable *)((uintptr_t)errMsg | 0x01);
                }
                else
                    ctx->throwNew(excpCls, "%.*s", length, clsName);
            }
            return NULL;
        }
        loaders.add(loader);
    }
    unlock();
    return loader;
}

JClass *Flint::findClass(FExec *ctx, const char *clsName, uint16_t length, bool verify) {
    lock();

    JClassDictNode *clsNode = classes.find(clsName, length);
    if (clsNode != NULL) { unlock(); return clsNode->getClass(); }

    JClass *newCls = newClass(ctx, clsName, length, verify ? 0x02 : 0x00);
    if (newCls == NULL) { unlock(); return NULL; }

    clsNode = (JClassDictNode *)Flint::malloc(ctx, sizeof(JClassDictNode));
    if (clsNode == NULL) { unlock(); freeObject(newCls); return NULL; }
    new (clsNode)JClassDictNode(newCls);
    classes.add(clsNode);

    unlock();
    return newCls;
}

JClass *Flint::findClassOfArray(FExec *ctx, const char *clsName, uint8_t dimensions) {
    lock();

    JClassDictNode *clsNode = NULL;
    do {
        if (classes.root == NULL) break;
        uint32_t hash = 0;
        bool isObjectType = !isPrimitiveTypes(clsName) && clsName[0] != '[';
        for (uint8_t i = 0; i < dimensions; i++) hash = Hash("[", 1, hash);
        if (isObjectType) hash = Hash("L", 1, hash);
        hash = Hash(clsName, 0xFFFF, hash);
        if (isObjectType) hash = Hash(";", 1, hash);
        JClassDictNode *node = (JClassDictNode *)classes.root;
        while (node) {
            int32_t cmp = hash - node->getHashKey();
            if (cmp == 0) cmp = compareArrayClassName(clsName, dimensions, node->cls->getTypeName());
            if (cmp == 0) { clsNode = node; break; }
            else if (cmp < 0) node = (JClassDictNode *)node->left;
            else node = (JClassDictNode *)node->right;
        }
    } while (false);
    if (clsNode != NULL) { unlock(); return clsNode->getClass(); }

    JClass *newCls = newClassOfArray(ctx, clsName, dimensions);
    if (newCls == NULL) { unlock(); return NULL; }

    clsNode = (JClassDictNode *)Flint::malloc(ctx, sizeof(JClassDictNode));
    if (clsNode == NULL) { unlock(); freeObject(newCls); return NULL; }
    new (clsNode)JClassDictNode(newCls);
    classes.add(clsNode);

    unlock();
    return newCls;
}

JClass *Flint::getPrimitiveClass(FExec *ctx, const char *name, uint16_t length) {
    if (JClass::isPrimitive(name, length) == 0) {
        if (ctx != NULL) {
            JClass *excpCls = ctx->findClass("java/lang/IllegalArgumentException");
            ctx->throwNew(excpCls, "primitive type name is invalid");
        }
    }
    lock();

    JClassDictNode *clsNode = classes.find(name, length);
    if (clsNode != NULL) { unlock(); return clsNode->getClass(); }

    JClass *newCls = newClass(ctx, name, length, 0x01);
    if (newCls == NULL) { unlock(); return NULL; }

    clsNode = (JClassDictNode *)Flint::malloc(ctx, sizeof(JClassDictNode));
    if (clsNode == NULL) { unlock(); freeObject(newCls); return NULL; }
    new (clsNode)JClassDictNode(newCls);
    classes.add(clsNode);

    unlock();
    return newCls;
}

JClass *Flint::getClassOfClass(FExec *ctx) {
    if (classOfClass != NULL) return classOfClass;

    /* Reimplement JClass creation instead of using findClass or newClass to avoid infinite recursion */
    do {
        lock();

        if (classOfClass != NULL) { unlock(); break; }

        JClassDictNode *clsNode = classes.find("java/lang/Class");
        if (clsNode != NULL) { unlock(); classOfClass = clsNode->getClass(); break; }

        JClass *newCls = newClassOfClass(ctx);
        if (newCls == NULL) { unlock(); break; }

        clsNode = (JClassDictNode *)Flint::malloc(ctx, sizeof(JClassDictNode));
        if (clsNode == NULL) { unlock(); freeObject(newCls); break; }
        new (clsNode)JClassDictNode(newCls);
        classes.add(clsNode);

        unlock();
        classOfClass = newCls;
    } while (false);

    return classOfClass;
}

JClass *Flint::getClassOfObject(FExec *ctx) {
    if (classOfObject != NULL) return classOfObject;

    lock();
    if (classOfObject != NULL) { unlock(); return classOfObject; }
    classOfObject = findClass(ctx, "java/lang/Object");
    unlock();

    return classOfObject;
}

JClass *Flint::getClassOfString(FExec *ctx) {
    if (classOfString != NULL) return classOfString;

    lock();
    if (classOfString != NULL) { unlock(); return classOfString; }
    classOfString = findClass(ctx, "java/lang/String");
    unlock();

    return classOfString;
}

JClass *Flint::getClassOfCloneable(FExec *ctx) {
    if (classOfCloneable != NULL) return classOfCloneable;

    lock();
    if (classOfCloneable != NULL) { unlock(); return classOfCloneable; }
    classOfCloneable = findClass(ctx, "java/lang/Cloneable");
    unlock();

    return classOfCloneable;
}

JClass *Flint::getClassOfSerializable(FExec *ctx) {
    if (classOfSerializable != NULL) return classOfSerializable;

    lock();
    if (classOfSerializable != NULL) { unlock(); return classOfSerializable; }
    classOfSerializable = findClass(ctx, "java/io/Serializable");
    unlock();

    return classOfSerializable;
}

JClass *Flint::getClassOfPrimArray(FExec *ctx, uint8_t atype) {
    static constexpr const char *primArrayTypeName[] = {"[Z", "[C", "[F", "[D", "[B", "[S", "[I", "[J"};
    uint8_t index = atype - 4;
    if (classOfPrimArray[index] != NULL) return classOfPrimArray[index];

    lock();
    if (classOfPrimArray[index] != NULL) { unlock(); return classOfPrimArray[index]; }
    classOfPrimArray[index] = findClass(ctx, primArrayTypeName[index]);
    unlock();

    return classOfPrimArray[index];
}

MethodInfo *Flint::findMethod(FExec *ctx, JClass *cls, ConstNameAndType *nameAndType) {
    if (cls == NULL) return NULL;
    ClassLoader *loader = cls->getClassLoader();
    while (loader != NULL) {
        MethodInfo *mtInfo = loader->getMethodInfo(ctx, nameAndType);
        if (mtInfo != NULL) return mtInfo;
        if (ctx != NULL && ctx->excp != NULL) return NULL;
        JClass *super = loader->getSuperClass(ctx);
        if (super == NULL) break;
        loader = super->getClassLoader();
    }
    if (ctx != NULL && !ctx->hasException())
        ctx->throwNew(ctx->findClass("java/lang/NoSuchMethodError"), "%s.%s", cls->getTypeName(), nameAndType->name);
    return NULL;
}

JString *Flint::getConstString(FExec *ctx, const char *utf8) {
    lock();

    JStringDictNode *strNode = constStr.find(utf8);
    if (strNode != NULL) { unlock(); return strNode->getString(); }

    JString *newStr = newString(ctx, utf8);
    if (newStr == NULL) { unlock(); return NULL; }

    strNode = (JStringDictNode *)Flint::malloc(ctx, sizeof(JStringDictNode));
    if (strNode == NULL) { unlock(); freeObject(newStr); return NULL; }
    new (strNode)JStringDictNode(newStr);

    globalObjs.add(newStr);
    constStr.add(strNode);

    unlock();
    return newStr;
}

JString *Flint::getConstString(FExec *ctx, JString *str) {
    JStringDictNode tmp(str);
    lock();

    JStringDictNode *strNode = constStr.find(&tmp);
    if (strNode != NULL) { unlock(); return strNode->getString(); }

    strNode = (JStringDictNode *)Flint::malloc(ctx, sizeof(JStringDictNode));
    if (strNode == NULL) { unlock(); return NULL; }
    new (strNode)JStringDictNode(str);

    globalObjs.add(str);
    constStr.add(strNode);

    unlock();
    return str;
}

void Flint::clearProtLv2Recursion(JObject *obj) {
    obj->setProtected();
    const char *typeName = obj->getTypeName();
    if (typeName[0] == '[') {
        if (typeName[1] == '[' || typeName[1] == 'L') {
            JObjectArray *array = (JObjectArray *)obj;
            JObject **data = array->getData();
            uint32_t count = array->getLength();
            for (uint32_t i = 0; i < count; i++) {
                if (data[i] && (data[i]->getProtected() & 0x01) == 0)
                    clearProtLv2Recursion(data[i]);
            }
        }
    }
    else {
        FieldsData *fieldData = (FieldsData *)obj->data;
        if (fieldData->hasObjField()) {
            for (uint16_t i = 0; i < fieldData->count; i++) {
                FieldValue *fieldValue = &fieldData->fields[i];
                const FieldInfo *fieldInfo = fieldValue->getFieldInfo();
                if (fieldInfo != NULL && (fieldInfo->desc[0] == '[' || fieldInfo->desc[0] == 'L')) {
                    JObject *tmp = fieldValue->getObj();
                    if (tmp && (tmp->getProtected() & 0x01) == 0)
                        clearProtLv2Recursion(tmp);
                }
            }
        }
    }
    obj->clearProtected();
}

void Flint::makeToGlobal(JObject *obj) {
    lock();
    globalObjs.add(obj);
    unlock();
}

void Flint::clearProtLv2(JObject *obj) {
    lock();
    clearProtLv2Recursion(obj);
    unlock();
}

void Flint::clearMarkRecursion(JObject *obj) {
    obj->clearProtected();
    const char *typeName = obj->getTypeName();
    if (typeName[0] == '[') {
        if (typeName[1] == '[' || typeName[1] == 'L') {
            JObjectArray *array = (JObjectArray *)obj;
            JObject **data = array->getData();
            uint32_t count = array->getLength();
            for (uint32_t i = 0; i < count; i++) {
                if (data[i] && (data[i]->getProtected() & 0x01))
                    clearMarkRecursion(data[i]);
            }
        }
    }
    else {
        FieldsData *fieldData = (FieldsData *)obj->data;
        if (!fieldData->hasObjField()) return;
        for (uint16_t i = 0; i < fieldData->count; i++) {
            FieldValue *fieldValue = &fieldData->fields[i];
            const FieldInfo *fieldInfo = fieldValue->getFieldInfo();
            if (fieldInfo != NULL && fieldInfo->desc[0] == 'L') {
                JObject *tmp = fieldValue->getObj();
                if (tmp && (tmp->getProtected() & 0x01))
                    clearMarkRecursion(tmp);
            }
        }
    }
}

void Flint::markObjectRecursion(JObject *obj) {
    obj->setProtected();
    const char *typeName = obj->getTypeName();
    if (typeName[0] == '[') {
        if (typeName[1] == '[' || typeName[1] == 'L') {
            JObjectArray *array = (JObjectArray *)obj;
            JObject **data = array->getData();
            uint32_t count = array->getLength();
            for (uint32_t i = 0; i < count; i++) {
                if (data[i] && (data[i]->getProtected() & 0x01) == 0)
                    markObjectRecursion(data[i]);
            }
        }
    }
    else {
        FieldsData *fieldData = (FieldsData *)obj->data;
        uint16_t objCount = fieldData->hasObjField();
        for (uint16_t i = 0; objCount > 0; i++) {
            FieldValue *fieldValue = &fieldData->fields[i];
            const FieldInfo *fieldInfo = fieldValue->getFieldInfo();
            if (fieldInfo != NULL && (fieldInfo->desc[0] == 'L' || fieldInfo->desc[0] == '[')) {
                JObject *tmp = fieldValue->getObj();
                objCount--;
                if (tmp && (tmp->getProtected() & 0x01) == 0)
                    markObjectRecursion(tmp);
            }
        }
    }
}

bool Flint::isObject(void *p) {
    if (!isHeapPointer(p)) return false;
    JObject *obj = (JObject *)p;
    return objs.isContain(obj) || globalObjs.isContain(obj);
}

void Flint::gc(void) {
    lock();
    objectCountToGc = 0;
    globalObjs.forEach([this](JObject *obj) {
        markObjectRecursion(obj);
    });
    loaders.forEach([this](ClassLoader *ld) {
        uint16_t objCount = ld->hasStaticObjField();
        for (uint16_t i = 0; objCount > 0; i++) {
            FieldValue *fieldValue = ld->getStaticFieldByIndex(i);
            const FieldInfo *fieldInfo = fieldValue->getFieldInfo();
            if (fieldInfo != NULL && (fieldInfo->desc[0] == 'L' || fieldInfo->desc[0] == '[')) {
                JObject *obj = fieldValue->getObj();
                objCount--;
                if (obj && (obj->getProtected() & 0x01) == 0)
                    markObjectRecursion(obj);
            }
        }
    });
    execs.forEach([this](FExec *exec) {
        if (exec->ownerThread && (exec->ownerThread->getProtected() & 0x01) == 0)
            markObjectRecursion(exec->ownerThread);
        if (exec->excp != NULL && ((uintptr_t)exec->excp & 0x01) == 0 && (exec->excp->getProtected() & 0x01) == 0)
            markObjectRecursion(exec->excp);
        int32_t startSp = exec->startSp;
        int32_t endSp = (exec->sp > exec->peakSp) ? exec->sp : exec->peakSp;
        while (startSp >= 3) {
            for (int32_t i = startSp; i <= endSp; i++) {
                JObject *obj = (JObject *)exec->stack[i];
                if (isHeapPointer(obj) && objs.isContain(obj)) {
                    if (obj && (obj->getProtected() & 0x01) == 0)
                        markObjectRecursion(obj);
                }
            }
            endSp = startSp - 4;
            startSp = exec->stack[startSp];
        }
    });
    objs.forEach([this](JObject *obj) {
        uint8_t prot = obj->getProtected();
        /* Free object if it is not marked */
        if (prot == 0) freeObject(obj);
        else if (!(prot & 0x02)) obj->clearProtected();
    });
    unlock();
}

typedef struct {
    const char *mainCls;
} Manifest;

char *getNextValue(char *value, char seperator, uint32_t *len) {
    uint32_t i = 0;
    while (*value == ' ' || *value == seperator) value++;
    while (value[i] && value[i] != seperator) i++;
    while (i > 0 && value[i - 1] == ' ') i--;
    *len = i;
    return value;
}

static bool readManifest(Flint *flint, const char *jarPath, Manifest *manifest) {
    bool ret = false;
    char buff[FILE_NAME_BUFF_SIZE];
    ZipFileReader zip(NULL, jarPath);
    if (!zip.open()) return false;
    if (!zip.openEntry("META-INF/MANIFEST.MF")) goto exit;
    while (true) {
        int32_t br = zip.readLine(buff, sizeof(buff));
        if (br == -1) goto exit;
        if (br < 2) break;
        if (strncmp(buff, "Main-Class:", 11) == 0) {
            uint32_t len;
            char *mainCls = getNextValue(&buff[11], ',', &len);
            if (len == 0) goto exit;
            for (uint32_t i = 0; i < len; i++)
                if (mainCls[i] == '.') mainCls[i] = '/';
            manifest->mainCls = flint->getUtf8(NULL, mainCls, len);
            if (manifest->mainCls == NULL) goto exit;
        }
    }
    ret = true;
exit:
    zip.close();
    return ret;
}

bool Flint::start(MethodInfo *method, uint32_t stackSize, uint32_t argc, ...) {
    if (method == NULL) return false;

    FExec *exec = newExecution(NULL, NULL, stackSize);
    if (exec == NULL) return false;

    va_list args;
    va_start(args, argc);
    if (exec->vRun(method, argc, args)) {
        va_end(args);
        return true;
    }
    va_end(args);

    freeExecution(exec);
    return false;
}

bool Flint::startToMain(JStringArray *args) {
    Manifest manifest = {};
    if (program == NULL) return false;
    if (!readManifest(this, program, &manifest)) return false;
    if (manifest.mainCls == NULL) manifest.mainCls = "Main";

    JClass *mainCls = findClass(NULL, manifest.mainCls);
    if (mainCls == NULL) return false;

    MethodInfo *method = mainCls->getClassLoader()->getMainMethodInfo(NULL);
    if (method == NULL) return false;

    FExec *exec = newExecution(NULL);
    if (exec == NULL) return false;

    if (exec->run(method, 1, args)) return true;

    freeExecution(exec);
    return false;
}

bool Flint::isRunning(void) {
    return (execs.root != NULL) ? true : false;
}

void Flint::stopRequest(void) {
    lock();
    execs.forEach([](FExec *exec) {
        exec->stopRequest();
    });
    unlock();
}

void Flint::terminateRequest(void) {
    lock();
    execs.forEach([](FExec *exec) {
        exec->terminateRequest();
    });
    unlock();
}

void Flint::terminate(void) {
    do {
        terminateRequest();
        FlintAPI::Thread::sleep(1);
    } while (isRunning());
}

void Flint::freeObject(JObject *obj) {
    lock();
    if (objs.isContain(obj)) objs.remove(obj);
    else globalObjs.remove(obj);
    unlock();
    obj->destroy(this);
    Flint::free(obj);
}

void Flint::freeAllObject(void) {
    lock();
    shutdownHook.forEach([this](Hook *hook) { hook->invoke(); Flint::free(hook); });
    shutdownHook.clear();
    classes.forEach([this](JClassDictNode *item) { Flint::free(item); });
    classes.clear();
    constStr.forEach([this](JStringDictNode *item) { Flint::free(item); });
    constStr.clear();
    objs.forEach([this](JObject *obj) { obj->ownerList = NULL; obj->destroy(this); Flint::free(obj); });
    objs.clear();
    globalObjs.forEach([this](JObject *obj) { obj->ownerList = NULL; obj->destroy(this); Flint::free(obj); });
    globalObjs.clear();
    objectCountToGc = 0;
    unlock();
}

void Flint::clearAllStaticFields(void) {
    loaders.forEach([](ClassLoader *item) {
        item->monitorOwnId = 0;
        item->clearStaticFields();
    });
}

void Flint::freeAllExecution(void) {
    lock();
    execs.forEach([this](FExec *exec) { execs.remove(exec); Flint::free(exec); });
    execs.clear();
    unlock();
}

void Flint::freeAllClassLoader(void) {
    lock();
    loaders.forEach([this](ClassLoader *item) {
        item->~ClassLoader();
        Flint::free(item);
    });
    loaders.clear();
    classOfClass = NULL;
    classOfObject = NULL;
    classOfString = NULL;
    classOfCloneable = NULL;
    classOfSerializable = NULL;
    for (uint8_t i = 0; i < LENGTH(classOfPrimArray); i++)
        classOfPrimArray[i] = NULL;
    unlock();
}

void Flint::freeAllConstUtf8(void) {
    lock();
    utf8s.forEach([this](Utf8DictNode *item) { Flint::free(item); });
    utf8s.clear();
    unlock();
}

void Flint::freeAll(void) {
    freeAllObject();
    freeAllExecution();
    freeAllClassLoader();
    freeAllConstUtf8();
#if FLINT_ZIP_CLASS_ENTRY_CACHE_ENABLED
    programEntryCache.removeAll();
#endif /* FLINT_ZIP_CLASS_ENTRY_CACHE_ENABLED */
}

void Flint::reset(void) {
    FlintAPI::System::reset();
}

void Flint::terminatedCallback(void (*cb)(Flint *)) {
    termCb = cb;
}

void Flint::setExitCode(int32_t value) {
    exitCode = value;
}

int32_t Flint::getExitCode(void) const {
    return exitCode;
}

Hook *Flint::addShutdownHook(FExec *ctx, void *handle, void (*func)(void *)) {
    Hook *hook = (Hook *)Flint::malloc(ctx, sizeof(Hook));
    if (hook == NULL) return NULL;
    new (hook)Hook(handle, func);
    lock();
    shutdownHook.add(hook);
    unlock();
    return hook;
}

bool Flint::removeShutdownHook(Hook *hook) {
    lock();
    shutdownHook.remove(hook);
    unlock();
    Flint::free(hook);
    return false;
}

void Flint::objectWait(FExec *ctx, JObject *obj, int64_t millis) {
    int64_t startTime = FlintAPI::System::getTimeMillis();
    int64_t waitTime = 0;
    if (ctx == NULL) return;
    jthread ownerThread = ctx->getOwnerThread();

    if (obj->monitorCount == 0 || obj->ownId != (uintptr_t)ctx || ownerThread->getHandle() != FlintAPI::Thread::getCurrentThread()) {
        ctx->throwNew(ctx->findClass("java/lang/IllegalMonitorStateException"), "current thread is not owner");
        return;
    }

    ctx->waitingObj = obj;
    uint32_t monitorCountOld = obj->monitorCount;
    obj->monitorCount = 0;
    __atomic_store_n(&obj->ownId, 0, __ATOMIC_RELEASE);

    while (true) {
        if (ctx->hasTerminateRequest() || ownerThread->getInterrupt()) break;
        if (millis > 0) {
            waitTime = millis - (FlintAPI::System::getTimeMillis() - startTime);
            if (waitTime > 1000) waitTime = 1000;
            else if (waitTime <= 0) break;
        }
        if (FlintAPI::Thread::wait((uint32_t)waitTime) == FlintAPI::Thread::THREAD_NOTIFY_OBJECT_NOTIFY) break;
    }

    if (!ctx->hasTerminateRequest()) {
        while (!ctx->hasTerminateRequest()) {
            uintptr_t expected = 0;
            if (__atomic_compare_exchange_n(&obj->ownId, &expected, (uintptr_t)ctx, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) {
                obj->monitorCount = monitorCountOld;
                break;
            }
            FlintAPI::Thread::yield();
        }
        if (!ctx->hasTerminateRequest() && ownerThread->getInterrupt()) {
            ctx->throwNew(ctx->findClass("java/lang/InterruptedException"), "wait interrupted");
            ownerThread->clearInterrupt();
        }
    }
    ctx->waitingObj = NULL;
}

void Flint::objectNotify(FExec *ctx, JObject *obj) {
    if (ctx == NULL) return;
    if (obj->monitorCount == 0 || obj->ownId != (uintptr_t)ctx) {
        ctx->throwNew(ctx->findClass("java/lang/IllegalMonitorStateException"), "current thread is not owner");
        return;
    }

    lock();
    for (ListNode *node = execs.root; node != NULL;) {
        ListNode *nextNode = node->next;
        if (((FExec *)node)->waitingObj == obj) {
            FlintAPI::Thread::notify(((FExec *)node)->getOwnerThread()->getHandle(), FlintAPI::Thread::THREAD_NOTIFY_OBJECT_NOTIFY);
            break;
        }
        node = nextNode;
    }
    unlock();
}

void Flint::objectNotifyAll(FExec *ctx, JObject *obj) {
    if (ctx == NULL) return;
    if (obj->monitorCount == 0 || obj->ownId != (uintptr_t)ctx) {
        ctx->throwNew(ctx->findClass("java/lang/IllegalMonitorStateException"), "current thread is not owner");
        return;
    }

    lock();
    for (ListNode *node = execs.root; node != NULL;) {
        ListNode *nextNode = node->next;
        if (((FExec *)node)->waitingObj == obj)
            FlintAPI::Thread::notify(((FExec *)node)->getOwnerThread()->getHandle(), FlintAPI::Thread::THREAD_NOTIFY_OBJECT_NOTIFY);
        node = nextNode;
    }
    unlock();
}
