
#include <string.h>
#include "flint.h"
#include "flint_java_string.h"
#include "flint_array_object.h"
#include "flint_native_character.h"
#include "flint_native_string.h"

#define LATIN1  0
#define UTF16   1

static inline __attribute__((always_inline)) uint16_t readU16(const uint8_t *data, int32_t index) {
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    uint16_t v;
    memcpy(&v, data + ((size_t)index << 1), sizeof(v));
    return v;
#else
    size_t i = (size_t)index << 1;
    return (uint16_t)(((uint16_t)data[i + 1] << 8) | data[i]);
#endif
}

static inline __attribute__((always_inline)) void writeU16(uint8_t *data, int32_t index, uint16_t value) {
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    memcpy(data + ((size_t)index << 1), &value, sizeof(value));
#else
    size_t i = (size_t)index << 1;
    data[i] = (uint8_t)value;
    data[i + 1] = (uint8_t)(value >> 8);
#endif
}

static inline __attribute__((always_inline)) int32_t utf8ByteCount(uint8_t b) {
    if ((b & 0x80) == 0) return 1;
    if ((b & 0xE0) == 0xC0) return 2;
    if ((b & 0xF0) == 0xE0) return 3;
    if ((b & 0xF8) == 0xF0) return 4;
    if ((b & 0xFC) == 0xF8) return 5;
    if ((b & 0xFE) == 0xFC) return 6;
    return 1;
}

static inline __attribute__((always_inline)) uint32_t utf8DecodeAt(const uint8_t *data, int32_t offset, int32_t end, int32_t &byteCount) {
    uint8_t b = data[offset];
    if ((b & 0x80) == 0) {
        byteCount = 1;
        return b;
    }
    byteCount = utf8ByteCount(b);
    if (byteCount == 1)
        return b;
    int32_t avail = end - offset;
    int32_t count = (byteCount <= avail) ? byteCount : avail;
    uint32_t mask = (byteCount < 7) ? (0xFFU >> (byteCount + 1)) : 0U;
    uint32_t code = b & mask;
    for (int32_t i = 1; i < count; i++)
        code = (code << 6) | (data[offset + i] & 0x3FU);
    return code;
}

static inline __attribute__((always_inline)) uint16_t foldChar(FNIEnv *env, uint16_t c) {
    if (c < 128)
        return (c >= 'A' && c <= 'Z') ? (uint16_t)(c + 32) : c;
    return (uint16_t)NativeCharacter_ToLowerCase(env, (uint16_t)NativeCharacter_ToUpperCase(env, c));
}

jbool NativeString_IsLatin1Bytes(FNIEnv *env, jbyteArray utf8Value, jint offset, jint count) {
    if (utf8Value == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return false;
    }
    int32_t arrLen = (int32_t)utf8Value->getLength();
    if (offset < 0 || count < 0 || offset > arrLen - count) {
        env->throwNew(env->findClass("java/lang/StringIndexOutOfBoundsException"), "Range [%d, %d + %d) out of bounds for length %d", offset, offset, count, arrLen);
        return false;
    }
    const uint8_t *data = (const uint8_t *)utf8Value->getData();
    int32_t end = offset + count;
    while (offset < end) {
        if ((data[offset] & 0x80) == 0) {
            offset++;
        }
        else {
            int32_t bc;
            uint32_t code = utf8DecodeAt(data, offset, end, bc);
            if (code > 255)
                return false;
            offset += bc;
        }
    }
    return true;
}

jbool NativeString_IsLatin1Chars(FNIEnv *env, jcharArray value, jint offset, jint count) {
    if (value == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return false;
    }
    int32_t arrLen = (int32_t)value->getLength();
    if (offset < 0 || count < 0 || offset > arrLen - count) {
        env->throwNew(env->findClass("java/lang/StringIndexOutOfBoundsException"), "Range [%d, %d + %d) out of bounds for length %d", offset, offset, count, arrLen);
        return false;
    }
    const uint16_t *data = value->getData();
    int32_t end = offset + count;
    for (int32_t i = offset; i < end; i++) {
        if (data[i] > 255)
            return false;
    }
    return true;
}

jbyteArray NativeString_DecodeUtf8(FNIEnv *env, jbyteArray utf8Value, jint offset, jint count, jbool isLatin1) {
    if (utf8Value == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return NULL;
    }
    int32_t arrLen = (int32_t)utf8Value->getLength();
    if (offset < 0 || count < 0 || offset > arrLen - count) {
        env->throwNew(env->findClass("java/lang/StringIndexOutOfBoundsException"), "Range [%d, %d + %d) out of bounds for length %d", offset, offset, count, arrLen);
        return NULL;
    }
    const uint8_t *src = (const uint8_t *)utf8Value->getData();
    int32_t end = offset + count;
    int32_t charLen = 0;
    for (int32_t pos = offset; pos < end; ) {
        pos += utf8ByteCount(src[pos]);
        charLen++;
    }
    jbyteArray ret = env->newByteArray(isLatin1 ? (uint32_t)charLen : ((uint32_t)charLen << 1));
    if (ret == NULL)
        return NULL;

    src = (const uint8_t *)utf8Value->getData();
    uint8_t *dst = (uint8_t *)ret->getData();
    if (isLatin1) {
        if (charLen == count) {
            if (count > 0)
                memcpy(dst, src + offset, (size_t)count);
        }
        else {
            int32_t pos = offset;
            for (int32_t i = 0; i < charLen; i++) {
                int32_t bc;
                dst[i] = (uint8_t)utf8DecodeAt(src, pos, end, bc);
                pos += bc;
            }
        }
    }
    else {
        int32_t pos = offset;
        for (int32_t i = 0; i < charLen; i++) {
            int32_t bc;
            writeU16(dst, i, (uint16_t)utf8DecodeAt(src, pos, end, bc));
            pos += bc;
        }
    }
    return ret;
}

jchar NativeString_CharAt(FNIEnv *env, jstring obj, jint index) {
    uint8_t coder = obj->getCoder();
    JByteArray *val = obj->getValue();
    int32_t len = (int32_t)(val->getLength() >> coder);
    if (index < 0 || index >= len) {
        env->throwNew(env->findClass("java/lang/StringIndexOutOfBoundsException"), "Index %d out of bounds for length %d", index, len);
        return 0;
    }
    const uint8_t *data = (const uint8_t *)val->getData();
    return (coder == LATIN1) ? (jchar)data[index] : (jchar)readU16(data, index);
}

jint NativeString_CodePointAt(FNIEnv *env, jstring obj, jint index) {
    uint8_t coder = obj->getCoder();
    JByteArray *val = obj->getValue();
    int32_t len = (int32_t)(val->getLength() >> coder);
    if (index < 0 || index >= len) {
        env->throwNew(env->findClass("java/lang/StringIndexOutOfBoundsException"), "Index %d out of bounds for length %d", index, len);
        return 0;
    }
    const uint8_t *data = (const uint8_t *)val->getData();
    if (coder == LATIN1)
        return (jint)data[index];
    uint16_t c1 = readU16(data, index);
    if (c1 >= 0xD800 && c1 <= 0xDBFF && index + 1 < len) {
        uint16_t c2 = readU16(data, index + 1);
        if (c2 >= 0xDC00 && c2 <= 0xDFFF)
            return (((int32_t)(c1 - 0xD800) << 10) | (int32_t)(c2 - 0xDC00)) + 0x10000;
    }
    return (jint)c1;
}

jbool NativeString_StartsWith(FNIEnv *env, jstring obj, jstring prefix, jint toffset) {
    if (prefix == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return false;
    }
    uint8_t tcoder = obj->getCoder();
    uint8_t pcoder = prefix->getCoder();
    JByteArray *tval = obj->getValue();
    JByteArray *pval = prefix->getValue();
    int32_t tlen = (int32_t)(tval->getLength() >> tcoder);
    int32_t plen = (int32_t)(pval->getLength() >> pcoder);
    if (toffset < 0 || toffset > tlen - plen)
        return false;
    if (plen == 0)
        return true;

    const uint8_t *tdata = (const uint8_t *)tval->getData();
    const uint8_t *pdata = (const uint8_t *)pval->getData();
    if (tcoder == pcoder)
        return memcmp(tdata + ((size_t)toffset << tcoder), pdata, (size_t)plen << tcoder) == 0;
    if (tcoder == LATIN1) {
        for (int32_t i = 0; i < plen; i++) {
            if (tdata[toffset + i] != readU16(pdata, i))
                return false;
        }
        return true;
    }
    for (int32_t i = 0; i < plen; i++) {
        if (readU16(tdata, toffset + i) != pdata[i])
            return false;
    }
    return true;
}

jbool NativeString_StartsWith0(FNIEnv *env, jstring obj, jstring prefix) {
    return NativeString_StartsWith(env, obj, prefix, 0);
}

jint NativeString_IndexOfCharFrom(FNIEnv *env, jstring obj, jint ch, jint fromIndex) {
    (void)env;
    uint8_t coder = obj->getCoder();
    JByteArray *val = obj->getValue();
    int32_t len = (int32_t)(val->getLength() >> coder);
    if (fromIndex < 0)
        fromIndex = 0;
    if (fromIndex >= len || ch < 0)
        return -1;

    const uint8_t *data = (const uint8_t *)val->getData();
    if (ch < 0x10000) {
        if (coder == LATIN1) {
            if (ch > 0xFF)
                return -1;
            const uint8_t *p = (const uint8_t *)memchr(data + fromIndex, (uint8_t)ch, (size_t)(len - fromIndex));
            return (p != NULL) ? (jint)(p - data) : -1;
        }
        uint16_t target = (uint16_t)ch;
        for (int32_t i = fromIndex; i < len; i++) {
            if (readU16(data, i) == target)
                return i;
        }
        return -1;
    }
    if (ch <= 0x10FFFF && coder == UTF16) {
        uint16_t hi = (uint16_t)(((ch - 0x10000) >> 10) + 0xD800);
        uint16_t lo = (uint16_t)(((ch - 0x10000) & 0x3FF) + 0xDC00);
        int32_t last = len - 1;
        for (int32_t i = fromIndex; i < last; i++) {
            if (readU16(data, i) == hi && readU16(data, i + 1) == lo)
                return i;
        }
    }
    return -1;
}

jint NativeString_IndexOfChar(FNIEnv *env, jstring obj, jint ch) {
    return NativeString_IndexOfCharFrom(env, obj, ch, 0);
}

jint NativeString_IndexOfStrFrom(FNIEnv *env, jstring obj, jstring str, jint fromIndex) {
    if (str == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return -1;
    }
    uint8_t vcoder = obj->getCoder();
    uint8_t scoder = str->getCoder();
    JByteArray *vval = obj->getValue();
    JByteArray *sval = str->getValue();
    int32_t vlen = (int32_t)(vval->getLength() >> vcoder);
    int32_t slen = (int32_t)(sval->getLength() >> scoder);

    if (fromIndex < 0)
        fromIndex = 0;
    if (fromIndex >= vlen)
        return (slen == 0) ? vlen : -1;
    if (slen == 0)
        return fromIndex;
    if (slen > vlen - fromIndex)
        return -1;

    const uint8_t *vdata = (const uint8_t *)vval->getData();
    const uint8_t *sdata = (const uint8_t *)sval->getData();
    int32_t max = vlen - slen;

    if (vcoder == LATIN1 && scoder == LATIN1) {
        uint8_t first = sdata[0];
        for (int32_t i = fromIndex; i <= max; i++) {
            const uint8_t *p = (const uint8_t *)memchr(vdata + i, first, (size_t)(max - i + 1));
            if (p == NULL)
                return -1;
            i = (int32_t)(p - vdata);
            if (slen == 1 || memcmp(p + 1, sdata + 1, (size_t)(slen - 1)) == 0)
                return i;
        }
        return -1;
    }
    if (vcoder == UTF16 && scoder == UTF16) {
        uint16_t first = readU16(sdata, 0);
        size_t restBytes = (size_t)(slen - 1) << 1;
        for (int32_t i = fromIndex; i <= max; i++) {
            if (readU16(vdata, i) == first) {
                if (restBytes == 0 || memcmp(vdata + ((size_t)(i + 1) << 1), sdata + 2, restBytes) == 0)
                    return i;
            }
        }
        return -1;
    }
    if (vcoder == UTF16 && scoder == LATIN1) {
        uint16_t first = sdata[0];
        for (int32_t i = fromIndex; i <= max; i++) {
            if (readU16(vdata, i) == first) {
                int32_t k = 1;
                while (k < slen && readU16(vdata, i + k) == sdata[k])
                    k++;
                if (k == slen)
                    return i;
            }
        }
        return -1;
    }
    uint16_t first = readU16(sdata, 0);
    if (first > 0xFF)
        return -1;
    for (int32_t i = fromIndex; i <= max; i++) {
        const uint8_t *p = (const uint8_t *)memchr(vdata + i, (uint8_t)first, (size_t)(max - i + 1));
        if (p == NULL)
            return -1;
        i = (int32_t)(p - vdata);
        int32_t k = 1;
        while (k < slen && vdata[i + k] == readU16(sdata, k))
            k++;
        if (k == slen)
            return i;
    }
    return -1;
}

jint NativeString_IndexOfStr(FNIEnv *env, jstring obj, jstring str) {
    return NativeString_IndexOfStrFrom(env, obj, str, 0);
}

jint NativeString_LastIndexOfCharFrom(FNIEnv *env, jstring obj, jint ch, jint fromIndex) {
    (void)env;
    uint8_t coder = obj->getCoder();
    JByteArray *val = obj->getValue();
    int32_t len = (int32_t)(val->getLength() >> coder);
    if (fromIndex < 0 || len == 0 || ch < 0)
        return -1;
    if (fromIndex >= len)
        fromIndex = len - 1;

    const uint8_t *data = (const uint8_t *)val->getData();
    if (ch < 0x10000) {
        if (coder == LATIN1) {
            if (ch > 0xFF)
                return -1;
            uint8_t target = (uint8_t)ch;
            for (int32_t i = fromIndex; i >= 0; i--) {
                if (data[i] == target)
                    return i;
            }
            return -1;
        }
        uint16_t target = (uint16_t)ch;
        for (int32_t i = fromIndex; i >= 0; i--) {
            if (readU16(data, i) == target)
                return i;
        }
        return -1;
    }
    if (ch <= 0x10FFFF && coder == UTF16 && len >= 2) {
        uint16_t hi = (uint16_t)(((ch - 0x10000) >> 10) + 0xD800);
        uint16_t lo = (uint16_t)(((ch - 0x10000) & 0x3FF) + 0xDC00);
        int32_t start = (fromIndex < len - 1) ? fromIndex : (len - 2);
        for (int32_t i = start; i >= 0; i--) {
            if (readU16(data, i) == hi && readU16(data, i + 1) == lo)
                return i;
        }
    }
    return -1;
}

jint NativeString_LastIndexOfChar(FNIEnv *env, jstring obj, jint ch) {
    int32_t len = (int32_t)(obj->getValue()->getLength() >> obj->getCoder());
    return NativeString_LastIndexOfCharFrom(env, obj, ch, len - 1);
}

jint NativeString_LastIndexOfStrFrom(FNIEnv *env, jstring obj, jstring str, jint fromIndex) {
    if (str == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return -1;
    }
    uint8_t vcoder = obj->getCoder();
    uint8_t scoder = str->getCoder();
    JByteArray *vval = obj->getValue();
    JByteArray *sval = str->getValue();
    int32_t vlen = (int32_t)(vval->getLength() >> vcoder);
    int32_t slen = (int32_t)(sval->getLength() >> scoder);
    int32_t rightIndex = vlen - slen;

    if (fromIndex < 0 || rightIndex < 0)
        return -1;
    if (fromIndex > rightIndex)
        fromIndex = rightIndex;
    if (slen == 0)
        return fromIndex;

    const uint8_t *vdata = (const uint8_t *)vval->getData();
    const uint8_t *sdata = (const uint8_t *)sval->getData();

    if (vcoder == LATIN1 && scoder == LATIN1) {
        uint8_t first = sdata[0];
        for (int32_t i = fromIndex; i >= 0; i--) {
            if (vdata[i] == first && (slen == 1 || memcmp(vdata + i + 1, sdata + 1, (size_t)(slen - 1)) == 0))
                return i;
        }
        return -1;
    }
    if (vcoder == UTF16 && scoder == UTF16) {
        uint16_t first = readU16(sdata, 0);
        size_t restBytes = (size_t)(slen - 1) << 1;
        for (int32_t i = fromIndex; i >= 0; i--) {
            if (readU16(vdata, i) == first) {
                if (restBytes == 0 || memcmp(vdata + ((size_t)(i + 1) << 1), sdata + 2, restBytes) == 0)
                    return i;
            }
        }
        return -1;
    }
    if (vcoder == UTF16 && scoder == LATIN1) {
        uint16_t first = sdata[0];
        for (int32_t i = fromIndex; i >= 0; i--) {
            if (readU16(vdata, i) == first) {
                int32_t k = 1;
                while (k < slen && readU16(vdata, i + k) == sdata[k])
                    k++;
                if (k == slen)
                    return i;
            }
        }
        return -1;
    }
    uint16_t first = readU16(sdata, 0);
    if (first > 0xFF)
        return -1;
    for (int32_t i = fromIndex; i >= 0; i--) {
        if (vdata[i] == (uint8_t)first) {
            int32_t k = 1;
            while (k < slen && vdata[i + k] == readU16(sdata, k))
                k++;
            if (k == slen)
                return i;
        }
    }
    return -1;
}

jint NativeString_LastIndexOfStr(FNIEnv *env, jstring obj, jstring str) {
    int32_t len = (int32_t)(obj->getValue()->getLength() >> obj->getCoder());
    return NativeString_LastIndexOfStrFrom(env, obj, str, len);
}

jvoid NativeString_GetChars(FNIEnv *env, jstring obj, jint srcBegin, jint srcEnd, jcharArray dst, jint dstBegin) {
    uint8_t coder = obj->getCoder();
    JByteArray *val = obj->getValue();
    int32_t len = (int32_t)(val->getLength() >> coder);
    if (srcBegin < 0 || srcEnd > len || srcBegin > srcEnd) {
        env->throwNew(env->findClass("java/lang/StringIndexOutOfBoundsException"), "Range [%d, %d) out of bounds for length %d", srcBegin, srcEnd, len);
        return;
    }
    if (dst == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return;
    }
    int32_t count = srcEnd - srcBegin;
    int32_t dstLen = (int32_t)dst->getLength();
    if (dstBegin < 0 || dstBegin > dstLen - count) {
        env->throwNew(env->findClass("java/lang/ArrayIndexOutOfBoundsException"), "Range [%d, %d + %d) out of bounds for length %d", dstBegin, dstBegin, count, dstLen);
        return;
    }
    if (count == 0)
        return;

    const uint8_t *srcData = (const uint8_t *)val->getData();
    uint16_t *dstData = dst->getData() + dstBegin;
    if (coder == LATIN1) {
        for (int32_t i = 0; i < count; i++)
            dstData[i] = srcData[srcBegin + i];
    }
    else {
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        memcpy(dstData, srcData + ((size_t)srcBegin << 1), (size_t)count << 1);
#else
        for (int32_t i = 0; i < count; i++)
            dstData[i] = readU16(srcData, srcBegin + i);
#endif
    }
}

jbyteArray NativeString_GetBytes(FNIEnv *env, jstring obj) {
    uint8_t coder = obj->getCoder();
    JByteArray *val = obj->getValue();
    int32_t len = (int32_t)(val->getLength() >> coder);
    const uint8_t *src = (const uint8_t *)val->getData();
    uint32_t outLen = 0;

    if (coder == LATIN1) {
        for (int32_t i = 0; i < len; i++)
            outLen += (src[i] < 0x80) ? 1 : 2;
    }
    else {
        for (int32_t i = 0; i < len; i++) {
            uint16_t c = readU16(src, i);
            outLen += (c < 0x80) ? 1 : ((c < 0x0800) ? 2 : 3);
        }
    }

    jbyteArray ret = env->newByteArray(outLen);
    if (ret == NULL)
        return NULL;

    src = (const uint8_t *)val->getData();
    uint8_t *dst = (uint8_t *)ret->getData();
    if (coder == LATIN1) {
        if (outLen == (uint32_t)len) {
            if (outLen > 0)
                memcpy(dst, src, outLen);
        }
        else {
            uint32_t idx = 0;
            for (int32_t i = 0; i < len; i++) {
                uint8_t c = src[i];
                if (c < 0x80) {
                    dst[idx++] = c;
                }
                else {
                    dst[idx++] = (uint8_t)(0xC0 | (c >> 6));
                    dst[idx++] = (uint8_t)(0x80 | (c & 0x3F));
                }
            }
        }
    }
    else {
        uint32_t idx = 0;
        for (int32_t i = 0; i < len; i++) {
            uint16_t c = readU16(src, i);
            if (c < 0x80) {
                dst[idx++] = (uint8_t)c;
            }
            else if (c < 0x0800) {
                dst[idx++] = (uint8_t)(0xC0 | (c >> 6));
                dst[idx++] = (uint8_t)(0x80 | (c & 0x3F));
            }
            else {
                dst[idx++] = (uint8_t)(0xE0 | (c >> 12));
                dst[idx++] = (uint8_t)(0x80 | ((c >> 6) & 0x3F));
                dst[idx++] = (uint8_t)(0x80 | (c & 0x3F));
            }
        }
    }
    return ret;
}

jcharArray NativeString_ToCharArray(FNIEnv *env, jstring obj) {
    uint8_t coder = obj->getCoder();
    JByteArray *val = obj->getValue();
    int32_t len = (int32_t)(val->getLength() >> coder);
    jcharArray ret = env->newCharArray((uint32_t)len);
    if (ret == NULL)
        return NULL;
    if (len > 0) {
        const uint8_t *src = (const uint8_t *)val->getData();
        uint16_t *dst = ret->getData();
        if (coder == LATIN1) {
            for (int32_t i = 0; i < len; i++)
                dst[i] = src[i];
        }
        else {
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            memcpy(dst, src, (size_t)len << 1);
#else
            for (int32_t i = 0; i < len; i++)
                dst[i] = readU16(src, i);
#endif
        }
    }
    return ret;
}

jbool NativeString_Equals(FNIEnv *env, jstring obj, jobject anObject) {
    (void)env;
    if (obj == anObject)
        return true;
    if (anObject == NULL || anObject->type != obj->type)
        return false;

    jstring other = (jstring)anObject;
    uint32_t h1 = obj->getHash();
    uint32_t h2 = other->getHash();
    if (h1 != 0 && h2 != 0 && h1 != h2)
        return false;

    uint8_t c1 = obj->getCoder();
    uint8_t c2 = other->getCoder();
    JByteArray *v1Arr = obj->getValue();
    JByteArray *v2Arr = other->getValue();
    int32_t len1 = (int32_t)(v1Arr->getLength() >> c1);
    int32_t len2 = (int32_t)(v2Arr->getLength() >> c2);
    if (len1 != len2)
        return false;
    if (len1 == 0)
        return true;

    const uint8_t *v1 = (const uint8_t *)v1Arr->getData();
    const uint8_t *v2 = (const uint8_t *)v2Arr->getData();
    if (c1 == c2)
        return memcmp(v1, v2, (size_t)len1 << c1) == 0;
    if (c1 == LATIN1) {
        for (int32_t i = 0; i < len1; i++) {
            if (v1[i] != readU16(v2, i))
                return false;
        }
        return true;
    }
    for (int32_t i = 0; i < len1; i++) {
        if (readU16(v1, i) != v2[i])
            return false;
    }
    return true;
}

jint NativeString_CompareTo(FNIEnv *env, jstring obj, jstring anotherString) {
    if (anotherString == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return 0;
    }
    if (obj == anotherString)
        return 0;

    uint8_t c1 = obj->getCoder();
    uint8_t c2 = anotherString->getCoder();
    JByteArray *v1Arr = obj->getValue();
    JByteArray *v2Arr = anotherString->getValue();
    int32_t len1 = (int32_t)(v1Arr->getLength() >> c1);
    int32_t len2 = (int32_t)(v2Arr->getLength() >> c2);
    int32_t lim = (len1 < len2) ? len1 : len2;
    const uint8_t *v1 = (const uint8_t *)v1Arr->getData();
    const uint8_t *v2 = (const uint8_t *)v2Arr->getData();

    if (c1 == LATIN1 && c2 == LATIN1) {
        for (int32_t i = 0; i < lim; i++) {
            if (v1[i] != v2[i])
                return (int32_t)v1[i] - (int32_t)v2[i];
        }
    }
    else if (c1 == UTF16 && c2 == UTF16) {
        for (int32_t i = 0; i < lim; i++) {
            uint16_t ch1 = readU16(v1, i);
            uint16_t ch2 = readU16(v2, i);
            if (ch1 != ch2)
                return (int32_t)ch1 - (int32_t)ch2;
        }
    }
    else if (c1 == LATIN1) {
        for (int32_t i = 0; i < lim; i++) {
            uint16_t ch1 = v1[i];
            uint16_t ch2 = readU16(v2, i);
            if (ch1 != ch2)
                return (int32_t)ch1 - (int32_t)ch2;
        }
    }
    else {
        for (int32_t i = 0; i < lim; i++) {
            uint16_t ch1 = readU16(v1, i);
            uint16_t ch2 = v2[i];
            if (ch1 != ch2)
                return (int32_t)ch1 - (int32_t)ch2;
        }
    }
    return len1 - len2;
}

jint NativeString_CompareToIgnoreCase(FNIEnv *env, jstring obj, jstring str) {
    if (str == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return 0;
    }
    if (obj == str)
        return 0;

    uint8_t c1 = obj->getCoder();
    uint8_t c2 = str->getCoder();
    JByteArray *v1Arr = obj->getValue();
    JByteArray *v2Arr = str->getValue();
    int32_t len1 = (int32_t)(v1Arr->getLength() >> c1);
    int32_t len2 = (int32_t)(v2Arr->getLength() >> c2);
    int32_t lim = (len1 < len2) ? len1 : len2;
    const uint8_t *v1 = (const uint8_t *)v1Arr->getData();
    const uint8_t *v2 = (const uint8_t *)v2Arr->getData();

    for (int32_t i = 0; i < lim; i++) {
        uint16_t ch1 = (c1 == LATIN1) ? v1[i] : readU16(v1, i);
        uint16_t ch2 = (c2 == LATIN1) ? v2[i] : readU16(v2, i);
        if (ch1 != ch2) {
            uint16_t f1 = foldChar(env, ch1);
            uint16_t f2 = foldChar(env, ch2);
            if (f1 != f2)
                return (int32_t)f1 - (int32_t)f2;
        }
    }
    return len1 - len2;
}

jbool NativeString_RegionMatchesCI(FNIEnv *env, jstring obj, jbool ignoreCase, jint toffset, jstring other, jint ooffset, jint len) {
    if (other == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return false;
    }
    uint8_t tcoder = obj->getCoder();
    uint8_t ocoder = other->getCoder();
    JByteArray *tval = obj->getValue();
    JByteArray *oval = other->getValue();
    int32_t tlen = (int32_t)(tval->getLength() >> tcoder);
    int32_t olen = (int32_t)(oval->getLength() >> ocoder);

    if (ooffset < 0 || toffset < 0 || (int64_t)toffset > (int64_t)tlen - len || (int64_t)ooffset > (int64_t)olen - len)
        return false;
    if (len <= 0)
        return true;

    const uint8_t *tdata = (const uint8_t *)tval->getData();
    const uint8_t *odata = (const uint8_t *)oval->getData();

    if (!ignoreCase) {
        if (tcoder == ocoder)
            return memcmp(tdata + ((size_t)toffset << tcoder), odata + ((size_t)ooffset << ocoder), (size_t)len << tcoder) == 0;
        if (tcoder == LATIN1) {
            for (int32_t i = 0; i < len; i++) {
                if (tdata[toffset + i] != readU16(odata, ooffset + i))
                    return false;
            }
            return true;
        }
        for (int32_t i = 0; i < len; i++) {
            if (readU16(tdata, toffset + i) != odata[ooffset + i])
                return false;
        }
        return true;
    }

    for (int32_t i = 0; i < len; i++) {
        uint16_t ch1 = (tcoder == LATIN1) ? tdata[toffset + i] : readU16(tdata, toffset + i);
        uint16_t ch2 = (ocoder == LATIN1) ? odata[ooffset + i] : readU16(odata, ooffset + i);
        if (ch1 != ch2 && foldChar(env, ch1) != foldChar(env, ch2))
            return false;
    }
    return true;
}

jbool NativeString_RegionMatches(FNIEnv *env, jstring obj, jint toffset, jstring other, jint ooffset, jint len) {
    return NativeString_RegionMatchesCI(env, obj, false, toffset, other, ooffset, len);
}

jint NativeString_HashCode(FNIEnv *env, jstring obj) {
    (void)env;
    return (jint)obj->getHashCode();
}

jstring NativeString_Intern(FNIEnv *env, jstring obj) {
    return ((FExec *)env)->getFlint()->getConstString((FExec *)env, obj);
}
