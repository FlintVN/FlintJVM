
#include <string.h>
#include "flint.h"
#include "flint_std.h"
#include "flint_utf8.h"
#include "flint_opcodes.h"
#include "flint_debugger.h"

#define READ_32(_arr)    (          \
    (uint32_t)(_arr)[0] |           \
    ((uint32_t)(_arr)[1] << 8) |    \
    ((uint32_t)(_arr)[2] << 16) |   \
    ((uint32_t)(_arr)[3] << 24)     \
)

#define READ_64(_arr)    (          \
    (uint64_t)(_arr)[0] |           \
    ((uint64_t)(_arr)[1] << 8) |    \
    ((uint64_t)(_arr)[2] << 16) |   \
    ((uint64_t)(_arr)[3] << 24) |   \
    ((uint64_t)(_arr)[4] << 32) |   \
    ((uint64_t)(_arr)[5] << 40) |   \
    ((uint64_t)(_arr)[6] << 48) |   \
    ((uint64_t)(_arr)[7] << 56)     \
)

#if ARCH_32BIT
#define READ_ADDR(_arr)             (uintptr_t)READ_32(_arr)
#else
#define READ_ADDR(_arr)             (uintptr_t)READ_64(_arr)
#endif

BreakPoint::BreakPoint(void) : pc(0), method(NULL) {

}

BreakPoint::BreakPoint(uint8_t opcode, uint32_t pc, MethodInfo *method) : opcode(opcode), pc(pc), method(method) {

}

StackFrame::StackFrame(void) : pc(0), baseSp(0), method(NULL) {

}

StackFrame::StackFrame(uint32_t pc, uint32_t baseSp, MethodInfo *method) : pc(pc), baseSp(baseSp), method(method) {

}

FDbg::FDbg(void) : dbgMutex(), consoleMutex() {
    flint = NULL;
    exec = NULL;
    dirHandle = NULL;
    fileHandle = NULL;
    stepCodeLength = 0;
    consoleOffset = 0;
    consoleLength = 0;
    csr = 0;
    breakPointCount = 0;
    txDataLength = 0;
}

void FDbg::setTarget(Flint *flint) {
    dbgMutex.lock();
    this->flint = flint;
    dbgMutex.unlock();
}

void FDbg::removeTarget(Flint *flint) {
    dbgMutex.lock();
    if (this->flint == flint)
        this->flint = NULL;
    dbgMutex.unlock();
}

void FDbg::consoleWrite(uint8_t *utf8, uint32_t length) {
    consoleMutex.lock();
    while (length) {
        consolePut((uint8_t)*utf8);
        utf8++;
        length--;
    }
    consoleMutex.unlock();
}

void FDbg::consolePut(uint8_t ch) {
    uint32_t nextOffset = (consoleOffset + 1) % sizeof(consoleBuff);
    if (consoleLength == sizeof(consoleBuff))
        consoleLength -= Utf8EncodeSize(consoleBuff[nextOffset]);
    consoleBuff[consoleOffset] = ch;
    consoleOffset = nextOffset;
    if (consoleLength < sizeof(consoleBuff))
        consoleLength++;
}

void FDbg::consoleClear(void) {
    consoleOffset = 0;
    consoleLength = 0;
}

void FDbg::clearTxBuffer(void) {
    txDataLength = 0;
}

void FDbg::initDataFrame(DbgCmd cmd, DbgRespCode responseCode, uint32_t dataLength) {
    dataLength += 7;
    txBuff[0] = 0x00;
    txBuff[1] = (uint8_t)(cmd & 0x3F);
    txBuff[1] |= (uint8_t)(dataLength << 6);
    txBuff[2] = (uint8_t)(dataLength >> 2);
    txBuff[3] = (uint8_t)(dataLength >> 10);
#if ARCH_32BIT
    txBuff[4] = (uint8_t)responseCode & 0x7F;
#else
    txBuff[4] = ((uint8_t)responseCode & 0x7F) | 0x80;
#endif
    txDataLength = 5;
    txDataCrc = Crc16(txBuff, txDataLength);
}

bool FDbg::dataFrameAppend(uint8_t data) {
    if (txDataLength == sizeof(txBuff)) {
        if (!sendData(txBuff, sizeof(txBuff)))
            return false;
        txDataLength = 0;
    }
    txBuff[txDataLength++] = data;
    txDataCrc = Crc16(&data, 1, ~txDataCrc);
    return true;
}

bool FDbg::dataFrameAppend(uint16_t data) {
    if (!dataFrameAppend((uint8_t)data))
        return false;
    return dataFrameAppend((uint8_t)(data >> 8));
}

bool FDbg::dataFrameAppend(uint32_t data) {
    if (!dataFrameAppend((uint8_t)data))
        return false;
    else if (!dataFrameAppend((uint8_t)(data >> 8)))
        return false;
    else if (!dataFrameAppend((uint8_t)(data >> 16)))
        return false;
    return dataFrameAppend((uint8_t)(data >> 24));
}

bool FDbg::dataFrameAppend(uint64_t data) {
    if (!dataFrameAppend((uint8_t)data))
        return false;
    else if (!dataFrameAppend((uint8_t)(data >> 8)))
        return false;
    else if (!dataFrameAppend((uint8_t)(data >> 16)))
        return false;
    else if (!dataFrameAppend((uint8_t)(data >> 24)))
        return false;
    else if (!dataFrameAppend((uint8_t)(data >> 32)))
        return false;
    else if (!dataFrameAppend((uint8_t)(data >> 40)))
        return false;
    else if (!dataFrameAppend((uint8_t)(data >> 48)))
        return false;
    return dataFrameAppend((uint8_t)(data >> 56));
}

bool FDbg::dataFrameAppend(uint8_t *data, uint16_t length) {
    for (uint16_t i = 0; i < length; i++)
        if (!dataFrameAppend(data[i])) return false;
    return true;
}

bool FDbg::dataFrameAppend(const char *utf8) {
    uint16_t len = strlen(utf8);
    dataFrameAppend(len);
    return dataFrameAppend((uint8_t *)utf8, len + 1);
}

bool FDbg::dataFrameFinish(void) {
    dataFrameAppend((uint16_t)txDataCrc);
    if (txDataLength) {
        uint32_t length = txDataLength;
        txDataLength = 0;
        return sendData(txBuff, length);
    }
    return true;
}

bool FDbg::sendRespCode(DbgCmd cmd, DbgRespCode responseCode) {
    initDataFrame(cmd, responseCode, 0);
    return dataFrameFinish();
}

void FDbg::readInfoRequest(void) {
    initDataFrame(DBG_CMD_READ_VM_INFO, DBG_RESP_OK, 7 + sizeof(FLINT_VARIANT_NAME));

    if (!dataFrameAppend((uint8_t)FLINT_VERSION_MAJOR)) return;
    if (!dataFrameAppend((uint8_t)FLINT_VERSION_MINOR)) return;
    if (!dataFrameAppend((uint8_t)FLINT_VERSION_PATCH)) return;

    if (!dataFrameAppend((uint16_t)(sizeof(FLINT_VARIANT_NAME) - 1))) return;
    if (!dataFrameAppend((uint8_t *)FLINT_VARIANT_NAME, sizeof(FLINT_VARIANT_NAME) - 1)) return;

    dataFrameFinish();
}

void FDbg::startDebugSessionRequest(const char *jarPath, uint16_t length) {
    dbgMutex.lock();
    if (flint != NULL) {
        flint->setDebugger(this);
        flint->terminate();
        flint->freeAll();
        flint->reset();
        consoleClear();
        if (flint->setProgram(jarPath, length)) {
            dbgMutex.unlock();
            sendRespCode(DBG_CMD_START_DEBUG_SESSION, DBG_RESP_OK);
            return;
        }
    }
    dbgMutex.unlock();
    sendRespCode(DBG_CMD_START_DEBUG_SESSION, DBG_RESP_FAIL);
}

void FDbg::readStatusRequest(void) {
    uint16_t tmp = csr | (consoleLength ? DBG_STATUS_CONSOLE : 0);
    if (tmp & (DBG_CONTROL_STEP_IN | DBG_CONTROL_STEP_OVER | DBG_CONTROL_STEP_OUT))
        tmp &= ~(DBG_STATUS_STOP_SET | DBG_STATUS_STOP);
    dbgMutex.lock();
    if (flint == NULL || !flint->isRunning())
        tmp |= DBG_STATUS_DONE;
    dbgMutex.unlock();
    initDataFrame(DBG_CMD_READ_STATUS, DBG_RESP_OK, 1);
    dataFrameAppend((uint8_t)tmp);
    if (dataFrameFinish() && (tmp & DBG_STATUS_STOP_SET)) {
        dbgMutex.lock();
        csr &= ~DBG_STATUS_STOP_SET;
        dbgMutex.unlock();
    }
}

void FDbg::readStackTraceRequest(uint32_t stackIndex) {
    if (csr & DBG_STATUS_STOP) {
        StackFrame stackTrace;
        bool isEndStack = false;
        if (exec->getStackTrace(stackIndex, &stackTrace, &isEndStack)) {
            const char *clsName = stackTrace.method->loader->getName();
            const char *name = stackTrace.method->name;
            const char *desc = stackTrace.method->desc;

            uint32_t responseSize = 8;
            responseSize += 2 + strlen(clsName) + 1;
            responseSize += 2 + strlen(name) + 1;
            responseSize += 2 + strlen(desc) + 1;

            initDataFrame(DBG_CMD_READ_STACK_TRACE, DBG_RESP_OK, responseSize);
            if (!dataFrameAppend((uint32_t)(stackIndex | (isEndStack << 31)))) return;
            if (!dataFrameAppend((uint32_t)stackTrace.pc)) return;
            if (!dataFrameAppend(clsName)) return;
            if (!dataFrameAppend(name)) return;
            if (!dataFrameAppend(desc)) return;
            dataFrameFinish();
        }
        else
            sendRespCode(DBG_CMD_READ_STACK_TRACE, DBG_RESP_FAIL);
    }
    else
        sendRespCode(DBG_CMD_READ_STACK_TRACE, DBG_RESP_VM_RUNNING);
}

void FDbg::addBkpRequest(uint8_t *data, uint16_t length) {
    uint32_t index = 0;

    uint32_t pc = READ_32(&data[index]);
    index += sizeof(pc);

    uint16_t clsNameLen = (data[index + 1] << 8) | data[index];
    index += sizeof(clsNameLen);

    const char *clsName = (char *)&data[index];
    index += clsNameLen + 1;

    uint16_t nameLen = (data[index + 1] << 8) | data[index];
    index += sizeof(nameLen);

    const char *name = (char *)&data[index];
    index += nameLen + 1;

    uint16_t descLen = (data[index + 1] << 8) | data[index];
    index += sizeof(descLen);

    const char *desc = (char *)&data[index];
    index += descLen + 1;

    if (index == length) {
        bool ret = addBreakPoint(pc, clsName, name, desc);
        sendRespCode(DBG_CMD_ADD_BKP, ret ? DBG_RESP_OK : DBG_RESP_FAIL);
    }
    else
        sendRespCode(DBG_CMD_ADD_BKP, DBG_RESP_INVALID_FORMAT);
}

void FDbg::removeBkpRequest(uint8_t *data, uint16_t length) {
    uint32_t index = 0;

    uint32_t pc = READ_32(&data[index]);
    index += sizeof(pc);

    uint16_t clsNameLen = (data[index + 1] << 8) | data[index];
    index += sizeof(clsNameLen);

    const char *clsName = (char *)&data[index];
    index += clsNameLen + 1;

    uint16_t nameLen = (data[index + 1] << 8) | data[index];
    index += sizeof(nameLen);

    const char *name = (char *)&data[index];
    index += nameLen + 1;

    uint16_t descLen = (data[index + 1] << 8) | data[index];
    index += sizeof(descLen);

    const char *desc = (char *)&data[index];
    index += descLen + 1;

    if (index == length) {
        bool ret = removeBreakPoint(pc, clsName, name, desc);
        sendRespCode(DBG_CMD_REMOVE_BKP, ret ? DBG_RESP_OK : DBG_RESP_FAIL);
    }
    else
        sendRespCode(DBG_CMD_REMOVE_BKP, DBG_RESP_INVALID_FORMAT);
}

void FDbg::removeAllBkpRequest(void) {
    breakPointCount = 0;
    sendRespCode(DBG_CMD_REMOVE_ALL_BKP, DBG_RESP_OK);
}

void FDbg::runRequest(void) {
    dbgMutex.lock();
    csr &= ~(DBG_STATUS_STOP | DBG_STATUS_STOP_SET | DBG_STATUS_EXCP | DBG_CONTROL_STOP | DBG_CONTROL_STEP_IN | DBG_CONTROL_STEP_OVER | DBG_CONTROL_STEP_OUT);
    exec = NULL;
    dbgMutex.unlock();
    sendRespCode(DBG_CMD_RUN, DBG_RESP_OK);
}

void FDbg::stopRequest(void) {
    dbgMutex.lock();
    csr = (csr & ~(DBG_CONTROL_STEP_IN | DBG_CONTROL_STEP_OVER | DBG_CONTROL_STEP_OUT)) | DBG_CONTROL_STOP;
    exec = NULL;
    if (flint != NULL) {
        flint->stopRequest();
        dbgMutex.unlock();
        sendRespCode(DBG_CMD_STOP, DBG_RESP_OK);
    }
    else {
        dbgMutex.unlock();
        sendRespCode(DBG_CMD_STOP, DBG_RESP_FAIL);
    }
}

void FDbg::restartRequest(void) {
    dbgMutex.lock();
    csr = (csr & DBG_CONTROL_EXCP_EN) | DBG_CONTROL_RESTART;
    exec = NULL;
    if (flint == NULL) {
        dbgMutex.unlock();
        sendRespCode(DBG_CMD_RESTART, DBG_RESP_FAIL);
        return;
    }
    flint->setDebugger(this);
    flint->terminate();
    flint->clearAllStaticFields();
    flint->freeAllExecution();
    flint->gc();
    flint->reset();
    consoleClear();
    bool ret = flint->startToMain();
    csr &= DBG_CONTROL_EXCP_EN;
    dbgMutex.unlock();
    sendRespCode(DBG_CMD_RESTART, ret ? DBG_RESP_OK : DBG_RESP_FAIL);
}

void FDbg::terminateRequest(void) {
    dbgMutex.lock();
    csr &= DBG_CONTROL_EXCP_EN;
    if (flint == NULL) {
        dbgMutex.unlock();
        sendRespCode(DBG_CMD_TERMINATE, DBG_RESP_OK);
        return;
    }
    flint->terminate();
    flint->freeAll();
    flint->reset();
    dbgMutex.unlock();
    sendRespCode(DBG_CMD_TERMINATE, DBG_RESP_OK);
}

void FDbg::stepInRequest(uint32_t stepLength) {
    stepCodeLength = stepLength;
    if (stepCodeLength && exec->getStackTrace(0, &startPoint, 0)) {
        dbgMutex.lock();
        csr = (csr & ~(DBG_STATUS_STOP_SET | DBG_STATUS_EXCP | DBG_CONTROL_STEP_OVER | DBG_CONTROL_STEP_OUT)) | DBG_CONTROL_STEP_IN;
        dbgMutex.unlock();
        sendRespCode(DBG_CMD_STEP_IN, DBG_RESP_OK);
    }
    else
        sendRespCode(DBG_CMD_STEP_IN, DBG_RESP_FAIL);
}

void FDbg::stepOverRequest(uint32_t stepLength) {
    stepCodeLength = stepLength;
    if (stepCodeLength && exec->getStackTrace(0, &startPoint, 0)) {
        dbgMutex.lock();
        csr = (csr & ~(DBG_STATUS_STOP_SET | DBG_STATUS_EXCP | DBG_CONTROL_STEP_IN | DBG_CONTROL_STEP_OUT)) | DBG_CONTROL_STEP_OVER;
        dbgMutex.unlock();
        sendRespCode(DBG_CMD_STEP_OVER, DBG_RESP_OK);
    }
    else
        sendRespCode(DBG_CMD_STEP_OVER, DBG_RESP_FAIL);
}

void FDbg::stepOutRequest(void) {
    if (csr & DBG_STATUS_STOP) {
        if (exec->getStackTrace(0, &startPoint, 0)) {
            dbgMutex.lock();
            csr = (csr & ~(DBG_STATUS_STOP_SET | DBG_STATUS_EXCP | DBG_CONTROL_STEP_IN | DBG_CONTROL_STEP_OVER)) | DBG_CONTROL_STEP_OUT;
            dbgMutex.unlock();
            sendRespCode(DBG_CMD_STEP_OUT, DBG_RESP_OK);
        }
        else
            sendRespCode(DBG_CMD_STEP_OUT, DBG_RESP_FAIL);
    }
    else
        sendRespCode(DBG_CMD_STEP_OUT, DBG_RESP_VM_RUNNING);
}

void FDbg::setExcpModeRequest(bool enabled) {
    dbgMutex.lock();
    if (enabled)
        csr |= DBG_CONTROL_EXCP_EN;
    else
        csr &= ~DBG_CONTROL_EXCP_EN;
    dbgMutex.unlock();
    sendRespCode(DBG_CMD_SET_EXCP_MODE, DBG_RESP_OK);
}

static uint32_t getUft8Size(JString *str) {
    uint32_t length = str->getLength();
    const char *text = str->getAscii();
    uint32_t ret = 0;
    if (str->getCoder() == 0) {
        for (uint32_t i = 0; i < length; i++)
            ret += Utf8EncodeSize(text[i]);
    }
    else {
        for (uint32_t i = 0; i < length; i++)
            ret += Utf8EncodeSize(((uint16_t *)text)[i]);
    }
    return ret;
}

void FDbg::readExceptionInfoRequest(void) {
    if (csr & DBG_STATUS_STOP) {
        if (exec->excp != NULL && (csr & DBG_STATUS_EXCP)) {
            const char *type = exec->excp->getTypeName();
            JString *msg = exec->excp->getDetailMessage();
            uint8_t coder = msg ? msg->getCoder() : 0;
            const char *text = msg ? msg->getAscii() : 0;
            uint32_t msgLen = msg ? msg->getLength() : 0;

            uint32_t responseSize = (2 + strlen(type) + 1) + (2 + (msg ? (getUft8Size(msg) + 1) : 0));
            char utf8Buff[3];

            initDataFrame(DBG_CMD_READ_EXCP_INFO, DBG_RESP_OK, responseSize);
            if (!dataFrameAppend(type)) return;
            if (!dataFrameAppend((uint16_t)msgLen)) return;
            if (coder == 0) for (uint32_t i = 0; i < msgLen; i++) {
                uint8_t encodeSize = Utf8EncodeOneChar(text[i], utf8Buff);
                for (uint8_t j = 0; j < encodeSize; j++)
                    if (!dataFrameAppend((uint8_t)utf8Buff[j])) return;
            }
            else for (uint32_t i = 0; i < msgLen; i++) {
                uint8_t encodeSize = Utf8EncodeOneChar(((uint16_t *)text)[i], utf8Buff);
                for (uint8_t j = 0; j < encodeSize; j++)
                    if (!dataFrameAppend((uint8_t)utf8Buff[j])) return;
            }
            if (msg) if (!dataFrameAppend((uint8_t)0)) return;
            dataFrameFinish();
        }
        else
            sendRespCode(DBG_CMD_READ_EXCP_INFO, DBG_RESP_FAIL);
    }
    else
        sendRespCode(DBG_CMD_READ_EXCP_INFO, DBG_RESP_VM_RUNNING);
}

void FDbg::readLocalVariableRequest(uint32_t stackIndex, uint32_t localIndex, uint8_t variableType) {
    if (csr & DBG_STATUS_STOP) {
        if (variableType == 0) { /* 32 bit value */
            uint32_t value;
            if (exec->readLocal32(stackIndex, localIndex, &value)) {
                initDataFrame(DBG_CMD_READ_LOCAL, DBG_RESP_OK, 8);
                if (!dataFrameAppend((uint32_t)4)) return;
                if (!dataFrameAppend((uint32_t)value)) return;
                dataFrameFinish();
            }
            else
                sendRespCode(DBG_CMD_READ_LOCAL, DBG_RESP_FAIL);
        }
        else if (variableType == 1) { /* object reference */
            JObject *ref;
            bool isObj;
            if (exec->readLocalObj(stackIndex, localIndex, &ref, &isObj)) {
                uint32_t responseSize = 4 + sizeof(JObject *);
                uint32_t valueSize = isObj ? ref->size : sizeof(JObject *);
                if (isObj) responseSize += 2 + strlen(ref->getTypeName()) + 1;
                initDataFrame(DBG_CMD_READ_LOCAL, DBG_RESP_OK, responseSize);
                if (!dataFrameAppend((uint32_t)valueSize)) return;
#if ARCH_32BIT
                if (!dataFrameAppend((uint32_t)ref)) return;
#else
                if (!dataFrameAppend((uint64_t)ref)) return;
#endif
                if (isObj) if (!dataFrameAppend(ref->getTypeName())) return;
                dataFrameFinish();
            }
            else
                sendRespCode(DBG_CMD_READ_LOCAL, DBG_RESP_FAIL);
        }
        else { /* 64 bit value */
            uint64_t value;
            if (exec->readLocal64(stackIndex, localIndex, &value)) {
                initDataFrame(DBG_CMD_READ_LOCAL, DBG_RESP_OK, 12);
                if (!dataFrameAppend((uint32_t)8)) return;
                if (!dataFrameAppend((uint64_t)value)) return;
                dataFrameFinish();
            }
            else
                sendRespCode(DBG_CMD_READ_LOCAL, DBG_RESP_FAIL);
        }
    }
    else
        sendRespCode(DBG_CMD_READ_LOCAL, DBG_RESP_VM_RUNNING);
}

void FDbg::readFieldRequest(JObject *obj, const char *fieldName) {
    if (csr & DBG_STATUS_STOP) {
        dbgMutex.lock();
        if (flint == NULL || !flint->isObject(obj)) {
            dbgMutex.unlock();
            return (void)sendRespCode(DBG_CMD_READ_FIELD, DBG_RESP_FAIL);
        }
        dbgMutex.unlock();
        FieldValue *field = obj->getField(NULL, fieldName);
        if (field == NULL)
            return (void)sendRespCode(DBG_CMD_READ_FIELD, DBG_RESP_FAIL);
        char c = field->getFieldInfo()->desc[0];
        if (c == 'J' || c == 'D') {
            initDataFrame(DBG_CMD_READ_FIELD, DBG_RESP_OK, 12);
            if (!dataFrameAppend((uint32_t)8)) return;
            if (!dataFrameAppend((uint64_t)field->getInt64())) return;
        }
        else if (c == 'L' || c == '[') {
            JObject *subObj = field->getObj();
            if (subObj != NULL) {
                const char *type = subObj->getTypeName();
                initDataFrame(DBG_CMD_READ_FIELD, DBG_RESP_OK, 4 + sizeof(JObject *) + (2 + strlen(type) + 1));
                if (!dataFrameAppend((uint32_t)subObj->size)) return;
#if ARCH_32BIT
                if (!dataFrameAppend((uint32_t)(uintptr_t)subObj)) return;
#else
                if (!dataFrameAppend((uint64_t)(uintptr_t)subObj)) return;
#endif
                if (!dataFrameAppend(type)) return;
            }
            else {
                initDataFrame(DBG_CMD_READ_FIELD, DBG_RESP_OK, 4);
                if (!dataFrameAppend((uint32_t)0)) return;
            }
        }
        else {
            initDataFrame(DBG_CMD_READ_FIELD, DBG_RESP_OK, 8);
            if (!dataFrameAppend((uint32_t)4)) return;
            if (!dataFrameAppend((uint32_t)field->getInt32())) return;
        }
        dataFrameFinish();
    }
    else sendRespCode(DBG_CMD_READ_FIELD, DBG_RESP_VM_RUNNING);
}

void FDbg::readArrayRequest(JObject *array, uint32_t index, uint32_t length) {
    if (csr & DBG_STATUS_STOP) {
        dbgMutex.lock();
        bool isObj = (flint != NULL) && flint->isObject(array);
        dbgMutex.unlock();
        if (isObj && array->isArray()) {
            uint8_t compSz = array->type->componentSize();
            uint32_t arrayLen = ((JArray *)array)->getLength();
            uint32_t arrayEnd = index + length;
            arrayEnd = (arrayEnd < arrayLen) ? arrayEnd : arrayLen;
            if (index < arrayEnd) {
                initDataFrame(DBG_CMD_READ_ARRAY, DBG_RESP_OK, (arrayEnd - index) * compSz);
                switch (compSz) {
                    case 1:
                        for (uint32_t i = index; i < arrayEnd; i++)
                            if (!dataFrameAppend(((uint8_t *)array->data)[i])) return;
                        break;
                    case 2:
                        for (uint32_t i = index; i < arrayEnd; i++)
                            if (!dataFrameAppend(((uint16_t *)array->data)[i])) return;
                        break;
                    case 4:
                        for (uint32_t i = index; i < arrayEnd; i++)
                            if (!dataFrameAppend(((uint32_t *)array->data)[i])) return;
                        break;
                    case 8:
                        for (uint32_t i = index; i < arrayEnd; i++)
                            if (!dataFrameAppend(((uint64_t *)array->data)[i])) return;
                        break;
                }
                dataFrameFinish();
            }
            else
                sendRespCode(DBG_CMD_READ_ARRAY, DBG_RESP_FAIL);
        }
        else
            sendRespCode(DBG_CMD_READ_ARRAY, DBG_RESP_FAIL);
    }
    else
        sendRespCode(DBG_CMD_READ_ARRAY, DBG_RESP_VM_RUNNING);
}

void FDbg::readObjSizeAndTypeRequest(JObject *obj) {
    if (csr & DBG_STATUS_STOP) {
        dbgMutex.lock();
        if (obj == NULL || flint == NULL || flint->isObject(obj) == false) {
            dbgMutex.unlock();
            sendRespCode(DBG_CMD_READ_SIZE_AND_TYPE, DBG_RESP_FAIL);
            return;
        }
        dbgMutex.unlock();
        const char *type = obj->getTypeName();
        initDataFrame(DBG_CMD_READ_SIZE_AND_TYPE, DBG_RESP_OK, 4 + (2 + strlen(type) + 1));
        if (!dataFrameAppend((uint32_t)obj->size)) return;
        if (!dataFrameAppend(type)) return;
        dataFrameFinish();
    }
    else
        sendRespCode(DBG_CMD_READ_SIZE_AND_TYPE, DBG_RESP_VM_RUNNING);
}

void FDbg::openFileRequest(char *fileName, FlintAPI::IO::FileMode mode) {
    if (fileHandle)
        FlintAPI::IO::fclose(fileHandle);
    for (uint16_t i = 0; fileName[i]; i++) {
        if ((fileName[i] == '/') || (fileName[i] == '\\')) {
            fileName[i] = 0;
            if (FlintAPI::IO::finfo(fileName, NULL) != FlintAPI::IO::FILE_RESULT_OK) {
                if (FlintAPI::IO::mkdir(fileName) != FlintAPI::IO::FILE_RESULT_OK) {
                    sendRespCode(DBG_CMD_OPEN_FILE, DBG_RESP_FAIL);
                    return;
                }
            }
            fileName[i] = '/';
        }
    }
    fileHandle = FlintAPI::IO::fopen(fileName, mode);
    if (fileHandle)
        sendRespCode(DBG_CMD_OPEN_FILE, DBG_RESP_OK);
    else
        sendRespCode(DBG_CMD_OPEN_FILE, DBG_RESP_FAIL);
}

void FDbg::readFileRequest(uint32_t size) {
    if (fileHandle) {
        uint32_t br = 0;
        uint8_t fileBuff[256];
        size = (size < sizeof(fileBuff)) ? size : sizeof(fileBuff);
        if (FlintAPI::IO::fread(fileHandle, fileBuff, size, &br) == FlintAPI::IO::FILE_RESULT_OK) {
            initDataFrame(DBG_CMD_READ_FILE, DBG_RESP_OK, br + sizeof(uint32_t));
            if (!dataFrameAppend((uint32_t)br)) return;
            if (!dataFrameAppend(fileBuff, size)) return;
            dataFrameFinish();
            return;
        }
    }
    sendRespCode(DBG_CMD_READ_FILE, DBG_RESP_FAIL);
}

void FDbg::writeFileRequest(uint8_t *data, uint32_t size) {
    uint32_t bw = 0;
    if (
        size > 0 &&
        fileHandle &&
        FlintAPI::IO::fwrite(fileHandle, data, size, &bw) == FlintAPI::IO::FILE_RESULT_OK
    ) {
        sendRespCode(DBG_CMD_WRITE_FILE, DBG_RESP_OK);
    }
    else
        sendRespCode(DBG_CMD_WRITE_FILE, DBG_RESP_FAIL);
}

void FDbg::seekFileRequest(uint32_t offset) {
    if (fileHandle && FlintAPI::IO::fseek(fileHandle, offset) == FlintAPI::IO::FILE_RESULT_OK)
        sendRespCode(DBG_CMD_SEEK_FILE, DBG_RESP_OK);
    else
        sendRespCode(DBG_CMD_SEEK_FILE, DBG_RESP_FAIL);
}

void FDbg::closeFileRequest(void) {
    if (
        fileHandle &&
        FlintAPI::IO::fclose(fileHandle) == FlintAPI::IO::FILE_RESULT_OK
    ) {
        fileHandle = NULL;
        sendRespCode(DBG_CMD_CLOSE_FILE, DBG_RESP_OK);
    }
    else
        sendRespCode(DBG_CMD_CLOSE_FILE, DBG_RESP_FAIL);
}

void FDbg::readFileInfoRequest(const char *fileName) {
    FlintAPI::IO::FileInfo fileInfo;
    if (FlintAPI::IO::finfo(fileName, &fileInfo) != FlintAPI::IO::FILE_RESULT_OK)
        sendRespCode(DBG_CMD_FILE_INFO, DBG_RESP_FAIL);
    else {
        initDataFrame(DBG_CMD_FILE_INFO, DBG_RESP_OK, sizeof(fileInfo.attribute) + sizeof(fileInfo.size) + sizeof(fileInfo.time));
        if (!dataFrameAppend(fileInfo.attribute)) return;
        if (!dataFrameAppend(fileInfo.size)) return;
        if (!dataFrameAppend(fileInfo.time)) return;
        dataFrameFinish();
    }
}

void FDbg::createDirRequest(const char *path) {
    FlintAPI::IO::FileResult ret = FlintAPI::IO::mkdir(path);
    sendRespCode(DBG_CMD_CREATE_DIR, (ret == FlintAPI::IO::FILE_RESULT_OK) ? DBG_RESP_OK : DBG_RESP_FAIL);
}

void FDbg::deleteFileRequest(const char *path) {
    FlintAPI::IO::FileResult ret = FlintAPI::IO::fremove(path);
    sendRespCode(DBG_CMD_DELETE_FILE, (ret == FlintAPI::IO::FILE_RESULT_OK) ? DBG_RESP_OK : DBG_RESP_FAIL);
}

void FDbg::openDirRequest(const char *path) {
    if (dirHandle)
        FlintAPI::IO::closedir(dirHandle);
    dirHandle = FlintAPI::IO::opendir(path);
    sendRespCode(DBG_CMD_OPEN_DIR, dirHandle ? DBG_RESP_OK : DBG_RESP_FAIL);
}

void FDbg::readDirRequest(void) {
    FlintAPI::IO::FileInfo fileInfo;
    if (dirHandle && FlintAPI::IO::readdir(dirHandle, &fileInfo) == FlintAPI::IO::FILE_RESULT_OK) {
        if (fileInfo.name[0] != 0) {
            uint16_t nameLen = strlen(fileInfo.name);
            uint32_t respLen = (2 + nameLen + 1) + sizeof(fileInfo.attribute) + sizeof(fileInfo.size) + sizeof(fileInfo.time);
            initDataFrame(DBG_CMD_READ_DIR, DBG_RESP_OK, respLen);
            if (!dataFrameAppend((uint16_t)nameLen)) return;
            if (!dataFrameAppend((uint8_t *)fileInfo.name, nameLen)) return;
            if (!dataFrameAppend((uint8_t)0)) return;
            if (!dataFrameAppend(fileInfo.attribute)) return;
            if (!dataFrameAppend(fileInfo.size)) return;
            if (!dataFrameAppend(fileInfo.time)) return;
            dataFrameFinish();
        }
        else
            sendRespCode(DBG_CMD_READ_DIR, DBG_RESP_OK);
    }
    else
        sendRespCode(DBG_CMD_READ_DIR, DBG_RESP_FAIL);
}

void FDbg::closeDirRequest(void) {
    if (
        dirHandle &&
        FlintAPI::IO::closedir(fileHandle) == FlintAPI::IO::FILE_RESULT_OK
    ) {
        dirHandle = NULL;
        sendRespCode(DBG_CMD_CLOSE_DIR, DBG_RESP_OK);
    }
    else
        sendRespCode(DBG_CMD_CLOSE_DIR, DBG_RESP_FAIL);
}

void FDbg::readConsoleBufferRequest(void) {
    consoleMutex.lock();
    if (consoleLength) {
        initDataFrame(DBG_CMD_READ_CONSOLE, DBG_RESP_OK, consoleLength);
        uint32_t index = (consoleOffset + sizeof(consoleBuff) - consoleLength) % sizeof(consoleBuff);
        uint32_t endIndex = consoleOffset;
        while (index != endIndex) {
            dataFrameAppend(consoleBuff[index]);
            index = (index + 1) % sizeof(consoleBuff);
        }
        dataFrameFinish();
        consoleClear();
    }
    else
        sendRespCode(DBG_CMD_READ_CONSOLE, DBG_RESP_OK);
    consoleMutex.unlock();
}

bool FDbg::receivedDataHandler(uint8_t *data, uint32_t length) {
    DbgCmd cmd = (DbgCmd)(data[1] & 0x3F);
    uint32_t rxLen = (data[1] >> 6) | (data[2] << 2) | (data[3] << 10);
    if (length < 6 || length != rxLen) {
        sendRespCode(cmd, DBG_RESP_LENGTH_INVAILD);
        return true;
    }
    uint16_t crc = data[length - 2] | (data[length - 1] << 8);
    if (crc != Crc16(data, length - 2)) {
        sendRespCode(cmd, DBG_RESP_CRC_FAIL);
        return true;
    }
    switch (cmd) {
        case DBG_CMD_READ_VM_INFO: {
            if (length != 6)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else
                readInfoRequest();
            return true;
        }
        case DBG_CMD_START_DEBUG_SESSION: {
            uint16_t strLen = data[4] | (data[5] << 8);
            if (length < 8 || strLen != (length - 9))
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else {
                const char *program = (char *)&data[4 + 2];
                startDebugSessionRequest(program, strLen);
            }
            return true;
        }
        case DBG_CMD_READ_STATUS: {
            if (length != 6)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else
                readStatusRequest();
            return true;
        }
        case DBG_CMD_READ_STACK_TRACE: {
            if (length != 10)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else {
                uint32_t stackIndex = READ_32(&data[4]) & 0x7FFFFFFF;
                readStackTraceRequest(stackIndex);
            }
            return true;
        }
        case DBG_CMD_ADD_BKP: {
            addBkpRequest(&data[4], length - 6);
            return true;
        }
        case DBG_CMD_REMOVE_BKP: {
            removeBkpRequest(&data[4], length - 6);
            return true;
        }
        case DBG_CMD_REMOVE_ALL_BKP: {
            if (length != 6)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else
                removeAllBkpRequest();
            return true;
        }
        case DBG_CMD_RUN: {
            if (length != 6)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else
                runRequest();
            return true;
        }
        case DBG_CMD_STOP: {
            if (length != 6)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else
                stopRequest();
            return true;
        }
        case DBG_CMD_RESTART: {
            if (length != 6)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else
                restartRequest();
            return true;
        }
        case DBG_CMD_TERMINATE: {
            if (length != 6)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else
                terminateRequest();
            return false;
        }
        case DBG_CMD_STEP_IN: {
            if (length != 10)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else {
                uint32_t stepLen = data[4] | (data[5] << 8) | (data[6] << 16) | (data[7] << 24);
                stepInRequest(stepLen);
            }
            return true;
        }
        case DBG_CMD_STEP_OVER: {
            if (length != 10)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else {
                uint32_t stepLen = data[4] | (data[5] << 8) | (data[6] << 16) | (data[7] << 24);
                stepOverRequest(stepLen);
            }
            return true;
        }
        case DBG_CMD_STEP_OUT: {
            if (length != 6)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else
                stepOutRequest();
            return true;
        }
        case DBG_CMD_SET_EXCP_MODE: {
            if (length != 7)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else
                setExcpModeRequest(data[4] & 0x01);
            return true;
        }
        case DBG_CMD_READ_EXCP_INFO: {
            if (length != 6)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else
                readExceptionInfoRequest();
            return true;
        }
        case DBG_CMD_READ_LOCAL: {
            if (length != 14)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else {
                uint32_t stackIndex = READ_32(&data[4]) & 0x3FFFFFFF;
                uint32_t localIndex = READ_32(&data[8]);
                uint8_t variableType = data[7] >> 6;
                readLocalVariableRequest(stackIndex, localIndex, variableType);
            }
            return true;
        }
        case DBG_CMD_WRITE_LOCAL: {
            // TODO
            return true;
        }
        case DBG_CMD_READ_FIELD: {
            if (length < (4 + sizeof(uintptr_t) + 2 + 1 + 2))
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else {
                JObject *obj = (JObject *)READ_ADDR(&data[4]);
                const char *fieldName = (char *)&data[4 + sizeof(uintptr_t) + 2];
                readFieldRequest(obj, fieldName);
            }
            return true;
        }
        case DBG_CMD_WRITE_FIELD: {
            // TODO
            return true;
        }
        case DBG_CMD_READ_ARRAY: {
            if (length != (4 + 8 + sizeof(uintptr_t) + 2))
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else {
                uint32_t length = READ_32(&data[4]);
                uint32_t index = READ_32(&data[8]);
                JObject *array = (JObject *)READ_ADDR(&data[12]);
                readArrayRequest(array, index, length);
            }
            return true;
        }
        case DBG_CMD_READ_SIZE_AND_TYPE: {
            if (length != (4 + sizeof(uintptr_t) + 2))
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else {
                JObject *obj = (JObject *)READ_ADDR(&data[4]);
                readObjSizeAndTypeRequest(obj);
            }
            return true;
        }
        case DBG_CMD_OPEN_FILE: {
            FlintAPI::IO::FileMode fileMode = (FlintAPI::IO::FileMode)data[4];
            char *fileName = (char *)&data[5 + 2];
            openFileRequest(fileName, fileMode);
            return true;
        }
        case DBG_CMD_READ_FILE: {
            if (length != 10)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else {
                uint32_t size = READ_32(&data[4]);
                readFileRequest(size);
            }
            return true;
        }
        case DBG_CMD_WRITE_FILE: {
            if (length > 6)
                writeFileRequest(&data[4], length - 6);
            else
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            return true;
        }
        case DBG_CMD_SEEK_FILE: {
            if (length != 10)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else {
                uint32_t offset = READ_32(&data[4]);
                seekFileRequest(offset);
            }
            return true;
        }
        case DBG_CMD_CLOSE_FILE: {
            if (length != 6)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else
                closeFileRequest();
            return true;
        }
        case DBG_CMD_FILE_INFO: {
            if (length >= 12) {
                const char *path = (char *)&data[4 + 2];
                readFileInfoRequest(path);
            }
            else
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            return true;
        }
        case DBG_CMD_DELETE_FILE: {
            if (length >= 12) {
                const char *path = (char *)&data[4 + 2];
                deleteFileRequest(path);
            }
            else
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            return true;
        }
        case DBG_CMD_CREATE_DIR: {
            if (length >= 12) {
                const char *path = (char *)&data[4 + 2];
                createDirRequest(path);
            }
            else
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            return true;
        }
        case DBG_CMD_OPEN_DIR: {
            if (length >= 11) {
                char *path = (char *)&data[4 + 2];
                openDirRequest(path);
            }
            else
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            return true;
        }
        case DBG_CMD_READ_DIR: {
            if (length != 6)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else
                readDirRequest();
            return true;
        }
        case DBG_CMD_CLOSE_DIR: {
            if (length != 6)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else
                closeDirRequest();
            return true;
        }
        case DBG_CMD_READ_CONSOLE: {
            if (length != 6)
                sendRespCode(cmd, DBG_RESP_INVALID_FORMAT);
            else
                readConsoleBufferRequest();
            return true;
        }
        default: {
            sendRespCode(cmd, DBG_RESP_UNKNOW);
            return true;
        }
    }
}

bool FDbg::addBreakPoint(uint32_t pc, const char *clsName, const char *name, const char *desc) {
    if (breakPointCount < LENGTH(breakPoints)) {
        dbgMutex.lock();
        ClassLoader *loader = flint != NULL ? flint->findLoader(NULL, clsName) : NULL;
        dbgMutex.unlock();
        if (loader == NULL) return false;
        MethodInfo *method = loader->getMethodInfo(NULL, name, desc);
        if (method == NULL) return false;
        if (method->accessFlag & METHOD_NATIVE) return false;
        uint8_t *code = method->getJavaCode();
        for (uint8_t i = 0; i < breakPointCount; i++) {
            if (method == breakPoints[i].method && pc == breakPoints[i].pc) {
                __atomic_exchange_n(&code[pc], (uint8_t)OP_BREAKPOINT, __ATOMIC_ACQ_REL);
                return true;
            }
        }
        BreakPoint *breakPoint = new (&breakPoints[breakPointCount])BreakPoint(code[pc], pc, method);
        breakPointCount++;
        uint8_t opcode = __atomic_exchange_n(&code[pc], (uint8_t)OP_BREAKPOINT, __ATOMIC_ACQ_REL);
        if (opcode != (uint8_t)OP_BREAKPOINT && opcode != (uint8_t)OP_BREAKPOINT_DUMMY)
            breakPoint->opcode = opcode;
        return true;
    }
    return false;
}

uint8_t FDbg::getSavedOpcode(uint32_t pc, MethodInfo *method) {
    for (uint8_t i = 0; i < breakPointCount; i++) {
        if (method == breakPoints[i].method && pc == breakPoints[i].pc)
            return breakPoints[i].opcode;
    }
    return OP_UNKNOW;
}

bool FDbg::removeBreakPoint(uint32_t pc, const char *clsName, const char *name, const char *desc) {
    if (breakPointCount) {
        dbgMutex.lock();
        ClassLoader *loader = flint != NULL ? flint->findLoader(NULL, clsName) : NULL;
        dbgMutex.unlock();
        if (loader == NULL) return false;
        MethodInfo *method = loader->getMethodInfo(NULL, name, desc);
        if (method == NULL) return false;
        for (uint8_t i = 0; i < breakPointCount; i++) {
            if (method == breakPoints[i].method && pc == breakPoints[i].pc) {
                method->getJavaCode()[breakPoints[i].pc] = breakPoints[i].opcode;
                breakPoints[i] = breakPoints[breakPointCount - 1];
                breakPointCount--;
            }
        }
        return true;
    }
    return false;
}

bool FDbg::exceptionIsEnabled(void) {
    return (csr & DBG_CONTROL_EXCP_EN) == DBG_CONTROL_EXCP_EN;
}

bool FDbg::restartRequested(void) {
    return (csr & DBG_CONTROL_RESTART) == DBG_CONTROL_RESTART;
}

bool FDbg::checkStop(FExec *exec) {
    if ((csr & DBG_CONTROL_STOP) && (this->exec == NULL)) {
        dbgMutex.lock();
        if (this->exec == NULL) {
            this->exec = exec;
            csr = (csr | DBG_STATUS_STOP | DBG_STATUS_STOP_SET) & ~(DBG_CONTROL_STOP | DBG_CONTROL_STEP_IN | DBG_CONTROL_STEP_OVER | DBG_CONTROL_STEP_OUT);
        }
        dbgMutex.unlock();
    }
    return waitStop(exec);
}

void FDbg::caughtException(FExec *exec) {
    dbgMutex.lock();
    uint16_t tmp = csr & ~(DBG_CONTROL_STOP | DBG_CONTROL_STEP_IN | DBG_CONTROL_STEP_OVER | DBG_CONTROL_STEP_OUT);
    tmp |= DBG_STATUS_STOP | DBG_STATUS_STOP_SET | DBG_STATUS_EXCP;
    csr = tmp;
    this->exec = exec;
    flint->stopRequest();
    dbgMutex.unlock();
    waitStop(exec);
}

void FDbg::hitBreakpoint(FExec *exec) {
    dbgMutex.lock();
    csr = (csr | DBG_STATUS_STOP | DBG_STATUS_STOP_SET) & ~(DBG_CONTROL_STOP | DBG_CONTROL_STEP_IN | DBG_CONTROL_STEP_OVER | DBG_CONTROL_STEP_OUT);
    this->exec = exec;
    flint->stopRequest();
    dbgMutex.unlock();
    waitStop(exec);
}

bool FDbg::waitStop(FExec *exec) {
    while (csr & (DBG_STATUS_STOP | DBG_CONTROL_STEP_IN | DBG_CONTROL_STEP_OVER | DBG_CONTROL_STEP_OUT | DBG_STATUS_EXCP)) {
        uint16_t tmp = csr;
        if (this->exec == exec) {
            if (tmp & (DBG_CONTROL_STEP_IN | DBG_CONTROL_STEP_OVER | DBG_CONTROL_STEP_OUT)) {
                if (tmp & DBG_STATUS_STOP) {
                    dbgMutex.lock();
                    csr &= ~(DBG_STATUS_STOP | DBG_STATUS_STOP_SET);
                    dbgMutex.unlock();
                    return true;
                }
                bool isStopped = false;
                if (
                    (tmp & DBG_CONTROL_STEP_IN) &&
                    (startPoint.method != exec->method || (exec->pc - startPoint.pc) >= stepCodeLength || exec->pc <= startPoint.pc)
                ) {
                    isStopped = true;
                }
                else if (
                    (tmp & DBG_CONTROL_STEP_OVER) &&
                    (exec->startSp <= startPoint.baseSp) &&
                    (startPoint.method != exec->method || (exec->pc - startPoint.pc) >= stepCodeLength || exec->pc <= startPoint.pc)
                ) {
                    isStopped = true;
                }
                else if (exec->startSp < startPoint.baseSp)
                    isStopped = true;

                if (isStopped) {
                    if (exec->code[exec->pc] == OP_BREAKPOINT)
                        return false;
                    exec->getFlint()->stopRequest();
                    dbgMutex.lock();
                    csr = (csr & ~(DBG_CONTROL_STEP_OVER | DBG_CONTROL_STEP_IN | DBG_CONTROL_STEP_OUT)) | DBG_STATUS_STOP | DBG_STATUS_STOP_SET;
                    dbgMutex.unlock();
                }
                else
                    return true;
            }
        }
        else if (!(tmp & DBG_STATUS_STOP))
            break;
        FlintAPI::Thread::yield();
    }
    return (csr & DBG_CONTROL_STOP) ? true : false;
}
