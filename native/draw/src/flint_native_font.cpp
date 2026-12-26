
#include "flint_gfx_common.h"
#include "flint_java_object.h"
#include "flint_java_string.h"
#include "flint_native_font.h"

static void measureChar(uint32_t unicode, Font *font, uint32_t *width, uint32_t *height) {
    const CharInfo *c = font->getChar(unicode);
    if (c != NULL) {
        *width = c->getWidth();
        *height = c->getHeight() + c->getYOffset();
    }
    else {
        *width = font->getStdWidth();
        *height = font->getStdHeight();
    }
}

static void measureStringLatin1(uint8_t *str, uint32_t len, Font *font, uint32_t *width, uint32_t *height) {
    uint8_t stdHeight = font->getStdHeight();

    if (len == 0) {
        *width = 0;
        *height = stdHeight;
        return;
    }

    uint8_t stdWidth = font->getStdWidth();
    uint8_t space = font->getSpaceWidth();
    space = GFX_MAX(space / 4, 1);
    uint32_t txtW = 0;
    uint32_t txtH = 0;

    while (len--) {
        const CharInfo *c = font->getChar(*str++);
        if (c != NULL) {
            txtW += c->getWidth() + space;
            int32_t h = c->getHeight() + c->getYOffset();
            if (h > (int32_t)txtH) txtH = h;
        }
        else {
            txtW += stdWidth + space;
            if (stdHeight > txtH) txtH = stdHeight;
        }
    }
    if (txtW >= space) txtW -= space;

    *width = txtW;
    *height = txtH;
}

static void measureStringUTF16(uint8_t *str, uint32_t len, Font *font, uint32_t *width, uint32_t *height) {
    uint8_t stdHeight = font->getStdHeight();

    if (len == 0) {
        *width = 0;
        *height = stdHeight;
        return;
    }

    uint8_t stdWidth = font->getStdWidth();
    uint8_t space = font->getSpaceWidth();
    space = GFX_MAX(space / 4, 1);
    uint32_t txtW = 0;
    uint32_t txtH = 0;

    while (len--) {
        uint16_t unicode = str[0] | (str[1] << 8);
        const CharInfo *c = font->getChar(unicode);
        if (c != NULL) {
            txtW += c->getWidth() + space;
            int32_t h = c->getHeight() + c->getYOffset();
            if (h > (int32_t)txtH) txtH = h;
        }
        else {
            txtW += stdWidth + space;
            if (stdHeight > txtH) txtH = stdHeight;
        }
        str += 2;
    }
    if (txtW >= space) txtW -= space;

    *width = txtW;
    *height = txtH;
}

static bool checkStringIndex(FNIEnv *env, jstring str, jint beginIndex, jint endIndex) {
    if (str == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"), "str must not be null");
        return false;
    }
    int length = str->getLength();
    if (beginIndex < 0 || endIndex > length || beginIndex > endIndex) {
        env->throwNew(env->findClass("java/lang/StringIndexOutOfBoundsException"), "Index out of bounds");
        return false;
    }
    return true;
}

jobject NativeFont_MeasureChar(FNIEnv *env, jobject font, jchar c) {
    uint32_t w = 0, h = 0;
    Font *f = (Font *)((jbyteArray)font->getFieldByIndex(0)->getObj())->getData();
    measureChar((uint32_t)c, f, &w, &h);

    jobject size = env->newObject(env->findClass("flint/drawing/Size"));
    if (size != NULL) {
        size->getFieldByIndex(0)->setInt32(w);
        size->getFieldByIndex(1)->setInt32(h);
    }
    return size;
}

jobject NativeFont_MeasureString0(FNIEnv *env, jobject font, jstring str) {
    uint32_t w = 0, h = 0;
    Font *f = (Font *)((jbyteArray)font->getFieldByIndex(0)->getObj())->getData();

    if (str == NULL)
        measureStringLatin1(NULL, 0, f, &w, &h);
    else {
        uint8_t coder = str->getCoder();
        uint8_t *txt = (uint8_t *)str->getAscii();
        uint32_t len = str->getLength();
        if (coder == 0)
            measureStringLatin1(txt, len, f, &w, &h);
        else
            measureStringUTF16(txt, len, f, &w, &h);
    }

    jobject size = env->newObject(env->findClass("flint/drawing/Size"));
    if (size != NULL) {
        size->getFieldByIndex(0)->setInt32(w);
        size->getFieldByIndex(1)->setInt32(h);
    }
    return size;
}

jobject NativeFont_MeasureString1(FNIEnv *env, jobject font, jstring str, jint beginIndex, jint endIndex) {
    if (!checkStringIndex(env, str, beginIndex, endIndex)) return NULL;

    uint32_t w = 0, h = 0;
    Font *f = (Font *)((jbyteArray)font->getFieldByIndex(0)->getObj())->getData();
    uint32_t len = endIndex - beginIndex;

    if (len == 0)
        measureStringLatin1(NULL, 0, f, &w, &h);
    else {
        uint8_t coder = str->getCoder();
        uint8_t *txt = (uint8_t *)str->getAscii();
        if (coder == 0)
            measureStringLatin1(&txt[beginIndex], len, f, &w, &h);
        else
            measureStringUTF16(&txt[beginIndex << 1], len, f, &w, &h);
    }

    jobject size = env->newObject(env->findClass("flint/drawing/Size"));
    if (size != NULL) {
        size->getFieldByIndex(0)->setInt32(w);
        size->getFieldByIndex(1)->setInt32(h);
    }
    return size;
}

jint NativeFont_MeasureCharWidth(FNIEnv *env, jobject font, jchar c) {
    uint32_t w = 0, h = 0;
    Font *f = (Font *)((jbyteArray)font->getFieldByIndex(0)->getObj())->getData();
    measureChar((uint32_t)c, f, &w, &h);
    return w;
}

jint NativeFont_MeasureStringWidth0(FNIEnv *env, jobject font, jstring str) {
    uint32_t w = 0, h = 0;
    Font *f = (Font *)((jbyteArray)font->getFieldByIndex(0)->getObj())->getData();

    if (str == NULL)
        measureStringLatin1(NULL, 0, f, &w, &h);
    else {
        uint8_t coder = str->getCoder();
        uint8_t *txt = (uint8_t *)str->getAscii();
        uint32_t len = str->getLength();
        if (coder == 0)
            measureStringLatin1(txt, len, f, &w, &h);
        else
            measureStringUTF16(txt, len, f, &w, &h);
    }
    return w;
}

jint NativeFont_MeasureStringWidth1(FNIEnv *env, jobject font, jstring str, jint beginIndex, jint endIndex) {
    if (!checkStringIndex(env, str, beginIndex, endIndex)) return 0;

    uint32_t w = 0, h = 0;
    Font *f = (Font *)((jbyteArray)font->getFieldByIndex(0)->getObj())->getData();
    uint32_t len = endIndex - beginIndex;

    if (len == 0)
        measureStringLatin1(NULL, 0, f, &w, &h);
    else {
        uint8_t coder = str->getCoder();
        uint8_t *txt = (uint8_t *)str->getAscii();
        if (coder == 0)
            measureStringLatin1(&txt[beginIndex], len, f, &w, &h);
        else
            measureStringUTF16(&txt[beginIndex << 1], len, f, &w, &h);
    }
    return w;
}

jint NativeFont_MeasureCharHeight(FNIEnv *env, jobject font, jchar c) {
    uint32_t w = 0, h = 0;
    Font *f = (Font *)((jbyteArray)font->getFieldByIndex(0)->getObj())->getData();
    measureChar((uint32_t)c, f, &w, &h);
    return h;
}

jint NativeFont_MeasureStringHeight0(FNIEnv *env, jobject font, jstring str) {
    uint32_t w = 0, h = 0;
    Font *f = (Font *)((jbyteArray)font->getFieldByIndex(0)->getObj())->getData();

    if (str == NULL)
        measureStringLatin1(NULL, 0, f, &w, &h);
    else {
        uint8_t coder = str->getCoder();
        uint8_t *txt = (uint8_t *)str->getAscii();
        uint32_t len = str->getLength();
        if (coder == 0)
            measureStringLatin1(txt, len, f, &w, &h);
        else
            measureStringUTF16(txt, len, f, &w, &h);
    }
    return h;
}

jint NativeFont_MeasureStringHeight1(FNIEnv *env, jobject font, jstring str, jint beginIndex, jint endIndex) {
    if (!checkStringIndex(env, str, beginIndex, endIndex)) return 0;

    uint32_t w = 0, h = 0;
    Font *f = (Font *)((jbyteArray)font->getFieldByIndex(0)->getObj())->getData();
    uint32_t len = endIndex - beginIndex;

    if (len == 0)
        measureStringLatin1(NULL, 0, f, &w, &h);
    else {
        uint8_t coder = str->getCoder();
        uint8_t *txt = (uint8_t *)str->getAscii();
        if (coder == 0)
            measureStringLatin1(&txt[beginIndex], len, f, &w, &h);
        else
            measureStringUTF16(&txt[beginIndex << 1], len, f, &w, &h);
    }
    return h;
}
