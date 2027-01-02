/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
/* Friendly built-in functions for messages, text, dates and files. Include this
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
    vcOKOnly=0, vcOKCancel=1, vcAbortRetryIgnore=2, vcYesNoCancel=3, vcYesNo=4, vcRetryCancel=5,
    vcCritical=16, vcQuestion=32, vcExclamation=48, vcInformation=64,
    vcDefaultButton1=0, vcDefaultButton2=256, vcDefaultButton3=512
};
enum { vcOK=1, vcCancel, vcAbort, vcRetry, vcIgnore, vcYes, vcNo };
enum { vcBinaryCompare, vcTextCompare };
enum { vcUpperCase=1, vcLowerCase, vcProperCase };
enum { vcSunday=1, vcMonday, vcTuesday, vcWednesday, vcThursday, vcFriday, vcSaturday };
#define vcCr L"\r"
#define vcLf L"\n"
#define vcCrLf L"\r\n"
#define vcNewLine L"\r\n"
#define vcTab L"\t"

/* The form runtime reads state.h, which may use the types above. It has
   its own meaning for a few of the names below. */
#ifndef VISUALC_RUNTIME
#define VC_EXPAND(x) x
#define VC_PICK2(a,b,name,...) name
#define VC_PICK3(a,b,c,name,...) name
#define VC_PICK4(a,b,c,d,name,...) name

/* Messages and questions */
#define MsgBox(...) VC_EXPAND(VC_PICK3(__VA_ARGS__,vc_msgbox3,vc_msgbox2,vc_msgbox1,0))(__VA_ARGS__)
#define InputBox(...) VC_EXPAND(VC_PICK3(__VA_ARGS__,vc_inputbox3,vc_inputbox2,vc_inputbox1,0))(__VA_ARGS__)
int vc_msgbox1(String text);
int vc_msgbox2(String text,int buttons);
int vc_msgbox3(String text,int buttons,String title);
String vc_inputbox1(String prompt);
String vc_inputbox2(String prompt,String title);
String vc_inputbox3(String prompt,String title,String start);
int InputCancelled(void);
String ShowOpen(String filter);
String ShowSave(String filter,String name);
String ShowFolder(String title);
int ShowColor(int start);
void SoundBeep(void);
int PopupMenu(String items);

/* Text */
#define Concat(...) vc_concat(__VA_ARGS__,(String)0)
#define Mid(...) VC_EXPAND(VC_PICK3(__VA_ARGS__,vc_mid3,vc_mid2,0,0))(__VA_ARGS__)
#define InStr(...) VC_EXPAND(VC_PICK4(__VA_ARGS__,vc_instr4,vc_instr3,vc_instr2,0,0))(__VA_ARGS__)
#define StrComp(...) VC_EXPAND(VC_PICK3(__VA_ARGS__,vc_strcomp3,vc_strcomp2,0,0))(__VA_ARGS__)
#define Split(...) VC_EXPAND(VC_PICK3(__VA_ARGS__,vc_split3,vc_split2,0,0))(__VA_ARGS__)
String Text(String format,...);
String vc_concat(String first,...);
int Len(String text);
String Left(String text,int count);
String Right(String text,int count);
String vc_mid2(String text,int start);
String vc_mid3(String text,int start,int count);
String Trim(String text);
String LTrim(String text);
String RTrim(String text);
String UCase(String text);
String LCase(String text);
String StrConv(String text,int conversion);
int vc_instr2(String text,String find);
int vc_instr3(int start,String text,String find);
int vc_instr4(int start,String text,String find,int compare);
int InStrRev(String text,String find);
String Replace(String text,String find,String with);
int vc_strcomp2(String a,String b);
int vc_strcomp3(String a,String b,int compare);
String StrReverse(String text);
String Space(int count);
String Repeat(String text,int count);
String Chr(int code);
int Asc(String text);
String *vc_split2(String text,String separator);
String *vc_split3(String text,String separator,int *count);
String Join(String *parts,int count,String separator);
/* Copies into an array such as form->state.name and always fits. */
#ifdef __clang__
#define VC_ROOM(target) (sizeof(target)/sizeof *(target)+0*sizeof(char[1-2*__builtin_types_compatible_p(__typeof__(target),__typeof__(&(target)[0]))]))
#else
#define VC_ROOM(target) (sizeof(target)/sizeof *(target))
#endif
#define CopyText(target,text) vc_copy((target),VC_ROOM(target),(text))
int vc_copy(wchar_t *target,size_t room,String text);

/* Controls */
String TextOf(UiControl control);
String ItemOf(UiControl control,int index);
String CellOf(UiControl control,int row,int column);

/* Numbers */
#define Format(...) VC_EXPAND(VC_PICK2(__VA_ARGS__,vc_format2,vc_format1,0))(__VA_ARGS__)
#define Round(...) VC_EXPAND(VC_PICK2(__VA_ARGS__,vc_round2,vc_round1,0))(__VA_ARGS__)
#define IIf(test,yes,no) ((test)?(yes):(no))
String vc_format1(double value);
String vc_format2(double value,String pattern);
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
double vc_round1(double value);
double vc_round2(double value,int digits);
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
#define Shell(command) vc_shell(command)
int vc_shell(String command);
int Launch(String target);
String Environ(String name);
String ClipboardText(void);
int SetClipboardText(String text);
#define GetSetting(...) VC_EXPAND(VC_PICK4(__VA_ARGS__,vc_setting4,vc_setting3,0,0,0))(__VA_ARGS__)
int SaveSetting(String app,String section,String key,String value);
String vc_setting3(String app,String section,String key);
String vc_setting4(String app,String section,String key,String missing);
int DeleteSetting(String app,String section,String key);
int DoEvents(void);
int Pause(double seconds);
#endif
