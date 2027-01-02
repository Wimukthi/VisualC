#pragma once
#include <stddef.h>
/* What a project becomes. Only the first kind has forms. The others have one
   main source, Main.c, and its header, Main.h. */
enum { KIND_WINDOW, KIND_CONSOLE, KIND_DLL, KIND_SERVICE, KIND_LIBRARY, KINDS };
typedef struct { int optimize,strict; wchar_t name[49]; int theme,warn,symbols,major,minor,patch,kind; } Settings;
/* One line of the menu editor. Level 0 is a heading and level 1 an item. */
typedef struct { int level,separator,key,mods; char caption[128],shortcut[32],handler[64]; } MenuLine;
/* Hears what a build does. The call comes from the thread that builds. */
extern void (*build_progress)(const char *);
int build_project(const char *target);
int build_workspace(unsigned id,int count,int startup,int debug,const Settings *config);
int semantic_header(const char *dir);
int menu_line(const char *text,MenuLine *out);
void cancel_build(void);
void build_includes(void);
