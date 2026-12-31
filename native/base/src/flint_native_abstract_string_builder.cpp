
#include <string.h>
#include "flint.h"
#include "flint_java_string.h"
#include "flint_array_object.h"
#include "flint_native_abstract_string_builder.h"

#define LATIN1  0
#define UTF16   1

typedef class : public JObject {
public:
    jbyteArray getValue() const { return (jbyteArray)getFieldByIndex(0)->getObj(); }
    void setValue(jbyteArray val) { getFieldByIndex(0)->setObj(val); }
    bool getMaybeLatin1() const { return getFieldByIndex(1)->getInt32() != 0; }
    uint8_t getCoder() const { return (uint8_t)getFieldByIndex(2)->getInt32(); }
    void setCoder(uint8_t coder) { getFieldByIndex(2)->setInt32(coder); }
    int32_t getCount() const { return getFieldByIndex(3)->getInt32(); }
    void setCount(int32_t count) { getFieldByIndex(3)->setInt32(count); }
} *JAbstractStringBuilder;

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

static bool ensureCapacityAndCoder(FNIEnv *env, JAbstractStringBuilder sb, int32_t minCapacity, bool needUtf16) {
    uint8_t coder = sb->getCoder();
    jbyteArray oldVal = sb->getValue();
    int32_t count = sb->getCount();
    int32_t oldCap = (int32_t)(oldVal->getLength() >> coder);

    if (coder == LATIN1 && needUtf16) {
        if (count == 0) {
            sb->setCoder(UTF16);
            int32_t utf16Cap = (int32_t)(oldVal->getLength() >> 1);
            if (minCapacity > utf16Cap) {
                jbyteArray newVal = env->newByteArray((uint32_t)(minCapacity + 16) << 1);
                if (newVal == NULL) return false;
                sb->setValue(newVal);
                newVal->clearProtected();
            }
            return true;
        }
        int32_t newCap = (minCapacity > oldCap) ? (minCapacity + 16) : oldCap;
        jbyteArray newVal = env->newByteArray((uint32_t)newCap << 1);
        if (newVal == NULL) return false;
        const uint8_t *src = (const uint8_t *)sb->getValue()->getData();
        uint8_t *dst = (uint8_t *)newVal->getData();
        memset(dst, 0, (size_t)count << 1);
        for (int32_t i = 0; i < count; i++)
            dst[(size_t)i << 1] = src[i];
        sb->setValue(newVal);
        newVal->clearProtected();
        sb->setCoder(UTF16);
        return true;
    }

    if (minCapacity > oldCap) {
        int32_t newCap = minCapacity + 16;
        jbyteArray newVal = env->newByteArray((uint32_t)newCap << coder);
        if (newVal == NULL) return false;
        if (count > 0)
            memcpy(newVal->getData(), sb->getValue()->getData(), (size_t)count << coder);
        sb->setValue(newVal);
        newVal->clearProtected();
    }
    return true;
}

jobject NativeAbstractStringBuilder_AppendString(FNIEnv *env, jobject obj, jstring str) {
    JAbstractStringBuilder sb = (JAbstractStringBuilder)obj;
    int32_t count = sb->getCount();
    if (str == NULL) {
        if (!ensureCapacityAndCoder(env, sb, count + 4, false))
            return NULL;
        uint8_t coder = sb->getCoder();
        uint8_t *dst = (uint8_t *)sb->getValue()->getData();
        if (coder == LATIN1) {
            dst[count]     = 'n';
            dst[count + 1] = 'u';
            dst[count + 2] = 'l';
            dst[count + 3] = 'l';
        }
        else {
            writeU16(dst, count,     'n');
            writeU16(dst, count + 1, 'u');
            writeU16(dst, count + 2, 'l');
            writeU16(dst, count + 3, 'l');
        }
        sb->setCount(count + 4);
        return obj;
    }

    uint8_t scoder = str->getCoder();
    jbyteArray sval = str->getValue();
    int32_t slen = (int32_t)(sval->getLength() >> scoder);
    if (slen == 0)
        return obj;

    if (!ensureCapacityAndCoder(env, sb, count + slen, scoder == UTF16))
        return NULL;

    uint8_t dcoder = sb->getCoder();
    uint8_t *dst = (uint8_t *)sb->getValue()->getData();
    const uint8_t *src = (const uint8_t *)str->getValue()->getData();
    if (dcoder == scoder) {
        memcpy(dst + ((size_t)count << dcoder), src, (size_t)slen << dcoder);
    }
    else {
        for (int32_t i = 0; i < slen; i++)
            writeU16(dst, count + i, src[i]);
    }
    sb->setCount(count + slen);
    return obj;
}

jobject NativeAbstractStringBuilder_AppendChars(FNIEnv *env, jobject obj, jcharArray str, jint offset, jint len) {
    if (str == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return NULL;
    }
    int32_t arrLen = (int32_t)str->getLength();
    if (offset < 0 || len < 0 || offset > arrLen - len) {
        env->throwNew(env->findClass("java/lang/IndexOutOfBoundsException"), "Range [%d, %d + %d) out of bounds for length %d", offset, offset, len, arrLen);
        return NULL;
    }
    if (len == 0)
        return obj;

    JAbstractStringBuilder sb = (JAbstractStringBuilder)obj;
    int32_t count = sb->getCount();
    bool needUtf16 = false;
    if (sb->getCoder() == LATIN1) {
        const uint16_t *chars = str->getData() + offset;
        for (int32_t i = 0; i < len; i++) {
            if (chars[i] > 255) {
                needUtf16 = true;
                break;
            }
        }
    }

    if (!ensureCapacityAndCoder(env, sb, count + len, needUtf16))
        return NULL;

    uint8_t dcoder = sb->getCoder();
    uint8_t *dst = (uint8_t *)sb->getValue()->getData();
    const uint16_t *src = str->getData() + offset;
    if (dcoder == LATIN1) {
        for (int32_t i = 0; i < len; i++)
            dst[count + i] = (uint8_t)src[i];
    }
    else {
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        memcpy(dst + ((size_t)count << 1), src, (size_t)len << 1);
#else
        for (int32_t i = 0; i < len; i++)
            writeU16(dst, count + i, src[i]);
#endif
    }
    sb->setCount(count + len);
    return obj;
}

jobject NativeAbstractStringBuilder_AppendChar(FNIEnv *env, jobject obj, jchar c) {
    JAbstractStringBuilder sb = (JAbstractStringBuilder)obj;
    int32_t count = sb->getCount();
    if (!ensureCapacityAndCoder(env, sb, count + 1, c > 255))
        return NULL;

    uint8_t coder = sb->getCoder();
    uint8_t *dst = (uint8_t *)sb->getValue()->getData();
    if (coder == LATIN1)
        dst[count] = (uint8_t)c;
    else
        writeU16(dst, count, c);
    sb->setCount(count + 1);
    return obj;
}

static jobject appendAscii(FNIEnv *env, jobject obj, const char *str, int32_t len) {
    JAbstractStringBuilder sb = (JAbstractStringBuilder)obj;
    int32_t count = sb->getCount();
    if (!ensureCapacityAndCoder(env, sb, count + len, false))
        return NULL;
    uint8_t coder = sb->getCoder();
    uint8_t *dst = (uint8_t *)sb->getValue()->getData();
    if (coder == LATIN1) {
        memcpy(dst + count, str, (size_t)len);
    }
    else {
        for (int32_t i = 0; i < len; i++)
            writeU16(dst, count + i, (uint8_t)str[i]);
    }
    sb->setCount(count + len);
    return obj;
}

jobject NativeAbstractStringBuilder_AppendInt(FNIEnv *env, jobject obj, jint i) {
    char buf[12];
    char *p = buf + sizeof(buf);
    uint32_t u = (i < 0) ? (0U - (uint32_t)i) : (uint32_t)i;
    do {
        *--p = (char)('0' + (u % 10U));
        u /= 10U;
    } while (u != 0);
    if (i < 0)
        *--p = '-';
    return appendAscii(env, obj, p, (int32_t)((buf + sizeof(buf)) - p));
}

jobject NativeAbstractStringBuilder_AppendLong(FNIEnv *env, jobject obj, jlong l) {
    char buf[24];
    char *p = buf + sizeof(buf);
    int64_t v = (int64_t)l;
    uint64_t u = (v < 0) ? (0ULL - (uint64_t)v) : (uint64_t)v;
    do {
        *--p = (char)('0' + (u % 10ULL));
        u /= 10ULL;
    } while (u != 0);
    if (v < 0)
        *--p = '-';
    return appendAscii(env, obj, p, (int32_t)((buf + sizeof(buf)) - p));
}

jint NativeAbstractStringBuilder_CompareTo(FNIEnv *env, jobject obj, jobject another) {
    if (another == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return 0;
    }
    if (obj == another)
        return 0;

    JAbstractStringBuilder sb1 = (JAbstractStringBuilder)obj;
    JAbstractStringBuilder sb2 = (JAbstractStringBuilder)another;
    int32_t len1 = sb1->getCount();
    int32_t len2 = sb2->getCount();
    int32_t lim = (len1 < len2) ? len1 : len2;
    uint8_t c1 = sb1->getCoder();
    uint8_t c2 = sb2->getCoder();
    const uint8_t *v1 = (const uint8_t *)sb1->getValue()->getData();
    const uint8_t *v2 = (const uint8_t *)sb2->getValue()->getData();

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

jvoid NativeAbstractStringBuilder_Inflate(FNIEnv *env, jobject obj) {
    JAbstractStringBuilder sb = (JAbstractStringBuilder)obj;
    if (sb->getCoder() == UTF16)
        return;
    jbyteArray oldVal = sb->getValue();
    int32_t count = sb->getCount();
    uint32_t oldLen = oldVal->getLength();
    jbyteArray newVal = env->newByteArray(oldLen << 1);
    if (newVal == NULL)
        return;
    const uint8_t *src = (const uint8_t *)sb->getValue()->getData();
    uint8_t *dst = (uint8_t *)newVal->getData();
    if (count > 0) {
        memset(dst, 0, (size_t)count << 1);
        for (int32_t i = 0; i < count; i++)
            dst[(size_t)i << 1] = src[i];
    }
    sb->setValue(newVal);
    newVal->clearProtected();
    sb->setCoder(UTF16);
}

jchar NativeAbstractStringBuilder_CharAt(FNIEnv *env, jobject obj, jint index) {
    JAbstractStringBuilder sb = (JAbstractStringBuilder)obj;
    int32_t count = sb->getCount();
    if (index < 0 || index >= count) {
        env->throwNew(env->findClass("java/lang/StringIndexOutOfBoundsException"), "Index %d out of bounds for length %d", index, count);
        return 0;
    }
    const uint8_t *data = (const uint8_t *)sb->getValue()->getData();
    return (sb->getCoder() == LATIN1) ? (jchar)data[index] : (jchar)readU16(data, index);
}

jstring NativeAbstractStringBuilder_Substring(FNIEnv *env, jobject obj, jint start, jint end) {
    JAbstractStringBuilder sb = (JAbstractStringBuilder)obj;
    int32_t count = sb->getCount();
    if (start < 0 || start > end || end > count) {
        env->throwNew(env->findClass("java/lang/StringIndexOutOfBoundsException"), "Range [%d, %d) out of bounds for length %d", start, end, count);
        return NULL;
    }

    int32_t len = end - start;
    uint8_t srcCoder = sb->getCoder();
    uint8_t dstCoder = srcCoder;
    if (srcCoder == UTF16 && sb->getMaybeLatin1()) {
        const uint8_t *src = (const uint8_t *)sb->getValue()->getData();
        bool allLatin1 = true;
        for (int32_t i = start; i < end; i++) {
            if (src[((size_t)i << 1) + 1] != 0) {
                allLatin1 = false;
                break;
            }
        }
        if (allLatin1)
            dstCoder = LATIN1;
    }

    FExec *exec = (FExec *)env;
    Flint *flint = exec->getFlint();
    JString *ret = (JString *)flint->newObject(exec, flint->getClassOfString(exec));
    if (ret == NULL)
        return NULL;
    jbyteArray buf = env->newByteArray((uint32_t)len << dstCoder);
    if (buf == NULL) {
        flint->freeObject(ret);
        return NULL;
    }

    if (len > 0) {
        const uint8_t *src = (const uint8_t *)sb->getValue()->getData();
        uint8_t *dst = (uint8_t *)buf->getData();
        if (srcCoder == dstCoder) {
            memcpy(dst, src + ((size_t)start << srcCoder), (size_t)len << srcCoder);
        }
        else {
            for (int32_t i = 0; i < len; i++)
                dst[i] = src[(size_t)(start + i) << 1];
        }
    }

    ret->setValue(buf);
    ret->setCoder(dstCoder);
    ret->setHash(0);
    ret->setHashIsZero(false);
    return ret;
}

jint NativeAbstractStringBuilder_IndexOf(FNIEnv *env, jobject obj, jstring str) {
    if (str == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return -1;
    }
    JAbstractStringBuilder sb = (JAbstractStringBuilder)obj;
    uint8_t vcoder = sb->getCoder();
    uint8_t scoder = str->getCoder();
    int32_t vlen = sb->getCount();
    JByteArray *sval = str->getValue();
    int32_t slen = (int32_t)(sval->getLength() >> scoder);

    if (slen == 0)
        return 0;
    if (slen > vlen)
        return -1;

    const uint8_t *vdata = (const uint8_t *)sb->getValue()->getData();
    const uint8_t *sdata = (const uint8_t *)sval->getData();
    int32_t max = vlen - slen;

    if (vcoder == LATIN1 && scoder == LATIN1) {
        uint8_t first = sdata[0];
        for (int32_t i = 0; i <= max; i++) {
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
        for (int32_t i = 0; i <= max; i++) {
            if (readU16(vdata, i) == first) {
                if (restBytes == 0 || memcmp(vdata + ((size_t)(i + 1) << 1), sdata + 2, restBytes) == 0)
                    return i;
            }
        }
        return -1;
    }
    if (vcoder == UTF16 && scoder == LATIN1) {
        uint16_t first = sdata[0];
        for (int32_t i = 0; i <= max; i++) {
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
    for (int32_t i = 0; i <= max; i++) {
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

jint NativeAbstractStringBuilder_LastIndexOf(FNIEnv *env, jobject obj, jstring str) {
    if (str == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return -1;
    }
    JAbstractStringBuilder sb = (JAbstractStringBuilder)obj;
    uint8_t vcoder = sb->getCoder();
    uint8_t scoder = str->getCoder();
    int32_t vlen = sb->getCount();
    JByteArray *sval = str->getValue();
    int32_t slen = (int32_t)(sval->getLength() >> scoder);
    int32_t rightIndex = vlen - slen;

    if (rightIndex < 0)
        return -1;
    if (slen == 0)
        return vlen;

    const uint8_t *vdata = (const uint8_t *)sb->getValue()->getData();
    const uint8_t *sdata = (const uint8_t *)sval->getData();

    if (vcoder == LATIN1 && scoder == LATIN1) {
        uint8_t first = sdata[0];
        for (int32_t i = rightIndex; i >= 0; i--) {
            if (vdata[i] == first && (slen == 1 || memcmp(vdata + i + 1, sdata + 1, (size_t)(slen - 1)) == 0))
                return i;
        }
        return -1;
    }
    if (vcoder == UTF16 && scoder == UTF16) {
        uint16_t first = readU16(sdata, 0);
        size_t restBytes = (size_t)(slen - 1) << 1;
        for (int32_t i = rightIndex; i >= 0; i--) {
            if (readU16(vdata, i) == first) {
                if (restBytes == 0 || memcmp(vdata + ((size_t)(i + 1) << 1), sdata + 2, restBytes) == 0)
                    return i;
            }
        }
        return -1;
    }
    if (vcoder == UTF16 && scoder == LATIN1) {
        uint16_t first = sdata[0];
        for (int32_t i = rightIndex; i >= 0; i--) {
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
    for (int32_t i = rightIndex; i >= 0; i--) {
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

jvoid NativeAbstractStringBuilder_GetChars(FNIEnv *env, jobject obj, jint srcBegin, jint srcEnd, jcharArray dst, jint dstBegin) {
    JAbstractStringBuilder sb = (JAbstractStringBuilder)obj;
    int32_t count = sb->getCount();
    if (srcBegin < 0 || srcBegin > srcEnd || srcEnd > count) {
        env->throwNew(env->findClass("java/lang/StringIndexOutOfBoundsException"), "Range [%d, %d) out of bounds for length %d", srcBegin, srcEnd, count);
        return;
    }
    if (dst == NULL) {
        env->throwNew(env->findClass("java/lang/NullPointerException"));
        return;
    }
    int32_t n = srcEnd - srcBegin;
    int32_t dstLen = (int32_t)dst->getLength();
    if (dstBegin < 0 || dstBegin > dstLen - n) {
        env->throwNew(env->findClass("java/lang/IndexOutOfBoundsException"), "Range [%d, %d + %d) out of bounds for length %d", dstBegin, dstBegin, n, dstLen);
        return;
    }
    if (n == 0)
        return;

    const uint8_t *srcData = (const uint8_t *)sb->getValue()->getData();
    uint16_t *dstData = dst->getData() + dstBegin;
    if (sb->getCoder() == LATIN1) {
        for (int32_t i = 0; i < n; i++)
            dstData[i] = srcData[srcBegin + i];
    }
    else {
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        memcpy(dstData, srcData + ((size_t)srcBegin << 1), (size_t)n << 1);
#else
        for (int32_t i = 0; i < n; i++)
            dstData[i] = readU16(srcData, srcBegin + i);
#endif
    }
}
