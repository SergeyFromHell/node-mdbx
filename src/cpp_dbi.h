#pragma once

#include <napi.h>
#include "mdbx.h"
#include "db_env.h"
#include "utils.h"

class CppDbi 
    : public Napi::ObjectWrap<CppDbi>
{
public:
    static Napi::FunctionReference ctor;

    CppDbi(const Napi::CallbackInfo & info);

    static void Init(Napi::Env env, Napi::Object exports);

    void Init(const DbEnvPtr &dbEnvPtr, const Napi::CallbackInfo& info);

    Napi::Value Put(const Napi::CallbackInfo& info);
    Napi::Value Get(const Napi::CallbackInfo& info);
    Napi::Value Del(const Napi::CallbackInfo& info);
    Napi::Value Has(const Napi::CallbackInfo& info);
    Napi::Value ForEach(const Napi::CallbackInfo& info);
    Napi::Value Stat(const Napi::CallbackInfo& info);
    Napi::Value Keys(const Napi::CallbackInfo& info);
    Napi::Value Shift(const Napi::CallbackInfo& info);
    Napi::Value Pop(const Napi::CallbackInfo& info);

private:
    void _check(Napi::Env &env) const 
    {
        if (!_getEnvPtr(env)->IsOpened())
            throw Napi::Error::New(env, "env closed");
    }  

    std::shared_ptr<DbEnv> _getEnvPtr(Napi::Env env) const
    {
        auto ptr = env_.lock();
        if (!ptr)
            throw Napi::Error::New(env, "env closed");
        return ptr;
    }

    Napi::Value Get(Napi::Env env, const MDBX_val& key);
    // новый размещения данных
    Napi::Value Put(Napi::Env env, const MDBX_val& key, MDBX_val& value);

    std::weak_ptr<DbEnv> env_{};
    MDBX_dbi dbi_{};
    std::string key_buf_{};
    std::string val_buf_{};
};
