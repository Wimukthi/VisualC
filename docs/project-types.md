[Documentation](README.md) › **Types of projects**

# Types of projects

**File → New Project** asks what you want to make. Each type starts with a small example that runs.

![The New Project window](images/newproject.png)

| Type | You get | Choose it for |
|---|---|---|
| Windowed program | An exe with windows | Tools, forms and games |
| Console program | An exe for the terminal | Learning from a C book, command line tools, scripts |
| DLL | A library that programs load while they run | Functions for programs in other languages |
| Windows service | An exe that works in the background | Jobs that run when nobody is signed in |
| Static library | A library that becomes part of a program | Functions for your other C and C++ projects |

Only windowed programs have a form designer. The others start with `Main.c` and `Main.h`, which are saved under the name of the project, and the `ui_` functions are not available in them. All [built-in functions](reference.md) without `ui_` in their name work everywhere. Add `#include "vc.h"` for them.

## Console program

The program starts in the `main` function. F5 opens a console window, which stays open after the program ends so that you can read the output.

![A console program after it has ended](images/console.png)

Use `wmain(int argc, wchar_t *argv[])` in place of `main` when file names on the command line can contain letters of any language.

## DLL

Write `LIBRARY_API` in front of every function that other programs may call, in `Main.h` and nowhere else. F5 builds the DLL without starting it. **File → Export Program** saves three files:

| File | Purpose |
|---|---|
| `MyLibrary.dll` | The library. It belongs beside the program that uses it. |
| `MyLibrary.h` | Included by C and C++ programs |
| `MyLibrary.lib` | Linked by C and C++ programs |

Other languages only need the DLL. In Python: `ctypes.CDLL("./MyLibrary.dll").Add(2, 3)`

## Windows service

Write one function, `Service_Run`. VisualC supplies the rest.

![A service project in the editor](images/service.png)

```c
void Service_Run(void)
{
    ServiceLog(L"Started.");
    while (ServiceWait(60)) {
        /* This runs once a minute. */
    }
    ServiceLog(L"Stopped.");
}
```

| Function | What it does |
|---|---|
| `ServiceWait(seconds)` | Waits and returns 1. Returns 0 at once when the service must stop. |
| `ServiceLog(text)` | Writes a line to the Windows event log |
| `ServiceError(text)` | Writes an error to the Windows event log |
| `ServiceTesting()` | Returns 1 during a test in a console window |

F5 runs the service as a test. Its messages appear in a console window, and Ctrl+C stops it. To install the finished program, open a terminal **as administrator** and type:

```text
MyService install
MyService start
MyService stop
MyService uninstall
```

Keep the exe where it is after `install`, because Windows starts it from that place. A service has no desktop, so message boxes are not shown.

## Static library

F5 builds the library without starting it. **File → Export Program** saves the `.lib` file with its header. The library uses the format of the bundled compiler.

## Text in console programs and libraries

Functions such as `Concat` and `Format` return temporary text. In a windowed program it is released after each event, and in a service with each `ServiceWait`. Console programs, DLLs and static libraries keep it until the program ends. That is fine for a program that runs for a moment. In a loop that runs for hours, use your own `wchar_t` array and `swprintf`.
