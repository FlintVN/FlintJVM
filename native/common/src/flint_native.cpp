
#include <string.h>
#include "flint_method_info.h"
#include "flint_system_api.h"
#include "flint_class_loader.h"
#include "flint_native.h"
#include "flint_native_math.h"
#include "flint_native_class.h"
#include "flint_native_array.h"
#include "flint_native_float.h"
#include "flint_native_double.h"
#include "flint_native_integer.h"
#include "flint_native_long.h"
#include "flint_native_object.h"
#include "flint_native_string.h"
#include "flint_native_abstract_string_builder.h"
#include "flint_native_arrays.h"
#include "flint_native_arrays_support.h"
#include "flint_native_system.h"
#include "flint_native_thread.h"
#include "flint_native_method.h"
#include "flint_native_runtime.h"
#include "flint_native_character.h"
#include "flint_native_reflection.h"
#include "flint_native_constructor.h"
#include "flint_native_file.h"
#include "flint_native_file_descriptor.h"
#include "flint_native_file_input_stream.h"
#include "flint_native_file_output_stream.h"
#include "flint_native_random_access_file.h"
#include "flint_native_crc32.h"
#include "flint_native_inflater.h"

#if FLINT_API_NET_ENABLED
#include "flint_native_tls_socket.h"
#include "flint_native_flint_socket_impl.h"
#include "flint_native_flint_inet_address_impl.h"
#include "flint_native_flint_socket_input_stream.h"
#include "flint_native_flint_socket_output_stream.h"
#include "flint_native_flint_datagram_socket_impl.h"
#endif /* FLINT_API_NET_ENABLED */

#include "flint_native_font.h"
#include "flint_native_graphics.h"
#include "flint_native_rgb565_image.h"
#include "flint_native_image_decoder.h"
#include "flint_native_rgb565_graphics.h"
#include "flint_native_rgb565_graphics_factory.h"

static constexpr NativeClass BASE_NATIVE_CLASS_LIST[] = {
    NATIVE_CLASS("java/lang/Math",                       mathMethods),
    NATIVE_CLASS("java/lang/Class",                      classMethods),
    NATIVE_CLASS("java/lang/reflect/Array",              arrayMethods),
    NATIVE_CLASS("java/lang/Float",                      floatMethods),
    NATIVE_CLASS("java/lang/Double",                     doubleMethods),
    NATIVE_CLASS("java/lang/Integer",                    integerMethods),
    NATIVE_CLASS("java/lang/Long",                       longMethods),
    NATIVE_CLASS("java/lang/Object",                     objectMethods),
    NATIVE_CLASS("java/lang/String",                     stringMethods),
    NATIVE_CLASS("java/lang/AbstractStringBuilder",      abstractStringBuilderMethods),
    NATIVE_CLASS("java/util/Arrays",                     arraysMethods),
    NATIVE_CLASS("jdk/internal/util/ArraysSupport",      arraysSupportMethods),
    NATIVE_CLASS("java/lang/System",                     systemMethods),
    NATIVE_CLASS("java/lang/Thread",                     threadMethods),
    NATIVE_CLASS("java/lang/Runtime",                    runtimeMethods),
    NATIVE_CLASS("java/lang/Character",                  characterMethods),
    NATIVE_CLASS("java/lang/reflect/Method",             methodMethods),
    NATIVE_CLASS("java/lang/reflect/Constructor",        constructorMethods),
    NATIVE_CLASS("java/io/File",                         fileMethods),
    NATIVE_CLASS("java/io/FileDescriptor",               fileDescriptorMethods),
    NATIVE_CLASS("java/io/FileInputStream",              fileInputStreamMethods),
    NATIVE_CLASS("java/io/FileOutputStream",             fileOutputStreamMethods),
    NATIVE_CLASS("java/io/RandomAccessFile",             randomAccessFileMethods),
    NATIVE_CLASS("jdk/internal/reflect/Reflection",      reflectionMethods),
    NATIVE_CLASS("java/util/zip/CRC32",                  crc32Methods),
    NATIVE_CLASS("java/util/zip/Inflater",               inflaterMethods),

#if FLINT_API_NET_ENABLED
    NATIVE_CLASS("flint/net/TlsSocket",                  tlsSocketMethods),
    NATIVE_CLASS("flint/net/FlintSocketImpl",            flintSocketImplMethods),
    NATIVE_CLASS("flint/net/FlintInetAddressImpl",       flintInetAddressImplMethods),
    NATIVE_CLASS("flint/net/FlintSocketInputStream",     flintSocketInputStreamMethods),
    NATIVE_CLASS("flint/net/FlintSocketOutputStream",    flintSocketOutputStreamMethods),
    NATIVE_CLASS("flint/net/FlintDatagramSocketImpl",    flintDatagramSocketImplMethods),
#endif /* FLINT_API_NET_ENABLED */

    NATIVE_CLASS("flint/drawing/Font",                   fontMethods),
    NATIVE_CLASS("flint/drawing/Graphics",               graphicsMethods),
    NATIVE_CLASS("flint/drawing/Rgb565Image",            rgb565ImageMethods),
    NATIVE_CLASS("flint/drawing/ImageDecoder",           imageDecoderMethods),
    NATIVE_CLASS("flint/drawing/Rgb565Graphics",         rgb565GraphicsMethods),
    NATIVE_CLASS("flint/drawing/Rgb565Graphics$Factory", rgb565GraphicsFactoryMethods),
};

JNMPtr NativeClass::findNativeMethod(MethodInfo *methodInfo) {
    uint32_t classNameHash = methodInfo->loader->getHashKey();
    for (uint32_t i = 0; i < LENGTH(BASE_NATIVE_CLASS_LIST); i++) {
        const NativeClass *nativeCls = &BASE_NATIVE_CLASS_LIST[i];
        if (
            classNameHash == nativeCls->hash &&
            strcmp(nativeCls->className, methodInfo->loader->getName()) == 0
        ) {
            for (uint32_t k = 0; k < nativeCls->methodCount; k++) {
                if (
                    nativeCls->methods[k].hash == methodInfo->hash &&
                    strcmp(nativeCls->methods[k].name, methodInfo->name) == 0 &&
                    strcmp(nativeCls->methods[k].desc, methodInfo->desc) == 0
                ) {
                    return (JNMPtr)nativeCls->methods[k].methodPtr;
                }
            }
            break;
        }
    }
    return FlintAPI::System::findNativeMethod(methodInfo);
}
