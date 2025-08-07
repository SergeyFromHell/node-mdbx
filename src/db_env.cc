#include "db_env.h"

void DbEnv::Open(const DbEnvParameters &parameters) {
    if (_env)
        throw DbException("Already opened.");

    int rc = MDBX_SUCCESS;
    MDBX_env *env = NULL;

    try {
        rc = mdbx_env_create(&env);
        CheckMdbxResult(rc);

        if (parameters.maxDbs > 0) {
            rc = mdbx_env_set_maxdbs(env, (MDBX_dbi) parameters.maxDbs);
            CheckMdbxResult(rc);
        };

        rc = mdbx_env_set_geometry(
            env,
            -1, // size_lower
            -1, // size_now
            256 * 1024 * MB, // size_upper
            4 * MB, // growth_step
            16 * MB, // shrink_threshold
            parameters.pageSize
        );
        CheckMdbxResult(rc);

        MDBX_env_flags_t envFlags = MDBX_ACCEDE | MDBX_LIFORECLAIM | (MDBX_env_flags_t) parameters.syncMode;
        if (parameters.readOnly)
            envFlags |= MDBX_RDONLY;
        rc = mdbx_env_open(env, parameters.dbPath.c_str(), envFlags, 0666);
        CheckMdbxResult(rc);

        _env = env;
        _readOnly = parameters.readOnly;
        _stringKeyMode = parameters.stringKeyMode;
        _stringValueMode = parameters.stringValueMode;
    } catch(...) {
        if (env)
            mdbx_env_close(env);
        throw;
    };
}

void DbEnv::Close() {
    if (_env) {
        mdbx_env_close(_env);
        _env = NULL;
        _readOnly = false;
        _txn = NULL;
    };
}

MDBX_dbi DbEnv::OpenDbi(const std::string &name) {
    _checkOpened();

    int rc = MDBX_SUCCESS;
    MDBX_dbi dbi = 0;
    MDBX_txn *txn = NULL;

    try {
        if (_txn == NULL) {
            MDBX_txn_flags_t txnFlags = MDBX_TXN_READWRITE;
            if (_readOnly)
                txnFlags |= MDBX_TXN_RDONLY;
            rc = mdbx_txn_begin(_env, NULL, txnFlags, &txn);
            CheckMdbxResult(rc);
        };

        MDBX_db_flags_t dbFlags = MDBX_DB_DEFAULTS;
        if (!_readOnly)
            dbFlags = MDBX_CREATE;
        rc = mdbx_dbi_open((_txn != NULL) ? _txn : txn, name.empty() ? NULL : name.c_str(), dbFlags, &dbi);
        CheckMdbxResult(rc);

        if (_txn == NULL) {
            rc = mdbx_txn_commit(txn);
            CheckMdbxResult(rc);
        };
    } catch(...) {
        if (txn)
            mdbx_txn_abort(txn);
        throw;
    };

    return dbi;
}

void DbEnv::ClearDbi(const std::string &name, bool remove) {
    _checkTransaction();
    MDBX_dbi dbi = OpenDbi(name);
    const int rc = mdbx_drop(_txn, dbi, remove);
    CheckMdbxResult(rc);
}

void DbEnv::BeginTransaction() {
    _checkNotTransaction();
    MDBX_txn_flags_t txnFlags = MDBX_TXN_READWRITE;
    if (_readOnly)
        txnFlags |= MDBX_TXN_RDONLY;
    const int rc = mdbx_txn_begin(_env, NULL, txnFlags, &_txn);
    CheckMdbxResult(rc);
}

void DbEnv::CommitTransaction() {
    _checkTransaction();

    const int rc = mdbx_txn_commit(_txn);
    _txn = NULL;

    CheckMdbxResult(rc);
}

void DbEnv::AbortTransaction() {
    _checkTransaction();

    const int rc = mdbx_txn_abort(_txn);
    _txn = NULL;

    CheckMdbxResult(rc);
}

DbEnv::~DbEnv() {
    Close();
}
