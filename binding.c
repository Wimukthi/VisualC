/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#include <windows.h>
#include <stdio.h>
#ifdef __MINGW32__
#include "native/sqlite.h"
#else
#include <winsqlite/winsqlite3.h>
#pragma comment(lib,"winsqlite3.lib")
#endif
#define MAX_FIELDS 32
typedef struct { HWND c; int check,readonly; char name[72]; wchar_t *original; } Field;
typedef struct {
    HWND button;
    sqlite3 *db;
    sqlite3_int64 id;
    int count,editing,hasRow,loading,version;
    char table[72],columns[2600];
    wchar_t error[300];
    Field fields[MAX_FIELDS];
} Binding;
static Binding *binding(HWND c) { return GetPropW(c,L"VisualC.Database"); }
static int identifier(char *out,PCWSTR name) {
    if (!*name || wcslen(name)>64 || iswdigit(*name) ||
        name[wcsspn(name,L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")]) return 0;
    return WideCharToMultiByte(CP_UTF8,0,name,-1,out,72,NULL,NULL)>0;
}
static int fail(Binding *b,PCWSTR reason) {
    PCWSTR message=reason?reason:b->db?(PCWSTR)sqlite3_errmsg16(b->db):L"Database unavailable";
    _snwprintf_s(b->error,300,_TRUNCATE,L"%s",message);
    SetWindowTextW(b->button,b->error); return 0;
}
PCWSTR ui_db_error(HWND c) {
    Binding *b=binding(c); return b?b->error:L"No database binding";
}
static int version(Binding *b) {
    sqlite3_stmt *s=NULL; int n=-1;
    if (!sqlite3_prepare_v2(b->db,"PRAGMA data_version",-1,&s,NULL) && sqlite3_step(s)==SQLITE_ROW)
        n=sqlite3_column_int(s,0);
    sqlite3_finalize(s); return n;
}
static wchar_t *value(Field *f) {
    if (f->check) return _wcsdup(SendMessageW(f->c,BM_GETCHECK,0,0)==BST_CHECKED?L"1":L"0");
    int n=GetWindowTextLengthW(f->c);
    wchar_t *text=calloc((size_t)n+1,sizeof *text);
    if (text) GetWindowTextW(f->c,text,n+1);
    return text;
}
static int dirty_record(Binding *b) {
    if (b->editing) return 1;
    for (int i=0;i<b->count;i++) {
        Field *f=&b->fields[i];
        if (f->readonly || !f->original) continue;
        wchar_t *s=value(f);
        int changed=!s || wcscmp(s,f->original); free(s);
        if (changed) return 1;
    }
    return 0;
}
static void display(Binding *b,sqlite3_stmt *s) {
    b->loading=1;
    for (int i=0;i<b->count;i++) {
        Field *f=&b->fields[i];
        PCWSTR text=s?(PCWSTR)sqlite3_column_text16(s,i+1):NULL;
        if(f->check) SendMessageW(f->c,BM_SETCHECK,text && _wtoi(text)?BST_CHECKED:BST_UNCHECKED,0);
        else SetWindowTextW(f->c,text?text:L"");
        free(f->original); f->original=value(f);
    }
    b->loading=0; b->error[0]=0;
}
static int read_row(Binding *b,int direction) {
    if (!b || !b->db || b->loading) return 0;
    char sql[4096];
    const char *where=direction==1?"WHERE rowid>?":direction==-1?"WHERE rowid<?":direction==0?"WHERE rowid=?":"";
    sprintf(sql,"SELECT rowid,%s FROM \"%s\" %s ORDER BY rowid %s LIMIT 1",
        b->columns,b->table,where,direction<0?"DESC":"ASC");
    sqlite3_stmt *s=NULL;
    b->version=version(b);
    if (sqlite3_prepare_v2(b->db,sql,-1,&s,NULL)) return fail(b,NULL);
    if (*where) sqlite3_bind_int64(s,1,b->id);
    int rc=sqlite3_step(s);
    if (rc==SQLITE_DONE && *where) { sqlite3_finalize(s); return read_row(b,direction<0?-2:2); }
    if (rc!=SQLITE_ROW && rc!=SQLITE_DONE) { fail(b,NULL); sqlite3_finalize(s); return 0; }
    b->editing=0; b->hasRow=rc==SQLITE_ROW;
    if (b->hasRow) b->id=sqlite3_column_int64(s,0);
    display(b,b->hasRow?s:NULL);
    sqlite3_finalize(s);
    wchar_t title[160];
    if (b->hasRow) swprintf_s(title,160,L"%hs   •   #%lld    ›",b->table,b->id);
    else wcscpy(title,L"No records");
    SetWindowTextW(b->button,title); return 1;
}
int ui_db_move(HWND c,int direction) {
    Binding *b=binding(c);
    if (!b || !b->db || b->loading) return 0;
    if (direction && dirty_record(b)) return fail(b,L"Save or cancel edits first");
    return read_row(b,direction);
}
int ui_db_new(HWND c) {
    Binding *b=binding(c);
    if (!b || !b->db || b->loading) return 0;
    if (dirty_record(b)) return fail(b,L"Save or cancel edits first");
    b->editing=1; display(b,NULL); SetWindowTextW(c,L"New record"); return 1;
}
static int update(HWND c,int remove) {
    Binding *b=binding(c);
    if (!b || !b->db || b->loading || (remove && (b->editing || !b->hasRow))) return 0;
    int insert=b->editing || !b->hasRow;
    char sql[6400],names[3000]="",params[256]="";
    int count=0,write[MAX_FIELDS]={0};
    for (int i=0;!remove && i<b->count;i++) {
        Field *f=&b->fields[i]; if (f->readonly) continue;
        if (!insert) {
            wchar_t *now=value(f);
            if (!now) return fail(b,L"Out of memory");
            int same=f->original && !wcscmp(now,f->original);
            free(now); if (same) continue;
        }
        write[i]=1;
        if (count++) { strcat(names,","); strcat(params,","); }
        strcat(names,"\""); strcat(names,f->name); strcat(names,insert?"\"":"\"=?"); strcat(params,"?");
    }
    if (remove) sprintf(sql,"DELETE FROM \"%s\" WHERE rowid=?",b->table);
    else if (!count) return insert?fail(b,L"No editable fields"):1;
    else if (insert) sprintf(sql,"INSERT INTO \"%s\" (%s) VALUES (%s)",b->table,names,params);
    else sprintf(sql,"UPDATE \"%s\" SET %s WHERE rowid=?",b->table,names);
    if (sqlite3_exec(b->db,"BEGIN IMMEDIATE",NULL,NULL,NULL)) return fail(b,NULL);
    sqlite3_stmt *s=NULL;
    if (!insert && b->version!=version(b)) {
        fail(b,L"Database changed. Reload this record."); goto rollback;
    }
    if (sqlite3_prepare_v2(b->db,sql,-1,&s,NULL)) goto error;
    int p=1;
    for (int i=0;!remove && i<b->count;i++) {
        Field *f=&b->fields[i]; if (!write[i]) continue;
        wchar_t *text=value(f);
        if (!text) { fail(b,L"Out of memory"); goto rollback; }
        int rc=f->check?sqlite3_bind_int(s,p,_wtoi(text)):sqlite3_bind_text16(s,p,text,-1,SQLITE_TRANSIENT);
        free(text); if (rc) goto error; p++;
    }
    if (!insert) sqlite3_bind_int64(s,p,b->id);
    if (sqlite3_step(s)!=SQLITE_DONE || sqlite3_changes(b->db)!=1) goto error;
    sqlite3_finalize(s); s=NULL;
    if (sqlite3_exec(b->db,"COMMIT",NULL,NULL,NULL)) goto error;
    if (insert) b->id=sqlite3_last_insert_rowid(b->db);
    return read_row(b,remove?1:0);
error:
    fail(b,NULL);
rollback:
    sqlite3_finalize(s); sqlite3_exec(b->db,"ROLLBACK",NULL,NULL,NULL); return 0;
}
int ui_db_delete(HWND c) { return update(c,1); }
int ui_db_save(HWND c) { return update(c,0); }
void vc_db_close(HWND c) {
    Binding *b=RemovePropW(c,L"VisualC.Database");
    if (!b) return;
    for (int i=0;i<b->count;i++) free(b->fields[i].original);
    if (b->db) sqlite3_close(b->db);
    free(b);
}
void vc_db_field(HWND c,HWND widget,PCWSTR name,int check,int readonly) {
    Binding *b=binding(c);
    if (!b) {
        b=calloc(1,sizeof *b);
        if (!b) return;
        b->button=c; SetPropW(c,L"VisualC.Database",b);
    }
    if (*b->error) return;
    if (b->count==MAX_FIELDS || !identifier(b->fields[b->count].name,name)) {
        fail(b,L"Invalid field name or too many fields"); return;
    }
    Field *f=&b->fields[b->count++];
    f->c=widget; f->check=check; f->readonly=readonly;
    if (*b->columns) strcat(b->columns,",");
    strcat(b->columns,"["); strcat(b->columns,f->name); strcat(b->columns,"]");
}
void vc_db_open(HWND c,PCWSTR spec) {
    Binding *b=binding(c);
    if (!b) { SetWindowTextW(c,L"No bound fields"); return; }
    if (*b->error) return;
    wchar_t path[256]; wcscpy_s(path,256,spec);
    wchar_t *table=wcschr(path,'|');
    if (!table || table==path || !identifier(b->table,table+1)) { fail(b,L"Expected database.db|table"); return; }
    *table=0;
    int create=path[0]=='+';
    char dbPath[1024];
    if (!WideCharToMultiByte(CP_UTF8,0,path+create,-1,dbPath,1024,NULL,NULL) ||
        sqlite3_open_v2(dbPath,&b->db,SQLITE_OPEN_READWRITE|(create?SQLITE_OPEN_CREATE:0),NULL)) {
        fail(b,L"Cannot open database"); goto invalid;
    }
    sqlite3_busy_timeout(b->db,150);
    sqlite3_exec(b->db,"PRAGMA foreign_keys=ON",NULL,NULL,NULL);
    if (create) {
        char sql[4096];
        sprintf(sql,"CREATE TABLE IF NOT EXISTS \"%s\" (id INTEGER PRIMARY KEY",b->table);
        for (int i=0;i<b->count;i++) {
            Field *f=&b->fields[i]; if (!_stricmp(f->name,"id")) continue;
            strcat(sql,",["); strcat(sql,f->name); strcat(sql,f->check?"] INTEGER":"] TEXT");
        }
        strcat(sql,")");
        if (sqlite3_exec(b->db,sql,NULL,NULL,NULL)) { fail(b,NULL); goto invalid; }
    }
    if (read_row(b,2)) return;
invalid:
    if (b->db) sqlite3_close(b->db);
    b->db=NULL;
}
