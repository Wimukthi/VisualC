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

VisualC brings back the way people made programs with Visual Basic 6, for the C language. Draw the window with the mouse, write what each button does, and share one small exe file. There is nothing else to install, neither for you nor for the people who use your program.

## What a program looks like

```c
void greet_click(Main *form)
{
    String name = InputBox(L"What is your name?");
    if (Len(name)) MsgBox(Concat(L"Hello ", name, L"!"), vbInformation);
}
```

`InputBox`, `MsgBox`, `Format`, `DateAdd`, `ReadText` and more than a hundred others work the way they did in Visual Basic. [See all built-in functions](docs/reference.md).

## Mistakes are caught while you type

![A missing semicolon is underlined, explained and repaired with one key](docs/images/quickfix.png)

A real C compiler reads along. Mistakes get a wavy line and an explanation in plain words, and **Ctrl+.** repairs many of them. [Read more](docs/code-editor.md#catch-mistakes-while-you-type)

## Every event is two clicks away

![The list of events of a text box](docs/images/events.png)

Choose a control on the left and an event on the right. VisualC writes the function and takes you there. [Read more](docs/code-editor.md#jump-to-an-event)

## And more

| | |
|---|---|
| **22 controls**, from buttons to databases | [See them all](docs/reference.md#controls) |
| **Properties with explanations** for fonts, colors, limits, tooltips and events | [Design a form](docs/designer.md) |
| **Search and replace** in the whole project, with regular expressions | [Find and replace](docs/code-editor.md#find-and-replace) |
| **A debugger** with breakpoints, single steps and variables | [Find bugs](docs/debugging.md) |
| **Twelve color schemes**, your own fonts and colors, automatic saving | [Settings](docs/settings.md) |
| **Menus, pictures and several windows** | [Projects](docs/projects.md) |
| **Database tables** without writing SQL | [Databases](docs/data.md) |
| **Help that works offline**, on every function and control | Press F1 |

![A finished program made with VisualC](docs/images/booking.png)

This booking form is [Examples/Booking.form](Examples/Booking.form). The [tutorial](docs/tutorial-booking.md) explains it step by step.

## Install

Download [VisualC-Setup-x64.exe](https://github.com/Wimukthi/VisualC/releases/latest/download/VisualC-Setup-x64.exe) and start it. It includes the C compiler. VisualC and the programs you make run on **64-bit Windows 10 (version 1809 or later) and Windows 11**. The release is not signed yet, so Windows may warn about an unknown publisher. [Installation](docs/installation.md) explains how to check the download.

## VisualC is made with VisualC

Choose **File → Open VisualC Source** to change the program itself with its own designer, and press F5 to start your version. [Design the IDE with itself](docs/designing-visualc.md)

To build from a checkout, run `tools\get-compiler.cmd` once and then `bootstrap.cmd`. `check.cmd` runs all tests. [Build from source](docs/development.md)

## Good to know

- Each form has one C file and one header for its variables. A project can have further source files.
- The designer draws a likeness of the controls. Run the program to see the real ones.
- Only run projects you trust. A program can do everything you can do on your computer.
