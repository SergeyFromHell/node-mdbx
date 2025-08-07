#include "cpp_dbi.h"
#include "utils.h"

Napi::FunctionReference CppDbi::ctor{};

CppDbi::CppDbi(const Napi::CallbackInfo & info)
    : Napi::ObjectWrap<CppDbi>(info) 
{   };

void CppDbi::Init(Napi::Env env, Napi::Object exports) 
{
    auto name = "CppDbi";
    auto func = DefineClass(env, name, {
        InstanceMethod("put", &CppDbi::Put),
        InstanceMethod("get", &CppDbi::Get),
        InstanceMethod("del", &CppDbi::Del),
        InstanceMethod("has", &CppDbi::Has),
        InstanceMethod("forEach", &CppDbi::ForEach),
        InstanceMethod("stat", &CppDbi::Stat),
        InstanceMethod("keys", &CppDbi::Keys),
        InstanceMethod("shift", &CppDbi::Shift),
        InstanceMethod("pop", &CppDbi::Pop),
    });

    ctor = Napi::Persistent(func);
    ctor.SuppressDestruct();
    exports.Set(name, func);
}

void CppDbi::Init(const DbEnvPtr &dbEnvPtr, const Napi::CallbackInfo& info) 
{
    dbi_ = dbEnvPtr->OpenDbi(info[0].ToString());
    env_ = dbEnvPtr;
}

Napi::Value CppDbi::Put(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    _check(env);
    
    if (info.Length() < 2) {
        Napi::TypeError::New(env, "Expected two arguments").ThrowAsJavaScriptException();
        return env.Undefined();
    }

    auto key = get(env, info[0], key_buf_);
    auto val = get(env, info[1], val_buf_);

    return Put(env, key, val);
}

Napi::Value CppDbi::Put(Napi::Env env, const MDBX_val& key, MDBX_val& value)
{
    auto ptr = _getEnvPtr(env);
    try {
        auto rc = mdbx_put(ptr->GetTransaction(), dbi_, &key, &value, MDBX_UPSERT);
        CheckMdbxResult(rc);
    } catch(std::exception &e) {
        throw Napi::Error::New(env, e.what());
    } catch(...) {
        throw Napi::Error::New(env, "error Put");
    }
    return env.Undefined();
}

Napi::Value CppDbi::Get(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    _check(env);

    static const char *err = "Expected Buffer or String argument";

    if (info.Length() < 1) {
        Napi::TypeError::New(env, err).ThrowAsJavaScriptException();
        return env.Undefined();
    }

    auto key = get(env, info[0], key_buf_);
    return Get(env, key);
}

Napi::Value CppDbi::Get(Napi::Env env, const MDBX_val& key)
{
    auto ptr = _getEnvPtr(env);

    try {
        MDBX_val val{};
        auto rc = mdbx_get(ptr->GetTransaction(), dbi_, &key, &val);
        if (rc == MDBX_NOTFOUND)
            return env.Undefined();

        CheckMdbxResult(rc);

        auto p = static_cast<const char*>(val.iov_base);
        if (ptr->IsStringValueMode()) {
            return Napi::String::New(env, p, val.iov_len);
        }
        
        return Napi::Buffer<char>::Copy(env, p, val.iov_len);
    } catch(Napi::Error &) {
        throw;
    } catch(std::exception &e) {
        throw Napi::Error::New(env, e.what());
    } catch(...) {
        throw Napi::Error::New(env, "Unknown error in CppDbi::Get");
    }
    return env.Undefined();
}

Napi::Value CppDbi::Del(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    _check(env);

    auto key = get(env, info[0], key_buf_);

    auto ptr = _getEnvPtr(env);

    return wrapException(env, [&] () {
        const int rc = mdbx_del(ptr->GetTransaction(), dbi_, &key, NULL);
        if (rc == MDBX_NOTFOUND)
            return Napi::Value::From(env, false);
        CheckMdbxResult(rc);

        return Napi::Value::From(env, true);
    });
}

Napi::Value CppDbi::Has(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    _check(env);

    auto key = get(env, info[0], key_buf_);

    auto ptr = _getEnvPtr(env);

    return wrapException(env, [&] () {
        MDBX_val value;
        const int rc = mdbx_get(ptr->GetTransaction(), dbi_, &key, &value);
        if (rc == MDBX_NOTFOUND)
            return Napi::Value::From(env, false);
        CheckMdbxResult(rc);

        return Napi::Value::From(env, true);
    });
}

// метод через курсор перебирает все ключи и вызывает переданную функцию для каждого ключа
Napi::Value CppDbi::ForEach(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    _check(env);
    
    if (info.Length() < 1 || !info[0].IsFunction()) {
        Napi::TypeError::New(env, "Expected a function as the first argument").ThrowAsJavaScriptException();
        return env.Undefined();
    }
    
    Napi::Function callback = info[0].As<Napi::Function>();
    MDBX_cursor *dbCur = NULL;
    MDBX_val key, val;
    int rc = MDBX_SUCCESS;
    size_t index = 0;

    auto ptr = _getEnvPtr(env);
    
    try {
        rc = mdbx_cursor_open(ptr->GetTransaction(), dbi_, &dbCur);
        CheckMdbxResult(rc);
        
        // Получаем первую запись
        rc = mdbx_cursor_get(dbCur, &key, &val, MDBX_FIRST);
        if (rc == MDBX_NOTFOUND) {
            mdbx_cursor_close(dbCur);
            return env.Undefined();
        }
        CheckMdbxResult(rc);
        
        // Перебираем все записи
        do {
            // Конвертируем ключ
            Napi::Value rc_key;
            auto p = static_cast<const char*>(key.iov_base);
            if (ptr->IsStringKeyMode()) {
                rc_key = Napi::String::New(env, p, key.iov_len);
            } else {
                rc_key = Napi::Buffer<char>::Copy(env, p, key.iov_len);
            }
            
            // Конвертируем значение
            Napi::Value rc_val;
            p = static_cast<const char*>(val.iov_base);
            if (ptr->IsStringValueMode()) {
                rc_val = Napi::String::New(env, p, val.iov_len);
            } else {
                rc_val = Napi::Buffer<char>::Copy(env, p, val.iov_len);
            }
            
            // Вызываем callback(value, key, index)
            Napi::Value result = callback.Call({ rc_key, rc_val, 
                Napi::Number::New(env, index) });
            
            // Проверяем, если callback вернул false - прерываем итерацию
            if (result.IsBoolean() && !result.ToBoolean()) {
                break;
            }
            
            index++;
            
            // Переходим к следующей записи
            rc = mdbx_cursor_get(dbCur, &key, &val, MDBX_NEXT);
            
        } while (rc == MDBX_SUCCESS);
        
        // MDBX_NOTFOUND в конце - это нормально
        if (rc != MDBX_NOTFOUND) {
            CheckMdbxResult(rc);
        }
        
        mdbx_cursor_close(dbCur);
        
        return env.Undefined();
        
    } catch(...) {
        if (dbCur != NULL) {
            mdbx_cursor_close(dbCur);
        }
        throw;
    }
}

Napi::Value CppDbi::Stat(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    _check(env);

    auto ptr = _getEnvPtr(env);

    return wrapException(env, [&] () {
        MDBX_stat stat;
        const int rc = mdbx_dbi_stat(ptr->GetTransaction(), dbi_, &stat, sizeof(stat));
        CheckMdbxResult(rc);

        // Создаем JavaScript объект со всеми полями статистики
        Napi::Object result = Napi::Object::New(env);
        
        result.Set("pageSize", Napi::Number::New(env, stat.ms_psize));
        result.Set("depth", Napi::Number::New(env, stat.ms_depth));
        result.Set("branchPages", Napi::Number::New(env, static_cast<double>(stat.ms_branch_pages)));
        result.Set("leafPages", Napi::Number::New(env, static_cast<double>(stat.ms_leaf_pages)));
        result.Set("overflowPages", Napi::Number::New(env, static_cast<double>(stat.ms_overflow_pages)));
        result.Set("entries", Napi::Number::New(env, static_cast<double>(stat.ms_entries)));
        result.Set("modTxnId", Napi::Number::New(env, static_cast<double>(stat.ms_mod_txnid)));

        return result;
    });
}

Napi::Value CppDbi::Keys(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    _check(env);

    auto ptr = _getEnvPtr(env);

    return wrapException(env, [&] () {
        MDBX_cursor *dbCur = NULL;
        MDBX_val key, val;
        int rc = MDBX_SUCCESS;
        
        try {
            rc = mdbx_cursor_open(ptr->GetTransaction(), dbi_, &dbCur);
            CheckMdbxResult(rc);
            
            // Создаем массив для ключей
            Napi::Array keys = Napi::Array::New(env);
            size_t index = 0;
            
            // Получаем первую запись
            rc = mdbx_cursor_get(dbCur, &key, &val, MDBX_FIRST);
            if (rc == MDBX_NOTFOUND) {
                mdbx_cursor_close(dbCur);
                return keys; // Возвращаем пустой массив
            }
            CheckMdbxResult(rc);
            
            // Перебираем все записи и собираем ключи
            do {
                // Конвертируем ключ
                Napi::Value jsKey;
                auto p = static_cast<const char*>(key.iov_base);
                if (ptr->IsStringKeyMode()) {
                    jsKey = Napi::String::New(env, p, key.iov_len);
                } else {
                    jsKey = Napi::Buffer<char>::Copy(env, p, key.iov_len);
                }
                
                keys.Set(index++, jsKey);
                
                // Переходим к следующей записи
                rc = mdbx_cursor_get(dbCur, &key, &val, MDBX_NEXT);
                
            } while (rc == MDBX_SUCCESS);
            
            // MDBX_NOTFOUND в конце - это нормально
            if (rc != MDBX_NOTFOUND) {
                CheckMdbxResult(rc);
            }
            
            mdbx_cursor_close(dbCur);
            
            return keys;
            
        } catch(...) {
            if (dbCur != NULL) {
                mdbx_cursor_close(dbCur);
            }
            throw;
        }
    });
}

Napi::Value CppDbi::Shift(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    _check(env);

    auto ptr = _getEnvPtr(env);

    return wrapException(env, [&] () -> Napi::Value {
        MDBX_cursor *dbCur = NULL;
        MDBX_val key, val;
        int rc = MDBX_SUCCESS;
        
        try {
            rc = mdbx_cursor_open(ptr->GetTransaction(), dbi_, &dbCur);
            CheckMdbxResult(rc);
            
            // Получаем первую запись (наименьший ключ)
            rc = mdbx_cursor_get(dbCur, &key, &val, MDBX_FIRST);
            if (rc == MDBX_NOTFOUND) {
                mdbx_cursor_close(dbCur);
                return env.Undefined(); // База данных пуста
            }
            CheckMdbxResult(rc);
            
            // Создаем объект с ключом и значением
            Napi::Object result = Napi::Object::New(env);
            
            // Конвертируем ключ
            auto p = static_cast<const char*>(key.iov_base);
            if (ptr->IsStringKeyMode()) {
                result.Set("key", Napi::String::New(env, p, key.iov_len));
            } else {
                result.Set("key", Napi::Buffer<char>::Copy(env, p, key.iov_len));
            }
            
            // Конвертируем значение
            p = static_cast<const char*>(val.iov_base);
            if (ptr->IsStringValueMode()) {
                result.Set("value", Napi::String::New(env, p, val.iov_len));
            } else {
                result.Set("value", Napi::Buffer<char>::Copy(env, p, val.iov_len));
            }
            
            // Удаляем запись
            rc = mdbx_cursor_del(dbCur, MDBX_UPSERT);
            CheckMdbxResult(rc);
            
            mdbx_cursor_close(dbCur);
            
            return result;
            
        } catch(...) {
            if (dbCur != NULL) {
                mdbx_cursor_close(dbCur);
            }
            throw;
        }
    });
}

Napi::Value CppDbi::Pop(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    _check(env);

    auto ptr = _getEnvPtr(env);

    return wrapException(env, [&] () -> Napi::Value {
        MDBX_cursor *dbCur = NULL;
        MDBX_val key, val;
        int rc = MDBX_SUCCESS;
        
        try {
            rc = mdbx_cursor_open(ptr->GetTransaction(), dbi_, &dbCur);
            CheckMdbxResult(rc);
            
            // Получаем последнюю запись (наибольший ключ)
            rc = mdbx_cursor_get(dbCur, &key, &val, MDBX_LAST);
            if (rc == MDBX_NOTFOUND) {
                mdbx_cursor_close(dbCur);
                return env.Undefined(); // База данных пуста
            }
            CheckMdbxResult(rc);
            
            // Создаем объект с ключом и значением
            Napi::Object result = Napi::Object::New(env);
            
            // Конвертируем ключ
            auto p = static_cast<const char*>(key.iov_base);
            if (ptr->IsStringKeyMode()) {
                result.Set("key", Napi::String::New(env, p, key.iov_len));
            } else {
                result.Set("key", Napi::Buffer<char>::Copy(env, p, key.iov_len));
            }
            
            // Конвертируем значение
            p = static_cast<const char*>(val.iov_base);
            if (ptr->IsStringValueMode()) {
                result.Set("value", Napi::String::New(env, p, val.iov_len));
            } else {
                result.Set("value", Napi::Buffer<char>::Copy(env, p, val.iov_len));
            }
            
            // Удаляем запись
            rc = mdbx_cursor_del(dbCur, MDBX_UPSERT);
            CheckMdbxResult(rc);
            
            mdbx_cursor_close(dbCur);
            
            return result;
            
        } catch(...) {
            if (dbCur != NULL) {
                mdbx_cursor_close(dbCur);
            }
            throw;
        }
    });
}