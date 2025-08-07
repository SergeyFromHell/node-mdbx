#pragma once

#include <memory>
#include <string>
#include <map>
#include <set>

#include "mdbx.h"
#include "utils.h"

#include "db_exception.h"

const intptr_t MB = 1048576;

class DbEnv;

typedef std::shared_ptr<DbEnv> DbEnvPtr;

enum class SyncMode {
    durable = 0,
    noMetaSync = MDBX_NOMETASYNC,
    safeNoSync = MDBX_NOMETASYNC | MDBX_SAFE_NOSYNC,
    unsafe = MDBX_NOMETASYNC | MDBX_UTTERLY_NOSYNC
};

struct DbEnvParameters {
    std::string dbPath;
    bool readOnly = false;
    intptr_t pageSize = -1;
    unsigned maxDbs = 0;
    bool stringKeyMode = true;
    bool stringValueMode = false;
    SyncMode syncMode = SyncMode::durable;
};

class DbEnv {
public:
    void Open(const DbEnvParameters &parameters);
    void Close();

    bool IsOpened() const {
        return _env != NULL;
    }

    bool IsReadOnly() const {
        return _readOnly;
    }

    MDBX_dbi OpenDbi(const std::string &name);
    void ClearDbi(const std::string &name, bool remove);

    void BeginTransaction();
    void CommitTransaction();
    void AbortTransaction();

    bool HasTransaction() const {
        return _txn != NULL;
    }

    MDBX_txn * GetTransaction() const {
        _checkTransaction();
        return _txn;
    }

    bool IsStringKeyMode() const {
        return _stringKeyMode;
    }

    bool IsStringValueMode() const {
        return _stringValueMode;
    }

    ~DbEnv();

private:
    void _checkTransaction() const {
        if (_txn == NULL)
            throw DbException("No transaction started.");
    }

    void _checkNotTransaction() const {
        if (_txn != NULL)
            throw DbException("Multiple parallel transactions.");
    }

    void _checkOpened() const {
        if (_env == NULL)
            throw DbException("Closed.");
    }

    bool _readOnly = false;
    bool _stringKeyMode = true;
    bool _stringValueMode = false;
    MDBX_env *_env = NULL;
    MDBX_txn *_txn = NULL;
};