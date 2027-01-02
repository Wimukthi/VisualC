<p align="center"><img src="assets/VisualC.png" alt="VisualC" width="128"></p>

<h1 align="center">VisualC</h1>

<p align="center"><strong>Draw a window. Double-click a button. Write C.</strong></p>
<p align="center">
  <a href="https://github.com/Wimukthi/VisualC/releases/latest/download/VisualC-Setup-x64.exe">Download for Windows</a> ·
  <a href="docs/getting-started.md">Your first program</a> ·
  <a href="docs/README.md">Documentation</a> ·
  <a href="docs/reference.md">Reference</a>
</p>

![The VisualC designer with the toolbox, a form and its properties](docs/images/designer.png)

VisualC makes programming in C visual and fun. Draw the window with the mouse, write what each button does, and share one small exe file. There is nothing else to install, neither for you nor for the people who use your program.

## What a program looks like

```c
void greet_click(Main *form)
{
    String name = InputBox(L"What is your name?");
    if (Len(name)) MsgBox(Concat(L"Hello ", name, L"!"), vcInformation);
}
```

`InputBox`, `MsgBox`, `Format`, `DateAdd`, `ReadText` and more than a hundred others take care of everyday jobs in one line. [See all built-in functions](docs/reference.md).

## Learn C by playing

![A lesson beside the code](docs/images/lesson.png)

Nine small projects start from zero: a greeting, a paint program, a bouncing ball, a game. Change them step by step, and VisualC checks each step. [Learn C](docs/learn-c.md)

## Mistakes are caught while you type

![A missing semicolon is underlined, explained and repaired with one key](docs/images/quickfix.png)

A real C compiler reads along. Mistakes get a wavy line and an explanation in plain words, and **Ctrl+.** repairs many of them. [Read more](docs/code-editor.md#catch-mistakes-while-you-type)

## Memory mistakes cannot hide

![A program that wrote past the end of an array, stopped at the line](docs/images/mistake.png)

VisualC warns while you type when code writes past the end of an array, uses freed memory or forgets `free`. Press F5, and a program that makes such a mistake stops at the line. [Memory mistakes](docs/memory.md)

## Every event is two clicks away

![The list of events of a text box](docs/images/events.png)

Choose a control on the left and an event on the right. VisualC writes the function and takes you there. [Read more](docs/code-editor.md#jump-to-an-event)

## And more

| | |
|---|---|
| **33 controls**, from buttons to tabs, tables and calendars, all with a dark mode | [See them all](docs/reference.md#controls) |
| **Properties with explanations** for fonts, colors, limits, tooltips and events | [Design a form](docs/designer.md) |
| **A fast editor** that stays quick in files with millions of lines | [Write code](docs/code-editor.md) |
| **Your own workspace**: move and resize panels, choose the toolbar buttons | [Arrange VisualC](docs/designer.md#arrange-visualc-itself) |
| **Search and replace** in the whole project, with regular expressions | [Find and replace](docs/code-editor.md#find-and-replace) |
| **A debugger** with breakpoints, single steps and variables | [Find bugs](docs/debugging.md) |
| **Twelve color schemes**, your own fonts and colors, automatic saving | [Settings](docs/settings.md) |
| **Windows, console programs, DLLs, services and libraries** | [Types of projects](docs/project-types.md) |
| **Menus, pictures and several windows** | [Projects](docs/projects.md) |
| **Database tables** without writing SQL | [Databases](docs/data.md) |
| **Help that works offline**, on every function and control | Press F1 |

![A finished program made with VisualC](docs/images/booking.png)

This booking form is [Examples/Booking.visualc](Examples/Booking.visualc). The [tutorial](docs/tutorial-booking.md) explains it step by step.

## Install

Download [VisualC-Setup-x64.exe](https://github.com/Wimukthi/VisualC/releases/latest/download/VisualC-Setup-x64.exe) and start it. It includes the C compiler. VisualC and the programs you make run on **64-bit Windows 10 (version 1809 or later) and Windows 11**. The release is not signed yet, so Windows may warn about an unknown publisher. [Installation](docs/installation.md) explains how to check the download.

## VisualC is made with VisualC

Choose **File → Open VisualC Source** to change the program itself with its own designer, and press F5 to start your version. [Design the IDE with itself](docs/designing-visualc.md)

To build from a checkout, run `tools\get-compiler.cmd` once and then `bootstrap.cmd`. `check.cmd` runs all tests. [Build from source](docs/development.md)

## Good to know

- Each form has one C file and one header for its variables. A project can have further source files.
- The designer draws a likeness of the controls. Run the program to see the real ones.
- Only run projects you trust. A program can do everything you can do on your computer.

## License

**The programs you make are yours.** Choose any license for them, sell them, or keep their source code to yourself.

VisualC itself is free software under the [GNU General Public License, version 3](LICENSE). Every program you make contains some code from VisualC, for example the code that draws its controls. The [VisualC Runtime Exception](LICENSE-EXCEPTION) allows you to use this code in your programs without the rules of the GPL. The same goes for the code of the examples and lessons.

If you share a changed version of VisualC itself, the GPL applies and you have to share its source code, too.

The bundled LLVM tools keep [their own license](native/LICENSE.TXT), Apache 2.0 with LLVM exceptions.
