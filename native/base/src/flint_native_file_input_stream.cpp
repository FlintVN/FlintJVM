
#include "flint.h"
#include "flint_native_common.h"
#include "flint_native_file_input_stream.h"

static uintptr_t getFd(FNIEnv *env, jobject obj) {
    jobject fdObj = obj->getFieldByIndex(0)->getObj();
    int64_t fd = fdObj->getFieldByIndex(0)->getInt64();
    if (fd == -1)
        env->throwNew(env->findClass("java/io/IOException"), "Stream closed");
    return (uintptr_t)fd;
}

jvoid NativeFileInputStream_Open(FNIEnv *env, jobject obj, jstring name) {
    char buff[FILE_NAME_BUFF_SIZE];
    Flint *flint = ((FExec *)env)->getFlint();
    if (flint->resolvePath(name->getAscii(), name->getLength(), buff, sizeof(buff)) == -1) {
        jclass excpCls = env->findClass("java/lang/IllegalArgumentException");
        env->throwNew(excpCls, "Unable to resolve the path, file name too long leads to insufficient buffer size");
        return;
    }
    flint->lock();
    jobject fdObj = obj->getFieldByIndex(0)->getObj();
    uintptr_t fd = (uintptr_t)fdObj->getFieldByIndex(0)->getInt64();
    if (fd != -1)
        env->throwNew(env->findClass("java/io/IOException"), "Stream has been opened");
    else {
        FExec *exec = (FExec *)env;
        auto handle = FlintAPI::IO::fopen(buff, FlintAPI::IO::FILE_MODE_READ);
        Hook *hook = (handle == NULL) ? NULL : exec->getFlint()->addShutdownHook(exec, handle, (void (*)(void*))FlintAPI::IO::fclose);
        if (hook == NULL) {
            if (handle != NULL) FlintAPI::IO::fclose(handle);
            env->throwNew(env->findClass("java/io/FileNotFoundException"), "Stream opening failed");
        }
        else
            fdObj->getFieldByIndex(0)->setInt64((int64_t)hook);
    }
    flint->unlock();
}

jint NativeFileInputStream_Read(FNIEnv *env, jobject obj) {
    uintptr_t fd = getFd(env, obj);
    if (fd == -1) return 0;
    else if (fd == 0) {  /* in */
        return -1;
    }
    else if (fd == 1) {  /* out */
        return -1;
    }
    else if (fd == 2) {  /* err */
        return -1;
    }
    else {
        uint8_t data;
        uint32_t br = 0;
        void *handle = ((Hook *)fd)->getHandle();
        auto result = FlintAPI::IO::fread((FlintAPI::IO::FileHandle)handle, &data, 1, &br);
        if (result != FlintAPI::IO::FILE_RESULT_OK)
            env->throwNew(env->findClass("java/io/IOException"), "Error while reading");
        return (br == 1) ? data : -1;
    }
}

jint NativeFileInputStream_ReadBytes(FNIEnv *env, jobject obj, jbyteArray b, jint off, jint len) {
    if (!CheckArrayIndexSize(env, b, off, len)) return 0;
    uintptr_t fd = getFd(env, obj);
    if (fd == -1) return 0;
    else if (fd == 0) {  /* in */
        return 0;
    }
    else if (fd == 1) {  /* out */
        return 0;
    }
    else if (fd == 2) {  /* err */
        return 0;
    }
    else {
        if (len == 0) return 0;
        int8_t *buff = &b->getData()[off];
        uint32_t br = 0;
        void *handle = ((Hook *)fd)->getHandle();
        auto result = FlintAPI::IO::fread((FlintAPI::IO::FileHandle)handle, buff, len, &br);
        if (result != FlintAPI::IO::FILE_RESULT_OK)
            env->throwNew(env->findClass("java/io/IOException"), "Error while reading");
        return (br > 0) ? br : -1;
    }
}

jlong NativeFileInputStream_Length(FNIEnv *env, jobject obj) {
    uintptr_t fd = getFd(env, obj);
    if (fd == -1) return 0;
    void *handle = ((Hook *)fd)->getHandle();
    return FlintAPI::IO::fsize((FlintAPI::IO::FileHandle)handle);
}

jlong NativeFileInputStream_Position(FNIEnv *env, jobject obj) {
    uintptr_t fd = getFd(env, obj);
    if (fd == -1) return 0;
    void *handle = ((Hook *)fd)->getHandle();
    return FlintAPI::IO::ftell((FlintAPI::IO::FileHandle)handle);
}

jlong NativeFileInputStream_Skip(FNIEnv *env, jobject obj, jlong n) {
    uintptr_t fd = getFd(env, obj);
    if (fd == -1) return 0;
    if (n > 0xFFFFFFFF) n = 0xFFFFFFFF;
    void *handle = ((Hook *)fd)->getHandle();
    jint oldPos = FlintAPI::IO::ftell((FlintAPI::IO::FileHandle)handle);
    if (FlintAPI::IO::fseek((FlintAPI::IO::FileHandle)handle, (uint32_t)(n + oldPos)) != FlintAPI::IO::FILE_RESULT_OK)
        return 0;
    return FlintAPI::IO::ftell((FlintAPI::IO::FileHandle)handle) - oldPos;
}

jint NativeFileInputStream_Available(FNIEnv *env, jobject obj) {
    uintptr_t fd = getFd(env, obj);
    if (fd == -1) return 0;
    void *handle = ((Hook *)fd)->getHandle();
    auto h = (FlintAPI::IO::FileHandle)handle;
    return FlintAPI::IO::fsize(h) - FlintAPI::IO::ftell(h);
}

jvoid NativeFileInputStream_Close(FNIEnv *env, jobject obj) {
    Flint *flint = ((FExec *)env)->getFlint();
    flint->lock();
    jobject fdObj = obj->getFieldByIndex(0)->getObj();
    uintptr_t fd = (uintptr_t)fdObj->getFieldByIndex(0)->getInt64();
    if (fd != -1) {
        if (!(0 <= fd && fd <= 2)) {
            void *handle = ((Hook *)fd)->getHandle();
            if (FlintAPI::IO::fclose((FlintAPI::IO::FileHandle)handle) == FlintAPI::IO::FILE_RESULT_OK) {
                flint->removeShutdownHook((Hook *)fd);
                fdObj->getFieldByIndex(0)->setInt64(-1);
            }
            else
                env->throwNew(env->findClass("java/io/IOException"), "Stream closing failed");
        }
    }
    flint->unlock();
}
