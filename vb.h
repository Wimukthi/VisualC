/* Friendly built-in functions in the style of Visual Basic. Include this
   after "Main.ui.h" or "ui.h". Everything here is ordinary C.

   Text results are temporary. They stay valid until the event handler that
   asked for them returns. Use CopyText to keep one in MainState. */
#pragma once
#include <stddef.h>
#include <wchar.h>
typedef struct HWND__ *UiControl;
typedef const wchar_t *String;
typedef double Date; /* Days since 30 December 1899. The fraction is the time. */

enum { False, True };
enum {
    vbOKOnly=0, vbOKCancel=1, vbAbortRetryIgnore=2, vbYesNoCancel=3, vbYesNo=4, vbRetryCancel=5,
    vbCritical=16, vbQuestion=32, vbExclamation=48, vbInformation=64,
    vbDefaultButton1=0, vbDefaultButton2=256, vbDefaultButton3=512
};
enum { vbOK=1, vbCancel, vbAbort, vbRetry, vbIgnore, vbYes, vbNo };
enum { vbBinaryCompare, vbTextCompare };
enum { vbUpperCase=1, vbLowerCase, vbProperCase };
enum { vbSunday=1, vbMonday, vbTuesday, vbWednesday, vbThursday, vbFriday, vbSaturday };
#define vbCr L"\r"
#define vbLf L"\n"
#define vbCrLf L"\r\n"
#define vbNewLine L"\r\n"
#define vbTab L"\t"

/* The form runtime reads state.h, which may use the types above. It has
   its own meaning for a few of the names below. */
#ifndef VISUALC_RUNTIME
#define VB_EXPAND(x) x
#define VB_PICK2(a,b,name,...) name
#define VB_PICK3(a,b,c,name,...) name
#define VB_PICK4(a,b,c,d,name,...) name

/* Messages and questions */
#define MsgBox(...) VB_EXPAND(VB_PICK3(__VA_ARGS__,vb_msgbox3,vb_msgbox2,vb_msgbox1,0))(__VA_ARGS__)
#define InputBox(...) VB_EXPAND(VB_PICK3(__VA_ARGS__,vb_inputbox3,vb_inputbox2,vb_inputbox1,0))(__VA_ARGS__)
int vb_msgbox1(String text);
int vb_msgbox2(String text,int buttons);
int vb_msgbox3(String text,int buttons,String title);
String vb_inputbox1(String prompt);
String vb_inputbox2(String prompt,String title);
String vb_inputbox3(String prompt,String title,String start);
int InputCancelled(void);
String ShowOpen(String filter);
String ShowSave(String filter,String name);
String ShowFolder(String title);
int ShowColor(int start);
void SoundBeep(void);

/* Text */
#define Concat(...) vb_concat(__VA_ARGS__,(String)0)
#define Mid(...) VB_EXPAND(VB_PICK3(__VA_ARGS__,vb_mid3,vb_mid2,0,0))(__VA_ARGS__)
#define InStr(...) VB_EXPAND(VB_PICK4(__VA_ARGS__,vb_instr4,vb_instr3,vb_instr2,0,0))(__VA_ARGS__)
#define StrComp(...) VB_EXPAND(VB_PICK3(__VA_ARGS__,vb_strcomp3,vb_strcomp2,0,0))(__VA_ARGS__)
#define Split(...) VB_EXPAND(VB_PICK3(__VA_ARGS__,vb_split3,vb_split2,0,0))(__VA_ARGS__)
String Text(String format,...);
String vb_concat(String first,...);
int Len(String text);
String Left(String text,int count);
String Right(String text,int count);
String vb_mid2(String text,int start);
String vb_mid3(String text,int start,int count);
String Trim(String text);
String LTrim(String text);
String RTrim(String text);
String UCase(String text);
String LCase(String text);
String StrConv(String text,int conversion);
int vb_instr2(String text,String find);
int vb_instr3(int start,String text,String find);
int vb_instr4(int start,String text,String find,int compare);
int InStrRev(String text,String find);
String Replace(String text,String find,String with);
int vb_strcomp2(String a,String b);
int vb_strcomp3(String a,String b,int compare);
String StrReverse(String text);
String Space(int count);
String Repeat(String text,int count);
String Chr(int code);
int Asc(String text);
String *vb_split2(String text,String separator);
String *vb_split3(String text,String separator,int *count);
String Join(String *parts,int count,String separator);
/* Copies into an array such as form->state.name and always fits. */
#ifdef __clang__
#define VB_ROOM(target) (sizeof(target)/sizeof *(target)+0*sizeof(char[1-2*__builtin_types_compatible_p(__typeof__(target),__typeof__(&(target)[0]))]))
#else
#define VB_ROOM(target) (sizeof(target)/sizeof *(target))
#endif
#define CopyText(target,text) vb_copy((target),VB_ROOM(target),(text))
int vb_copy(wchar_t *target,size_t room,String text);

/* Controls */
String TextOf(UiControl control);
String ItemOf(UiControl control,int index);

/* Numbers */
#define Format(...) VB_EXPAND(VB_PICK2(__VA_ARGS__,vb_format2,vb_format1,0))(__VA_ARGS__)
#define Round(...) VB_EXPAND(VB_PICK2(__VA_ARGS__,vb_round2,vb_round1,0))(__VA_ARGS__)
#define IIf(test,yes,no) ((test)?(yes):(no))
String vb_format1(double value);
String vb_format2(double value,String pattern);
double Val(String text);
int IsNumeric(String text);
String CStr(double value);
int CInt(double value);
String Hex(int value);
String Oct(int value);
double Abs(double value);
int Sgn(double value);
double Sqr(double value);
double Int(double value);
double Fix(double value);
double vb_round1(double value);
double vb_round2(double value,int digits);
double Rnd(void);
int RandomInt(int low,int high);
void Randomize(int seed);

/* Dates and times */
Date Now(void);
Date Today(void);
Date TimeOfDay(void);
double Timer(void);
Date DateSerial(int year,int month,int day);
Date TimeSerial(int hour,int minute,int second);
Date DateValue(String text);
int IsDate(String text);
int Year(Date date);
int Month(Date date);
int Day(Date date);
int Hour(Date date);
int Minute(Date date);
int Second(Date date);
int Weekday(Date date);
String MonthName(int month);
String WeekdayName(int weekday);
Date DateAdd(String interval,int count,Date date);
int DateDiff(String interval,Date from,Date to);

/* Files and folders */
String ReadText(String path);
int WriteText(String path,String text);
int AppendText(String path,String text);
int FileExists(String path);
int FolderExists(String path);
double FileLen(String path);
Date FileDateTime(String path);
int FileCopy(String from,String to);
int RenameFile(String from,String to);
int Kill(String path);
int MkDir(String path);
int RmDir(String path);
String Dir(String pattern);
String DirNext(void);
String CurDir(void);
int ChDir(String path);
String AppPath(void);
String ErrorText(void);

/* Programs, clipboard and saved settings */
#define Shell(command) vb_shell(command)
int vb_shell(String command);
int Launch(String target);
String Environ(String name);
String ClipboardText(void);
int SetClipboardText(String text);
#define GetSetting(...) VB_EXPAND(VB_PICK4(__VA_ARGS__,vb_setting4,vb_setting3,0,0,0))(__VA_ARGS__)
int SaveSetting(String app,String section,String key,String value);
String vb_setting3(String app,String section,String key);
String vb_setting4(String app,String section,String key,String missing);
int DeleteSetting(String app,String section,String key);
int DoEvents(void);
int Pause(double seconds);
#endif
