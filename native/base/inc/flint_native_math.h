
#ifndef __FLINT_NATIVE_MATH_H
#define __FLINT_NATIVE_MATH_H

#include "flint_native.h"

jdouble NativeMath_Sin(FNIEnv *env, jdouble a);
jdouble NativeMath_Cos(FNIEnv *env, jdouble a);
jdouble NativeMath_Tan(FNIEnv *env, jdouble a);
jdouble NativeMath_Asin(FNIEnv *env, jdouble a);
jdouble NativeMath_Acos(FNIEnv *env, jdouble a);
jdouble NativeMath_Atan(FNIEnv *env, jdouble a);
jdouble NativeMath_ToRadians(FNIEnv *env, jdouble angdeg);
jdouble NativeMath_ToDegrees(FNIEnv *env, jdouble angrad);
jdouble NativeMath_Exp(FNIEnv *env, jdouble a);
jdouble NativeMath_Log(FNIEnv *env, jdouble a);
jdouble NativeMath_Log10(FNIEnv *env, jdouble a);
jdouble NativeMath_Sqrt(FNIEnv *env, jdouble a);
jdouble NativeMath_Cbrt(FNIEnv *env, jdouble a);
jdouble NativeMath_IEEEremainder(FNIEnv *env, jdouble f1, jdouble f2);
jdouble NativeMath_Ceil(FNIEnv *env, jdouble a);
jdouble NativeMath_Floor(FNIEnv *env, jdouble a);
jdouble NativeMath_Rint(FNIEnv *env, jdouble a);
jdouble NativeMath_Atan2(FNIEnv *env, jdouble y, jdouble x);
jdouble NativeMath_Pow(FNIEnv *env, jdouble a, jdouble b);
jint NativeMath_RoundF(FNIEnv *env, jfloat a);
jlong NativeMath_RoundD(FNIEnv *env, jdouble a);
jint NativeMath_AddExactI(FNIEnv *env, jint x, jint y);
jlong NativeMath_AddExactL(FNIEnv *env, jlong x, jlong y);
jint NativeMath_SubtractExactI(FNIEnv *env, jint x, jint y);
jlong NativeMath_SubtractExactL(FNIEnv *env, jlong x, jlong y);
jint NativeMath_MultiplyExactI(FNIEnv *env, jint x, jint y);
jlong NativeMath_MultiplyExactLI(FNIEnv *env, jlong x, jint y);
jlong NativeMath_MultiplyExactL(FNIEnv *env, jlong x, jlong y);
jint NativeMath_DivideExactI(FNIEnv *env, jint x, jint y);
jlong NativeMath_DivideExactL(FNIEnv *env, jlong x, jlong y);
jint NativeMath_FloorDivExactI(FNIEnv *env, jint x, jint y);
jlong NativeMath_FloorDivExactL(FNIEnv *env, jlong x, jlong y);
jint NativeMath_CeilDivExactI(FNIEnv *env, jint x, jint y);
jlong NativeMath_CeilDivExactL(FNIEnv *env, jlong x, jlong y);
jint NativeMath_IncrementExactI(FNIEnv *env, jint a);
jlong NativeMath_IncrementExactL(FNIEnv *env, jlong a);
jint NativeMath_DecrementExactI(FNIEnv *env, jint a);
jlong NativeMath_DecrementExactL(FNIEnv *env, jlong a);
jint NativeMath_NegateExactI(FNIEnv *env, jint a);
jlong NativeMath_NegateExactL(FNIEnv *env, jlong a);
jint NativeMath_ToIntExact(FNIEnv *env, jlong value);
jlong NativeMath_MultiplyFull(FNIEnv *env, jint x, jint y);
jlong NativeMath_MultiplyHigh(FNIEnv *env, jlong x, jlong y);
jlong NativeMath_UnsignedMultiplyHigh(FNIEnv *env, jlong x, jlong y);
jint NativeMath_FloorDivI(FNIEnv *env, jint x, jint y);
jlong NativeMath_FloorDivLI(FNIEnv *env, jlong x, jint y);
jlong NativeMath_FloorDivL(FNIEnv *env, jlong x, jlong y);
jint NativeMath_FloorModI(FNIEnv *env, jint x, jint y);
jint NativeMath_FloorModLI(FNIEnv *env, jlong x, jint y);
jlong NativeMath_FloorModL(FNIEnv *env, jlong x, jlong y);
jint NativeMath_CeilDivI(FNIEnv *env, jint x, jint y);
jlong NativeMath_CeilDivLI(FNIEnv *env, jlong x, jint y);
jlong NativeMath_CeilDivL(FNIEnv *env, jlong x, jlong y);
jint NativeMath_CeilModI(FNIEnv *env, jint x, jint y);
jint NativeMath_CeilModLI(FNIEnv *env, jlong x, jint y);
jlong NativeMath_CeilModL(FNIEnv *env, jlong x, jlong y);
jint NativeMath_AbsI(FNIEnv *env, jint a);
jlong NativeMath_AbsL(FNIEnv *env, jlong a);
jfloat NativeMath_AbsF(FNIEnv *env, jfloat a);
jdouble NativeMath_AbsD(FNIEnv *env, jdouble a);
jint NativeMath_MaxI(FNIEnv *env, jint a, jint b);
jlong NativeMath_MaxL(FNIEnv *env, jlong a, jlong b);
jfloat NativeMath_MaxF(FNIEnv *env, jfloat a, jfloat b);
jdouble NativeMath_MaxD(FNIEnv *env, jdouble a, jdouble b);
jint NativeMath_MinI(FNIEnv *env, jint a, jint b);
jlong NativeMath_MinL(FNIEnv *env, jlong a, jlong b);
jfloat NativeMath_MinF(FNIEnv *env, jfloat a, jfloat b);
jdouble NativeMath_MinD(FNIEnv *env, jdouble a, jdouble b);
jint NativeMath_ClampLI(FNIEnv *env, jlong value, jint min, jint max);
jfloat NativeMath_ClampF(FNIEnv *env, jfloat value, jfloat min, jfloat max);
jdouble NativeMath_SignumD(FNIEnv *env, jdouble d);
jfloat NativeMath_SignumF(FNIEnv *env, jfloat f);
jdouble NativeMath_Sinh(FNIEnv *env, jdouble x);
jdouble NativeMath_Cosh(FNIEnv *env, jdouble x);
jdouble NativeMath_Tanh(FNIEnv *env, jdouble x);
jdouble NativeMath_Hypot(FNIEnv *env, jdouble x, jdouble y);
jdouble NativeMath_Expm1(FNIEnv *env, jdouble x);
jdouble NativeMath_Log1p(FNIEnv *env, jdouble x);
jfloat NativeMath_CopySignF(FNIEnv *env, jfloat magnitude, jfloat sign);
jdouble NativeMath_CopySignD(FNIEnv *env, jdouble magnitude, jdouble sign);
jint NativeMath_GetExponentF(FNIEnv *env, jfloat f);
jint NativeMath_GetExponentD(FNIEnv *env, jdouble d);
jdouble NativeMath_NextAfterD(FNIEnv *env, jdouble start, jdouble direction);
jfloat NativeMath_NextAfterF(FNIEnv *env, jfloat start, jdouble direction);
jdouble NativeMath_NextUpD(FNIEnv *env, jdouble d);
jfloat NativeMath_NextUpF(FNIEnv *env, jfloat f);
jdouble NativeMath_NextDownD(FNIEnv *env, jdouble d);
jfloat NativeMath_NextDownF(FNIEnv *env, jfloat f);
jdouble NativeMath_ScalbD(FNIEnv *env, jdouble d, jint scaleFactor);
jfloat NativeMath_ScalbF(FNIEnv *env, jfloat f, jint scaleFactor);

inline constexpr NativeMethod mathMethods[] = {
    NATIVE_METHOD("sin",                  "(D)D",   NativeMath_Sin),
    NATIVE_METHOD("cos",                  "(D)D",   NativeMath_Cos),
    NATIVE_METHOD("tan",                  "(D)D",   NativeMath_Tan),
    NATIVE_METHOD("asin",                 "(D)D",   NativeMath_Asin),
    NATIVE_METHOD("acos",                 "(D)D",   NativeMath_Acos),
    NATIVE_METHOD("atan",                 "(D)D",   NativeMath_Atan),
    NATIVE_METHOD("toRadians",            "(D)D",   NativeMath_ToRadians),
    NATIVE_METHOD("toDegrees",            "(D)D",   NativeMath_ToDegrees),
    NATIVE_METHOD("exp",                  "(D)D",   NativeMath_Exp),
    NATIVE_METHOD("log",                  "(D)D",   NativeMath_Log),
    NATIVE_METHOD("log10",                "(D)D",   NativeMath_Log10),
    NATIVE_METHOD("sqrt",                 "(D)D",   NativeMath_Sqrt),
    NATIVE_METHOD("cbrt",                 "(D)D",   NativeMath_Cbrt),
    NATIVE_METHOD("IEEEremainder",        "(DD)D",  NativeMath_IEEEremainder),
    NATIVE_METHOD("ceil",                 "(D)D",   NativeMath_Ceil),
    NATIVE_METHOD("floor",                "(D)D",   NativeMath_Floor),
    NATIVE_METHOD("rint",                 "(D)D",   NativeMath_Rint),
    NATIVE_METHOD("atan2",                "(DD)D",  NativeMath_Atan2),
    NATIVE_METHOD("pow",                  "(DD)D",  NativeMath_Pow),
    NATIVE_METHOD("round",                "(F)I",   NativeMath_RoundF),
    NATIVE_METHOD("round",                "(D)J",   NativeMath_RoundD),
    NATIVE_METHOD("addExact",             "(II)I",  NativeMath_AddExactI),
    NATIVE_METHOD("addExact",             "(JJ)J",  NativeMath_AddExactL),
    NATIVE_METHOD("subtractExact",        "(II)I",  NativeMath_SubtractExactI),
    NATIVE_METHOD("subtractExact",        "(JJ)J",  NativeMath_SubtractExactL),
    NATIVE_METHOD("multiplyExact",        "(II)I",  NativeMath_MultiplyExactI),
    NATIVE_METHOD("multiplyExact",        "(JI)J",  NativeMath_MultiplyExactLI),
    NATIVE_METHOD("multiplyExact",        "(JJ)J",  NativeMath_MultiplyExactL),
    NATIVE_METHOD("divideExact",          "(II)I",  NativeMath_DivideExactI),
    NATIVE_METHOD("divideExact",          "(JJ)J",  NativeMath_DivideExactL),
    NATIVE_METHOD("floorDivExact",        "(II)I",  NativeMath_FloorDivExactI),
    NATIVE_METHOD("floorDivExact",        "(JJ)J",  NativeMath_FloorDivExactL),
    NATIVE_METHOD("ceilDivExact",         "(II)I",  NativeMath_CeilDivExactI),
    NATIVE_METHOD("ceilDivExact",         "(JJ)J",  NativeMath_CeilDivExactL),
    NATIVE_METHOD("incrementExact",       "(I)I",   NativeMath_IncrementExactI),
    NATIVE_METHOD("incrementExact",       "(J)J",   NativeMath_IncrementExactL),
    NATIVE_METHOD("decrementExact",       "(I)I",   NativeMath_DecrementExactI),
    NATIVE_METHOD("decrementExact",       "(J)J",   NativeMath_DecrementExactL),
    NATIVE_METHOD("negateExact",          "(I)I",   NativeMath_NegateExactI),
    NATIVE_METHOD("negateExact",          "(J)J",   NativeMath_NegateExactL),
    NATIVE_METHOD("toIntExact",           "(J)I",   NativeMath_ToIntExact),
    NATIVE_METHOD("multiplyFull",         "(II)J",  NativeMath_MultiplyFull),
    NATIVE_METHOD("multiplyHigh",         "(JJ)J",  NativeMath_MultiplyHigh),
    NATIVE_METHOD("unsignedMultiplyHigh", "(JJ)J",  NativeMath_UnsignedMultiplyHigh),
    NATIVE_METHOD("floorDiv",             "(II)I",  NativeMath_FloorDivI),
    NATIVE_METHOD("floorDiv",             "(JI)J",  NativeMath_FloorDivLI),
    NATIVE_METHOD("floorDiv",             "(JJ)J",  NativeMath_FloorDivL),
    NATIVE_METHOD("floorMod",             "(II)I",  NativeMath_FloorModI),
    NATIVE_METHOD("floorMod",             "(JI)I",  NativeMath_FloorModLI),
    NATIVE_METHOD("floorMod",             "(JJ)J",  NativeMath_FloorModL),
    NATIVE_METHOD("ceilDiv",              "(II)I",  NativeMath_CeilDivI),
    NATIVE_METHOD("ceilDiv",              "(JI)J",  NativeMath_CeilDivLI),
    NATIVE_METHOD("ceilDiv",              "(JJ)J",  NativeMath_CeilDivL),
    NATIVE_METHOD("ceilMod",              "(II)I",  NativeMath_CeilModI),
    NATIVE_METHOD("ceilMod",              "(JI)I",  NativeMath_CeilModLI),
    NATIVE_METHOD("ceilMod",              "(JJ)J",  NativeMath_CeilModL),
    NATIVE_METHOD("abs",                  "(I)I",   NativeMath_AbsI),
    NATIVE_METHOD("abs",                  "(J)J",   NativeMath_AbsL),
    NATIVE_METHOD("abs",                  "(F)F",   NativeMath_AbsF),
    NATIVE_METHOD("abs",                  "(D)D",   NativeMath_AbsD),
    NATIVE_METHOD("max",                  "(II)I",  NativeMath_MaxI),
    NATIVE_METHOD("max",                  "(JJ)J",  NativeMath_MaxL),
    NATIVE_METHOD("max",                  "(FF)F",  NativeMath_MaxF),
    NATIVE_METHOD("max",                  "(DD)D",  NativeMath_MaxD),
    NATIVE_METHOD("min",                  "(II)I",  NativeMath_MinI),
    NATIVE_METHOD("min",                  "(JJ)J",  NativeMath_MinL),
    NATIVE_METHOD("min",                  "(FF)F",  NativeMath_MinF),
    NATIVE_METHOD("min",                  "(DD)D",  NativeMath_MinD),
    NATIVE_METHOD("clamp",                "(JII)I", NativeMath_ClampLI),
    NATIVE_METHOD("clamp",                "(FFF)F", NativeMath_ClampF),
    NATIVE_METHOD("signum",               "(D)D",   NativeMath_SignumD),
    NATIVE_METHOD("signum",               "(F)F",   NativeMath_SignumF),
    NATIVE_METHOD("sinh",                 "(D)D",   NativeMath_Sinh),
    NATIVE_METHOD("cosh",                 "(D)D",   NativeMath_Cosh),
    NATIVE_METHOD("tanh",                 "(D)D",   NativeMath_Tanh),
    NATIVE_METHOD("hypot",                "(DD)D",  NativeMath_Hypot),
    NATIVE_METHOD("expm1",                "(D)D",   NativeMath_Expm1),
    NATIVE_METHOD("log1p",                "(D)D",   NativeMath_Log1p),
    NATIVE_METHOD("copySign",             "(FF)F",  NativeMath_CopySignF),
    NATIVE_METHOD("copySign",             "(DD)D",  NativeMath_CopySignD),
    NATIVE_METHOD("getExponent",          "(F)I",   NativeMath_GetExponentF),
    NATIVE_METHOD("getExponent",          "(D)I",   NativeMath_GetExponentD),
    NATIVE_METHOD("nextAfter",            "(DD)D",  NativeMath_NextAfterD),
    NATIVE_METHOD("nextAfter",            "(FD)F",  NativeMath_NextAfterF),
    NATIVE_METHOD("nextUp",               "(D)D",   NativeMath_NextUpD),
    NATIVE_METHOD("nextUp",               "(F)F",   NativeMath_NextUpF),
    NATIVE_METHOD("nextDown",             "(D)D",   NativeMath_NextDownD),
    NATIVE_METHOD("nextDown",             "(F)F",   NativeMath_NextDownF),
    NATIVE_METHOD("scalb",                "(DI)D",  NativeMath_ScalbD),
    NATIVE_METHOD("scalb",                "(FI)F",  NativeMath_ScalbF),
};

#endif /* __FLINT_NATIVE_MATH_H */
