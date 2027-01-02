/* Checks for the controls in widgets.c. The project test runs this inside a
   generated program and plays the person in front of it. */
#include "Main.ui.h"
#include "vc.h"
#include <windows.h>

static int failures,events;
static wchar_t report[600];
#define YES(test) do { if(!(test) && failures++<6) CopyText(report,Concat(report,Text(L"%d ",__LINE__))); } while(0)
#define IS(got,want) YES(!wcscmp(got,want))

void moved(Main *f) { ui_text(f->label1,Text(L"%d",++events)); }

void checks(Main *f)
{
    /* Changes made by the program run no events. */
    YES(ui_count(f->tabs1)==2); YES(!ui_index(f->tabs1)); IS(ItemOf(f->tabs1,1),L"Details");
    YES(IsWindowVisible(f->text1)); YES(!IsWindowVisible(f->button2));
    ui_select(f->tabs1,1); YES(ui_index(f->tabs1)==1); YES(!IsWindowVisible(f->text1)); YES(IsWindowVisible(f->button2));
    /* A hidden control stays hidden when its page comes back. */
    ui_visible(f->text1,0); ui_select(f->tabs1,0); YES(!IsWindowVisible(f->text1)); ui_visible(f->text1,1); YES(IsWindowVisible(f->text1));
    ui_visible(f->button2,1); YES(!IsWindowVisible(f->button2));
    ui_visible(f->tabs1,0); YES(!IsWindowVisible(f->text1)); ui_visible(f->tabs1,1); YES(IsWindowVisible(f->text1));
    YES(ui_add(f->tabs1,L"More")==2); ui_set_cell(f->tabs1,2,0,L"Most"); IS(ItemOf(f->tabs1,2),L"Most"); ui_remove(f->tabs1,2); YES(ui_count(f->tabs1)==2);

    YES(ui_value(f->progress1)==40); ui_position(f->progress1,500); YES(ui_value(f->progress1)==100);
    ui_range(f->slider1,10,20); YES(ui_value(f->slider1)==20); ui_position(f->slider1,-5); YES(ui_value(f->slider1)==10); IS(TextOf(f->slider1),L"10");
    ui_position(f->number1,7); IS(TextOf(f->number1),L"7"); ui_text(f->number1,L"250"); YES(ui_value(f->number1)==100);
    ui_range(f->number1,-3,3); ui_position(f->number1,-9); YES(ui_value(f->number1)==-3);

    YES(ui_date(f->date1)==DateSerial(2028,2,29)); ui_set_date(f->date1,DateSerial(2027,12,24)); IS(TextOf(f->date1),L"2027-12-24");
    ui_set_date(f->date1,0); YES(!ui_date(f->date1)); IS(TextOf(f->date1),L""); ui_text(f->date1,L"1999-12-31"); YES(ui_date(f->date1)==DateSerial(1999,12,31));
    ui_text(f->date1,L"2027-02-30"); YES(!ui_date(f->date1)); ui_set_date(f->calendar1,DateSerial(1850,1,1)); IS(TextOf(f->calendar1),L"1850-01-01");
    for(double d=-20000;d<80000;d+=977) { ui_set_date(f->calendar1,d?d:1); YES(ui_date(f->calendar1)==(d?d:1)); IS(TextOf(f->calendar1),Format(d?d:1,L"yyyy-mm-dd")); }

    YES(ui_count(f->listview1)==2); YES(ui_add(f->listview1,L"Chloe\t45")==2); IS(CellOf(f->listview1,2,1),L"45"); IS(CellOf(f->listview1,9,0),L""); IS(ItemOf(f->listview1,1),L"Ben\t28");
    YES(ui_set_cell(f->listview1,1,1,L"29")); YES(!ui_set_cell(f->listview1,1,7,L"x")); IS(CellOf(f->listview1,1,1),L"29");
    ui_select(f->listview1,2); YES(ui_index(f->listview1)==2); ui_remove(f->listview1,0); YES(ui_index(f->listview1)==1); YES(ui_count(f->listview1)==2);

    YES(ui_count(f->tree1)==5); IS(ItemOf(f->tree1,2),L"Pear"); int n=ui_add_child(f->tree1,0,L"Plum"); YES(n==3); IS(ItemOf(f->tree1,4),L"Vegetables");
    YES(ui_add(f->tree1,L">>Deep")==ui_count(f->tree1)-1); ui_select(f->tree1,3); YES(ui_index(f->tree1)==3); ui_expand(f->tree1,-1,1);
    ui_remove(f->tree1,0); YES(ui_count(f->tree1)==3); ui_set_cell(f->tree1,0,0,L"Greens"); IS(ItemOf(f->tree1,0),L"Greens");

    /* Like a TextBox, this one reports new text from the program as well. */
    YES(!events); ui_text(f->rich1,L"One two"); YES(events==1); IS(TextOf(f->rich1),L"One two"); SendMessageW(f->rich1,EM_SETSEL,0,3); YES(ui_rich_format(f->rich1,L"bold")); YES(ui_rich_format(f->rich1,L"color #C02030"));
    YES(!ui_rich_format(f->rich1,L"wobbly")); wchar_t path[MAX_PATH]; GetTempPathW(200,path); wcscat(path,Text(L"vc%d.rtf",(int)GetCurrentProcessId()));
    YES(ui_rich_save(f->rich1,path)); ui_text(f->rich1,L""); events=0; YES(ui_rich_load(f->rich1,path)); YES(!events); YES(!wcsncmp(TextOf(f->rich1),L"One two",7)); DeleteFileW(path);
    YES(!ui_rich_load(f->rich1,path));

    IS(ItemOf(f->statusbar1,1),L"Line 1"); ui_set_cell(f->statusbar1,0,0,L"Saved"); IS(ItemOf(f->statusbar1,0),L"Saved");
    ui_set_cell(f->combo1,1,0,L"Tea"); IS(ItemOf(f->combo1,1),L"Tea"); YES(ui_count(f->combo1)==3);
    events=0;
    ui_range(f->slider1,0,100); ui_range(f->number1,0,100); ui_position(f->number1,5); ui_select(f->listview1,0); ui_select(f->tree1,0);
    ui_set_date(f->date1,DateSerial(2027,3,15)); ui_set_date(f->calendar1,DateSerial(2027,3,15));
    ui_text(f->label1,failures?report:L"All passed");
}
