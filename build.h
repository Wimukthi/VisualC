#pragma once
#include <stddef.h>
typedef struct { int optimize,strict; wchar_t name[49]; int theme,warn,symbols,major,minor,patch; } Settings;
/* One line of the menu editor. Level 0 is a heading and level 1 an item. */
typedef struct { int level,separator,key,mods; char caption[128],shortcut[32],handler[64]; } MenuLine;
int build_project(const char *target);
int build_workspace(unsigned id,int count,int startup,int debug,const Settings *config);
int semantic_header(const char *dir);
int menu_line(const char *text,MenuLine *out);
void cancel_build(void);
void build_includes(void);
