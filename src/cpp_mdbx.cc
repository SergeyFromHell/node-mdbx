#include "cpp_mdbx.h"
#include "cpp_dbi.h"

#include <algorithm>
#include <iterator>
#include <string>

CppMdbx::CppMdbx(const Napi::CallbackInfo& info) : ObjectWrap(info) {
    Napi::Env env = info.Env();

    Napi::Object options = info[0].As<Napi::Object>();

    if (!options.Get("path").IsString())
        throw Napi::Error::New(env, "DB path is not a string.");
    const std::string dbPath = options.Get("path").ToString();
    if (dbPath.empty())
        throw Napi::Error::New(env, "DB path is empty.");
    
    const bool readOnly = options.Get("readOnly").ToBoolean();

    intptr_t pageSize = -1;
    if (options.Has("pageSize"))
        pageSize = (int32_t)options.Get("pageSize").ToNumber();

    unsigned maxDbs = 0;
    if (options.Has("maxDbs"))
        maxDbs = (unsigned) options.Get("maxDbs").ToNumber();

    bool stringKeyMode = true;
    if (options.Has("keyMode")) {
        std::string keyMode = options.Get("keyMode").ToString();
        if (keyMode == "buffer") {
            stringKeyMode = false;
        } else if (keyMode == "string") {
            // nothing to do
        } else {
            throw Napi::Error::New(env, "Wrong keyMode; should be 'string' or 'buffer'.");
        };
    };

    bool stringValueMode = false;
    if (options.Has("valueMode")) {
        std::string valueMode = options.Get("valueMode").ToString();
        if (valueMode == "buffer") {
            // nothing to do
        } else if (valueMode == "string") {
            stringValueMode = true;
        } else {
            throw Napi::Error::New(env, "Wrong valueMode; should be 'string' or 'buffer'.");
        };
    };

    SyncMode syncMode = SyncMode::durable;
    if (options.Has("syncMode")) {
        std::string strSyncMode = options.Get("syncMode").ToString();
        if (strSyncMode == "durable") {
            // nothing to do
        } else if (strSyncMode == "noMetaSync") {
            syncMode = SyncMode::noMetaSync;
        } else if (strSyncMode == "safeNoSync") {
            syncMode = SyncMode::safeNoSync;
        } else if (strSyncMode == "unsafe") {
            syncMode = SyncMode::unsafe;
        } else {
            throw Napi::Error::New(env, "Wrong syncMode; should be one of: 'durable', 'noMetaSync', 'safeNoSync', 'unsafe'.");
        };
    };

    DbEnvParameters dbEnvParameters{
        dbPath,
        readOnly,
        pageSize,
        maxDbs,
        stringKeyMode,
        stringValueMode,
        syncMode
    };

    try {
        _dbEnvPtr.reset(new DbEnv());
        _dbEnvPtr->Open(dbEnvParameters);
    } catch (const std::exception &e) {
        _dbClose();
        throw Napi::Error::New(env, e.what());
    } catch (...) {
        _dbClose();
        throw Napi::Error::New(env, "Unknown error during DbEnv initialization.");
    }
}

Napi::Value CppMdbx::Close(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    _dbClose();

    return env.Undefined();
}

Napi::Value CppMdbx::Version(const Napi::CallbackInfo& info) {
    std::string version = "mdbx v" + std::to_string(MDBX_VERSION_MAJOR);
    version += "." + std::to_string(MDBX_VERSION_MINOR);
    return Napi::Value::From(info.Env(), version);
}

void CppMdbx::_checkOpened(Napi::Env env) {
    if (!_dbEnvPtr || !_dbEnvPtr->IsOpened())
        throw Napi::Error::New(env, "Closed.");
}

CppMdbx::~CppMdbx() {
    _dbClose();
}

Napi::Function CppMdbx::GetClass(Napi::Env env) {
    return DefineClass(env, "CppMdbx", {
        CppMdbx::InstanceMethod("close", &CppMdbx::Close),
        CppMdbx::InstanceMethod("getDbi", &CppMdbx::GetDbi),
        CppMdbx::InstanceMethod("clearDbi", &CppMdbx::ClearDbi),

        CppMdbx::InstanceMethod("beginTransaction", &CppMdbx::BeginTransaction),
        CppMdbx::InstanceMethod("abortTransaction", &CppMdbx::AbortTransaction),
        CppMdbx::InstanceMethod("commitTransaction", &CppMdbx::CommitTransaction),
        CppMdbx::InstanceMethod("hasTransaction", &CppMdbx::HasTransaction),

        CppMdbx::InstanceMethod("version", &CppMdbx::Version)
    });
}

void CppMdbx::_dbClose() {   
    if (_dbEnvPtr)
        _dbEnvPtr->Close();
    _dbEnvPtr.reset();
}

Napi::Value CppMdbx::BeginTransaction(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();

    _checkOpened(env);

    wrapException(env, [&]() {
        _dbEnvPtr->BeginTransaction();
    });

    return env.Undefined();
}

Napi::Value CppMdbx::HasTransaction(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();

    _checkOpened(env);

    const bool hasTransaction = _dbEnvPtr->HasTransaction();

    return Napi::Value::From(env, hasTransaction);
}

Napi::Value CppMdbx::GetDbi(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();

    _checkOpened(env);

    // создаем новый объект CppDbi
    auto obj = CppDbi::ctor.New({});
    auto ptr = CppDbi::Unwrap(obj);
    ptr->Init(_dbEnvPtr, info);

    return obj;
}

Napi::Value CppMdbx::ClearDbi(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();

    _checkOpened(env);

    Napi::Value nameValue = info[0];
    std::string name;
    if (!nameValue.IsNull() && !nameValue.IsUndefined())
        name = nameValue.ToString();

    bool remove = info[1].ToBoolean();

    wrapException(env, [&]() {
        _dbEnvPtr->ClearDbi(name, remove);
    });

    return env.Undefined();
}

Napi::Value CppMdbx::CommitTransaction(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();

    _checkOpened(env);

    wrapException(env, [&]() {
        _dbEnvPtr->CommitTransaction();
    });

    return env.Undefined();
}

Napi::Value CppMdbx::AbortTransaction(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();

    _checkOpened(env);

    wrapException(env, [&]() {
        _dbEnvPtr->AbortTransaction();
    });

    return env.Undefined();
}
