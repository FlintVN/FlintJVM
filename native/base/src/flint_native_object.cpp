
#include <string.h>
#include "flint.h"
#include "flint_std.h"
#include "flint_java_class.h"
#include "flint_native_object.h"

jclass NativeObject_GetClass(FNIEnv *env, jobject obj) {
    return (obj->type != NULL) ? obj->type : ((FExec *)env)->getFlint()->getClassOfClass((FExec *)env);
}

jint NativeObject_HashCode(FNIEnv *env, jobject obj) {
    (void)env;
#if ARCH_32BIT
    return (int32_t)obj;
#else
    return (int32_t)((uintptr_t)obj ^ ((uintptr_t)obj >> 32));
#endif
}

jobject NativeObject_Clone(FNIEnv *env, jobject obj) {
    if (obj->isArray()) {
        uint32_t count = ((jarray)obj)->getLength();
        jarray cloneObj = (jarray)((FExec *)env)->getFlint()->newArray((FExec *)env, obj->type, count);
        if (cloneObj == NULL) return NULL;
        memcpy(cloneObj->getData(), ((jarray)obj)->getData(), ((jarray)obj)->getSizeInByte());
        return cloneObj;
    }
    else {
        FExec *exec = (FExec *)env;
        Flint *flint = exec->getFlint();
        jclass cloneableCls = flint->getClassOfCloneable(exec);
        if (cloneableCls == NULL) return NULL;
        if (obj->type == NULL || !flint->isInstanceof(exec, obj, cloneableCls)) {
            env->throwNew(env->findClass("java/lang/CloneNotSupportedException"), "%s", obj->getTypeName());
            return NULL;
        }
        jobject cloneObj = env->newObject(obj->type);
        if (cloneObj == NULL) return NULL;
        uint16_t count = obj->getFieldsCount();
        for (uint16_t i = 0; i < count; i++)
            cloneObj->getFieldByIndex(i)->setInt32(obj->getFieldByIndex(i)->getInt32());
        return cloneObj;
    }
}

jvoid NativeObject_Notify(FNIEnv *env, jobject obj) {
    ((FExec *)env)->getFlint()->objectNotify((FExec *)env, obj);
}

jvoid NativeObject_NotifyAll(FNIEnv *env, jobject obj) {
    ((FExec *)env)->getFlint()->objectNotifyAll((FExec *)env, obj);
}

jvoid NativeObject_Wait0(FNIEnv *env, jobject obj, jlong millis) {
    ((FExec *)env)->getFlint()->objectWait((FExec *)env, obj, millis);
}
