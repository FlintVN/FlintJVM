
#include <string.h>
#include "flint.h"
#include "flint_std.h"
#include "flint_common.h"
#include "flint_java_class.h"
#include "flint_system_api.h"
#include "flint_java_string.h"
#include "flint_array_object.h"
#include "flint_native_system.h"

static jclass getTypeOfArrayComp(FNIEnv *env, jarray array) {
    const char *typeName = array->getTypeName() + 1;
    if (typeName[0] == 'L') {
        typeName++;
        uint16_t length = 0;
        while (typeName[length] && typeName[length] != ';') length++;
        return env->findClass(typeName, length);
    }
    return env->findClass(typeName);
}

jvoid NativeSystem_setOut0(FNIEnv *env, jobject out) {
    jclass sysCls = env->findClass("java/lang/System");
    if (sysCls == NULL) return;
    FieldValue *outField = sysCls->getClassLoader()->getStaticField((FExec *)env, "out");
    if (outField == NULL) return;
    outField->setObj(out);
}

jlong NativeSystem_CurrentTimeMillis(FNIEnv *env) {
    (void)env;
    return FlintAPI::System::getTimeMillis();
}

jlong NativeSystem_NanoTime(FNIEnv *env) {
    (void)env;
    return FlintAPI::System::getTimeNanos();
}

static bool checkParam(FNIEnv *env, jobject src, jint srcPos, jobject dest, jint destPos, jint length) {
    if (src == NULL || dest == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return false;
    }
    if (!src->isArray() || !dest->isArray()) {
        jclass excpCls = env->findClass("java/lang/ArrayStoreException");
        jobject obj = !src->isArray() ? src : dest;
        env->throwNew(excpCls, "%s type %s is not an array", !src->isArray() ? "source" : "destination", obj->getTypeName());
        return false;
    }
    if (src->type != dest->type && (src->isArrayOfPrimative() || dest->isArrayOfPrimative())) {
        const char *msg = "type mismatch, can not copy %.*s[] into %.*s[]";
        uint16_t len1, len2;
        const char *name1 = ((jarray)src)->getBaseCompTypeName(&len1);
        const char *name2 = ((jarray)dest)->getBaseCompTypeName(&len2);
        env->throwNew(env->findClass("java/lang/ArrayStoreException"), msg, len1, name1, len2, name2);
        return false;
    }
    if (length < 0) {
        jclass excpCls = env->findClass("java/lang/ArrayIndexOutOfBoundsException");
        env->throwNew(excpCls, "length -%d is negative", length);
        return false;
    }
    if (srcPos < 0) {
        jclass excpCls = env->findClass("java/lang/ArrayIndexOutOfBoundsException");
        uint16_t len;
        const char *name = ((jarray)src)->getBaseCompTypeName(&len);
        env->throwNew(excpCls, "source index %d out of bounds for %.*s[%d]", srcPos, len, name, ((jarray)src)->getLength());
        return false;
    }
    if (destPos < 0) {
        jclass excpCls = env->findClass("java/lang/ArrayIndexOutOfBoundsException");
        uint16_t len;
        const char *name = ((jarray)dest)->getBaseCompTypeName(&len);
        env->throwNew(excpCls, "destination index %d out of bounds for %.*s[%d]", destPos, len, name, ((jarray)dest)->getLength());
        return false;
    }
    if (srcPos > ((jarray)src)->getLength() - length) {
        jclass excpCls = env->findClass("java/lang/ArrayIndexOutOfBoundsException");
        uint16_t len;
        const char *name = ((jarray)src)->getBaseCompTypeName(&len);
        env->throwNew(excpCls, "last source index %lld out of bounds for %.*s[%d]", (long long)srcPos + length, len, name, ((jarray)src)->getLength());
        return false;
    }
    if (destPos > ((jarray)dest)->getLength() - length) {
        jclass excpCls = env->findClass("java/lang/ArrayIndexOutOfBoundsException");
        uint16_t len;
        const char *name = ((jarray)dest)->getBaseCompTypeName(&len);
        env->throwNew(excpCls, "last destination index %lld out of bounds for %.*s[%d]", (long long)destPos + length, len, name, ((jarray)dest)->getLength());
        return false;
    }
    return true;
}

jvoid NativeSystem_Arraycopy(FNIEnv *env, jobject src, jint srcPos, jobject dest, jint destPos, jint length) {
    if (checkParam(env, src, srcPos, dest, destPos, length) == false) return;
    if (length == 0) return;
    if (src->type != dest->type) {
        jclass destCompType = getTypeOfArrayComp(env, (jarray)dest);
        if (destCompType == NULL) return;
        jclass srcCompType = getTypeOfArrayComp(env, (jarray)src);
        if (srcCompType == NULL) return;

        FExec *exec = (FExec *)env;
        jobject *srcVal = &(((jobjectArray)src))->getData()[srcPos];
        jobject *dstVal = &(((jobjectArray)dest))->getData()[destPos];
        if (exec->isAssignableFrom(srcCompType, destCompType)) {
            memmove(dstVal, srcVal, (size_t)length * sizeof(jobject));
            return;
        }
        if (src == dest && destPos > srcPos) {
            for (int32_t i = length - 1; i >= 0; i--) {
                jobject item = srcVal[i];
                if (item != NULL && !exec->isInstanceof(item, destCompType)) {
                    const char *msg = "element type mismatch: can not cast one of the elements of %.*s[] to the type of the destination array %.*s[]";
                    uint16_t len1, len2;
                    const char *name1 = ((jarray)src)->getBaseCompTypeName(&len1);
                    const char *name2 = ((jarray)dest)->getBaseCompTypeName(&len2);
                    return env->throwNew(env->findClass("java/lang/ArrayStoreException"), msg, len1, name1, len2, name2);
                }
                dstVal[i] = item;
            }
        }
        else {
            for (int32_t i = 0; i < length; i++) {
                jobject item = srcVal[i];
                if (item != NULL && !exec->isInstanceof(item, destCompType)) {
                    const char *msg = "element type mismatch: can not cast one of the elements of %.*s[] to the type of the destination array %.*s[]";
                    uint16_t len1, len2;
                    const char *name1 = ((jarray)src)->getBaseCompTypeName(&len1);
                    const char *name2 = ((jarray)dest)->getBaseCompTypeName(&len2);
                    return env->throwNew(env->findClass("java/lang/ArrayStoreException"), msg, len1, name1, len2, name2);
                }
                dstVal[i] = item;
            }
        }
    }
    else {
        uint8_t *srcVal = (uint8_t *)((jarray)src)->getData();
        uint8_t *dstVal = (uint8_t *)((jarray)dest)->getData();
        uint8_t compSz = ((jarray)src)->componentSize();
        memmove(dstVal + (size_t)destPos * compSz, srcVal + (size_t)srcPos * compSz, (size_t)length * compSz);
    }
}

jint NativeSystem_IdentityHashCode(FNIEnv *env, jobject obj) {
    (void)env;
#if ARCH_32BIT
    return (int32_t)obj;
#else
    return (int32_t)((uintptr_t)obj ^ ((uintptr_t)obj >> 32));
#endif
}

jstring NativeSystem_GetProperty(FNIEnv *env, jstring key) {
    #define CASE_KEY(_key)  case Hash(_key): if (key->compareTo(_key, sizeof(_key) - 1) != 0) return NULL;

    uint32_t hash = key->getHashCode();
    switch (hash) {
        CASE_KEY("microedition.platform") return env->newString(FLINT_VARIANT_NAME);
        CASE_KEY("microedition.locale") return env->newString("en-US");
        CASE_KEY("microedition.encoding") return env->newString("ISO-8859-1");
        CASE_KEY("microedition.configuration") return env->newString("CLDC-1.0");
        CASE_KEY("microedition.profiles") return env->newString("MIDP-2.0");
        CASE_KEY("line.separator") return env->newString("\r\n");
        CASE_KEY("sun.arch.data.model") return env->newString(sizeof(uintptr_t) == 4 ? "32" : "64");
        CASE_KEY("flint.application") return env->newString(((FExec *)env)->getFlint()->getProgram());
        CASE_KEY("flint.arch.data.model") return env->newString(sizeof(uintptr_t) == 4 ? "32" : "64");
        default: return NULL;
    }
}
