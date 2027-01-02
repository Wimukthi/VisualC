[Documentation](README.md) › **Learn C**

# Learn C

You need no experience. Nine small projects lead from your first button to a game. Each one runs from the first minute, and you change it step by step.

Choose **Help → Learn C** or press **Shift+F1**.

![The Learn C window with a step that has been solved](images/lesson.png)

1. Read the step and change the code in the editor beside it.
2. Press **F5** to see what your change does.
3. Click **Check**. VisualC looks at your code and tells you what is still missing.

**Show me** makes the change for you, so you never get stuck. A ✓ marks finished lessons. Every lesson opens as a new project. Save it under your own name when you like what it has become.

## The lessons

| Lesson | You make | You learn |
|---|---|---|
| Say hello | A window that greets you | Running a program, text, questions, colors |
| Count the clicks | A click counter with a prize | Variables and `if` |
| Guess my number | A guessing game that gives hints | Comparing, `else if`, random numbers |
| Draw with loops | Hundreds of colored circles | `for`, and a loop inside a loop |
| Make a paint program | A drawing program for the mouse | Functions and your own brushes |
| Bounce a ball | A ball with walls around it | Movement and a Timer |
| Let it snow | A snowstorm | Arrays, and finding a real mistake |
| Catch the apples | A game with points | Keys, structures and ever faster apples |
| Ask for memory | Bars that sort themselves | `malloc`, `free` and pointers |

![The finished apple game](images/lesson-catch.png)

![Random circles, drawn by a few lines of C](images/lesson-circles.png)

## Drawing and games

The lessons use a few functions that you can use in every form. Put a PictureBox on it, and a Timer when something should move.

| To | Use |
|---|---|
| Draw | [ui_draw_circle](reference/functions/ui_draw_circle.md), [ui_draw_line](reference/functions/ui_draw_line.md), [ui_draw_box](reference/functions/ui_draw_box.md), [ui_draw_text](reference/functions/ui_draw_text.md) |
| Start with a clean picture | [ui_draw_clear](reference/functions/ui_draw_clear.md) |
| Follow the mouse | [ui_mouse_x](reference/functions/ui_mouse_x.md), [ui_mouse_y](reference/functions/ui_mouse_y.md), [ui_mouse_down](reference/functions/ui_mouse_down.md) |
| Ask for a key | [ui_key_down](reference/functions/ui_key_down.md) |

Lines and circles have smooth edges. Places and sizes use the units of the form designer, so a drawing looks the same on every screen.

## Next steps

- [Your first program](getting-started.md) shows how to draw your own window.
- [Memory mistakes](memory.md) explains what the warnings about memory mean.
