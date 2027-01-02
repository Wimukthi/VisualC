[Documentation](README.md) › **Your first program**

# Your first program

> [!TIP]
> New to programming? **Help → Learn C** starts from zero with small projects such as a paint program and a game. See [Learn C](learn-c.md).

In ten minutes you draw a window, write one line of C and have a program that runs on any 64-bit Windows 10 or 11 computer.

## Look around

Start VisualC. A small sample is open, so press **F5** to see it run, click its buttons, and close it again.

![The VisualC window with the toolbox on the left, a form in the middle and the properties on the right](images/designer.png)

| Part of the window | What it is for |
|---|---|
| **Toolbox**, left | The controls you can put on a window: buttons, text boxes, lists and more. |
| **Form**, middle | Your window while you design it. |
| **Project Explorer**, top right | The forms and files of your project. |
| **Properties**, right | The name, text, size, color and behavior of whatever is selected. Every row is explained below the list. |
| **Form Layout**, bottom right | Where your window opens on the screen. |
| **Status line**, bottom | A hint for what you are doing. |

Rest the pointer on any button, tab or tool to read what it does.

## Draw the window

1. Choose **File → New Project**, then **Windowed program**. [Types of projects](project-types.md) describes the others.
2. Drag a **Label** from the toolbox onto the form, then a **TextBox**, then a **Button**.
3. Click the label. In Properties, change **Text** to `What is your name?` and press Enter.
4. Click the button and change its **Text** to `Say hello`.

## Write the code

Double-click the button. VisualC writes an empty function and puts the caret inside it. This function runs whenever the button is pressed. Type one line:

```c
MsgBox(Concat(L"Hello ", TextOf(form->text1), L"!"), vcInformation);
```

- `form->text1` is the text box. Every control is reached by its name this way.
- `TextOf` reads what was typed, `Concat` joins texts and `MsgBox` shows a message.
- Text in C looks like `L"Hello"`, with an L in front.
- Every statement ends with a semicolon. Forget it, and VisualC underlines the place while you type. Press **Ctrl+.** to have it repaired.

## Run it

Press **F5**. Type your name and click the button.

![A message box of a finished program](images/msgbox.png)

## Save and share

- **Ctrl+S** saves the project. Choose a folder of its own, because a project consists of [several files](projects.md#the-project-file). Later, double-click the file that ends in `.visualc` to open it again.
- **File → Export Program** writes one exe file. Copy it to another computer and start it there. It needs no installation. The program is yours: you may share or sell it under any license. [More about the license](../README.md#license)

> [!TIP]
> Press **F2** for a searchable list of all built-in functions, or **F1** on a control to open its page in this documentation.

## Next steps

- [Learn C](learn-c.md) teaches the language with small games.
- [Tutorial: a booking form](tutorial-booking.md) uses dates, files, settings and checks.
- [Design a form](designer.md) explains placing, aligning and resizing.
- [Write code](code-editor.md) shows the event lists, error checking and suggestions.
