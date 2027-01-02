/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
/* Minimal C declarations for the Windows SQLite exports used in binding.c. */
#pragma once
typedef struct sqlite3 sqlite3;
typedef struct sqlite3_stmt sqlite3_stmt;
typedef long long sqlite3_int64;
enum { SQLITE_ROW=100, SQLITE_DONE=101, SQLITE_OPEN_READWRITE=2, SQLITE_OPEN_CREATE=4 };
#define SQLITE_TRANSIENT ((void (*)(void *))-1)
const void *sqlite3_errmsg16(sqlite3 *);
int sqlite3_prepare_v2(sqlite3 *,const char *,int,sqlite3_stmt **,const char **);
int sqlite3_step(sqlite3_stmt *);
int sqlite3_column_int(sqlite3_stmt *,int);
int sqlite3_finalize(sqlite3_stmt *);
const void *sqlite3_column_text16(sqlite3_stmt *,int);
int sqlite3_bind_int64(sqlite3_stmt *,int,sqlite3_int64);
sqlite3_int64 sqlite3_column_int64(sqlite3_stmt *,int);
int sqlite3_exec(sqlite3 *,const char *,int (*)(void *,int,char **,char **),void *,char **);
int sqlite3_bind_int(sqlite3_stmt *,int,int);
int sqlite3_bind_text16(sqlite3_stmt *,int,const void *,int,void (*)(void *));
int sqlite3_changes(sqlite3 *);
sqlite3_int64 sqlite3_last_insert_rowid(sqlite3 *);
int sqlite3_close(sqlite3 *);
int sqlite3_open_v2(const char *,sqlite3 **,int,const char *);
int sqlite3_busy_timeout(sqlite3 *,int);
