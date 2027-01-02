/* Checks for vc.h. The project test runs this inside a generated program. */
#include "Main.ui.h"
#include "vc.h"
#include <windows.h>
#include <shlobj.h>

static int failures;
static wchar_t report[600];
static void same(int line,String got,String want)
{
    if(!wcscmp(got,want)) return;
    if(failures++<4) CopyText(report,Concat(report,Text(L"%d: %s, not %s. ",line,got,want)));
}
#define IS(got,want) same(__LINE__,got,want)
#define YES(test) same(__LINE__,(test)?L"yes":L"no",L"yes")

static void text_checks(void)
{
    IS(Left(L"Visual",3),L"Vis"); IS(Left(L"ab",9),L"ab"); IS(Left(NULL,2),L""); IS(Left(L"ab",-1),L"");
    IS(Right(L"Visual",3),L"ual"); IS(Mid(L"Visual",3,2),L"su"); IS(Mid(L"Visual",3),L"sual"); IS(Mid(L"ab",5,2),L""); IS(Mid(L"ab",1,0),L"");
    IS(Trim(L"  a b\r\n"),L"a b"); IS(LTrim(L"  a "),L"a "); IS(RTrim(L" a  "),L" a");
    IS(UCase(L"caf\u00e9"),L"CAF\u00c9"); IS(StrConv(L"don't STOP me",vcProperCase),L"Don't Stop Me");
    YES(InStr(L"banana",L"an")==2); YES(InStr(3,L"banana",L"an")==4); YES(InStr(1,L"Banana",L"b",vcTextCompare)==1);
    YES(!InStr(L"abc",L"x")); YES(InStrRev(L"a\\b\\c",L"\\")==4); YES(!InStrRev(L"a",L"abc"));
    IS(Replace(L"a-b-c",L"-",L"+ "),L"a+ b+ c"); IS(Replace(L"abc",L"",L"x"),L"abc"); IS(Replace(L"aaa",L"a",NULL),L"");
    YES(StrComp(L"a",L"A")==1); YES(!StrComp(L"a",L"A",vcTextCompare)); IS(StrReverse(L"abc"),L"cba");
    IS(Concat(Space(2),Repeat(L"=-",2),Chr(65),vcTab),L"  =-=-A\t"); YES(Asc(L"A")==65); YES(Asc(Chr(0x1F600))==0x1F600);
    int n=0; String *parts=Split(L"red,green,,blue",L",",&n);
    YES(n==4); IS(parts[1],L"green"); IS(parts[2],L""); YES(!parts[4]); IS(Join(parts,n,L"|"),L"red|green||blue");
    Split(L"",L",",&n); YES(!n); IS(Split(L"one",L",")[0],L"one");
    wchar_t brief[4]; YES(!CopyText(brief,L"abcdef")); IS(brief,L"abc"); YES(CopyText(brief,L"ab")); IS(brief,L"ab");
    IS(IIf(1,L"a",L"b"),L"a"); YES(Len(L"four")==4); YES(!Len(NULL));
}
static void number_checks(void)
{
    YES(Val(L" 12.5 kg")==12.5); YES(Val(L"&HFF")==255); YES(!Val(L"abc")); YES(!Val(L"nan")); YES(Val(L"-1e3")==-1000); YES(Val(L"5e")==5);
    YES(IsNumeric(L" -4.5 ")); YES(!IsNumeric(L"4x")); YES(!IsNumeric(L"")); YES(!IsNumeric(L"."));
    IS(CStr(0.1),L"0.1"); IS(CStr(-0.0),L"0"); YES(CInt(2.5)==3); YES(CInt(-2.5)==-3); YES(CInt(1e20)==2147483647);
    YES(Round(1.005,2)==1.01); YES(Round(2.5)==3); YES(Round(1234,-2)==1200); YES(Int(-1.5)==-2); YES(Fix(-1.5)==-1); YES(Sgn(-3)==-1);
    IS(Hex(255),L"FF"); IS(Oct(8),L"10");
    IS(Format(1234567.891,L"#,##0.00"),L"1,234,567.89"); IS(Format(0.5,L"#,##0.00"),L"0.50"); IS(Format(0.5,L"#.##"),L".5");
    IS(Format(999,L"#,##0"),L"999"); IS(Format(1000,L"#,##0"),L"1,000"); IS(Format(5,L"0,000"),L"0,005"); IS(Format(12,L"00000"),L"00012");
    IS(Format(0.256,L"0.0%"),L"25.6%"); IS(Format(-3,L"0.00"),L"-3.00"); IS(Format(-0.001,L"0.00"),L"0.00");
    IS(Format(-3,L"0;(0);\"none\""),L"(3)"); IS(Format(0,L"0;(0);\"none\""),L"none"); IS(Format(5551234,L"000-0000"),L"555-1234");
    IS(Format(1.005,L"Fixed"),L"1.01"); IS(Format(1234.5,L"Standard"),L"1,234.50"); IS(Format(1,L"Yes/No"),L"Yes"); IS(Format(7),L"7");
    IS(Format(3,L"0 \"items\""),L"3 items"); IS(Format(1e15,L"#,##0"),L"1,000,000,000,000,000");
    Randomize(5); double a=Rnd(); Randomize(5); YES(a==Rnd() && a>=0 && a<1);
    int low=0,high=0;
    for(int i=0;i<500;i++) { int r=RandomInt(1,6); YES(r>=1 && r<=6); low|=r==1; high|=r==6; }
    YES(low && high);
}
static void date_checks(void)
{
    Date d=DateSerial(2024,2,29)+TimeSerial(15,4,5);
    YES(DateSerial(1899,12,30)==0); YES(DateSerial(2024,1,1)==45292); YES(DateSerial(2024,14,1)==DateSerial(2025,2,1));
    YES(Year(d)==2024 && Month(d)==2 && Day(d)==29 && Hour(d)==15 && Minute(d)==4 && Second(d)==5); YES(Weekday(d)==vcThursday);
    YES(Day(DateSerial(1850,3,1))==1 && Year(DateSerial(1850,3,1))==1850);
    IS(Format(d,L"yyyy-mm-dd hh:mm:ss"),L"2024-02-29 15:04:05"); IS(Format(d,L"d/m/yy h:nn AM/PM"),L"29/2/24 3:04 PM");
    IS(Format(d,L"Short Time"),L"15:04"); IS(Format(d,L"\"day\" d"),L"day 29");
    IS(Format(DateAdd(L"m",1,DateSerial(2024,1,31)),L"yyyy-mm-dd"),L"2024-02-29"); IS(Format(DateAdd(L"yyyy",1,d),L"yyyy-mm-dd"),L"2025-02-28");
    IS(Format(DateAdd(L"h",10,d),L"yyyy-mm-dd hh:nn"),L"2024-03-01 01:04"); YES(DateAdd(L"d",-1,d)==d-1);
    YES(DateDiff(L"d",DateSerial(2024,1,1),d)==59); YES(DateDiff(L"m",DateSerial(2023,12,31),d)==2); YES(DateDiff(L"n",d,d+TimeSerial(1,0,0))==60);
    YES(DateDiff(L"yyyy",d,DateSerial(2020,1,1))==-4); YES(DateDiff(L"ww",DateSerial(2024,3,2),DateSerial(2024,3,3))==1);
    YES(DateValue(L"2024-02-29")==DateSerial(2024,2,29)); YES(IsDate(L"2024-02-29")); YES(!IsDate(L"soon"));
    YES(Len(MonthName(1)) && !Len(MonthName(13)) && Len(WeekdayName(vcSunday))); YES(Abs(Now()-Today()-TimeOfDay())<0.01);
    IS(WeekdayName(Weekday(d)),Format(d,L"dddd")); YES(Timer()>=0);
}
static void system_checks(void)
{
    String folder=Concat(Environ(L"TEMP"),Text(L"\\VisualC test %lu",GetCurrentProcessId())),file=Concat(folder,L"\\one.txt"),other=Concat(folder,L"\\two.txt");
    YES(MkDir(folder)); YES(FolderExists(folder)); YES(!FileExists(folder));
    YES(WriteText(file,L"caf\u00e9")); YES(AppendText(file,L"\r\nmore")); IS(ReadText(file),L"caf\u00e9\r\nmore"); YES(FileLen(file)==11);
    YES(FileCopy(file,other)); int n=0;
    for(String name=Dir(Concat(folder,L"\\*.txt"));*name;name=DirNext()) n++;
    YES(n==2); YES(Kill(other)); YES(!Kill(other)); YES(Len(ErrorText())>0); IS(ReadText(other),L"");
    YES(RenameFile(file,other)); IS(ErrorText(),L""); YES(FileExists(other)); YES(Abs(FileDateTime(other)-Now())<0.01);
    YES(WriteText(other,L"")); IS(ReadText(other),L""); IS(ErrorText(),L"");
    YES(Kill(other)); YES(RmDir(folder)); YES(!FolderExists(folder)); YES(Len(AppPath())>2 && Len(CurDir())>2);
    YES(SaveSetting(L"VisualC test",L"Window",L"Left",L"120")); IS(GetSetting(L"VisualC test",L"Window",L"Left"),L"120");
    YES(DeleteSetting(L"VisualC test",L"Window",L"Left")); IS(GetSetting(L"VisualC test",L"Window",L"Left",L"none"),L"none");
    RegDeleteTreeW(HKEY_CURRENT_USER,L"Software\\VisualC Programs\\VisualC test");
}
void checks(Main *form)
{
    String kept=Left(L"kept text",4);
    text_checks(); number_checks(); date_checks(); system_checks();
    YES(DoEvents()); YES(Pause(0.05)); IS(kept,L"kept");
    ui_text(form->label1,failures?report:L"All passed");
    IS(TextOf(form->label1),failures?report:L"All passed");
}
/* The test closes these two windows with Enter and Escape. */
void ask(Main *form)
{
    String answer=InputBox(L"Name?",L"Question",L"Ada");
    int cancelled=InputCancelled();
    int reply=MsgBox(L"Sure?",vcYesNoCancel+vcQuestion,L"Confirm");
    ui_text(form->label1,Text(L"%s %d %d",answer,cancelled,reply));
}
