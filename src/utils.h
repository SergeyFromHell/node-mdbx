#pragma once

#include <string>
#include <vector>

#include <napi.h>
#include "mdbx.h"

static inline MDBX_val get(Napi::Env env, const Napi::Value &from, std::string& holder) 
{
    if (from.IsBuffer())        
    {
        auto key = from.As<Napi::Buffer<char>>();
        return MDBX_val{key.Data(), key.Length()};
    }

    if (from.IsString())
    {
        size_t length;
        napi_status status =
            napi_get_value_string_utf8(env, from, nullptr, 0, &length);
        NAPI_THROW_IF_FAILED(env, status, "");

        holder.reserve(length + 1);
        holder.resize(length);

        status = napi_get_value_string_utf8(
            env, from, holder.data(), holder.capacity(), nullptr);
        NAPI_THROW_IF_FAILED(env, status, "");

        return MDBX_val{holder.data(), holder.size()};
    }

    throw Napi::Error::New(env, "expected string or buffer");
    return {};
}

// Throwing other than Napi::Error from C++ code to calling JS code leads to program termination
template<class F>
static auto wrapException(Napi::Env env, F f) {
    try {
        return f();
    } catch(Napi::Error &) {
        throw;
    } catch(std::exception &e) {
        throw Napi::Error::New(env, e.what());
    };
}