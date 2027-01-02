[Documentation](README.md) › **Write code**

# Write code

The editor helps while you write: it knows the controls on your form, checks each line and explains mistakes in plain words.

![The code editor with the two lists above the code](images/editor.png)

## Jump to an event

The two lists above the code are the fastest way through a form.

![Choosing an event of a text box](images/events.png)

1. Choose an object on the **left**: the form, one of its controls, the menu, or **(General)** for everything else.
2. Choose an event on the **right**. Events in **bold** already have code, and their function name stands beside them.

Choosing an event without code writes the empty function for you. Both lists follow the caret, so they always tell you where you are. With **(General)** on the left, the right list holds all your functions.

## Catch mistakes while you type

VisualC reads your code with a real C compiler while you type, and again each time you leave a line.

![A missing semicolon, its explanation and the repair](images/quickfix.png)

| You see | It means |
|---|---|
| Red wavy line | An error. The program cannot be built. |
| Other wavy line | A warning. The program can be built but probably does something you did not want. |
| **!** beside a line number | There is a problem in this line. |
| **● 1 error** above the code | The number of problems in this file. Click it for the list. |

Rest the pointer on a marked place to read the explanation. Then:

- **Ctrl+.** repairs the mistake when VisualC knows how. It adds a missing semicolon, corrects a misspelled name or adds the `#include` line for the built-in functions. Ctrl+Z takes the repair back.
- **F8** goes to the next problem.
- **Ctrl+Shift+D** lists all problems. Double-click one to go there.

![The list of problems](images/problems.png)

[Errors explained](errors.md) has the plain-word explanations in one place.

VisualC also looks for [mistakes with memory](memory.md), such as writing past the end of an array or forgetting `free`.

## Get suggestions

Type two letters or press **Ctrl+Space**. The list offers functions, controls and variables that fit. The status line describes the highlighted one. Tab or Enter accepts it.

![Suggestions for the letters Str](images/suggest.png)

| Key | Result |
|---|---|
| Ctrl+Space | Suggestions |
| Ctrl+Shift+Space | The parameters of the function you are writing |
| Ctrl+K | The type of the name at the caret |
| F12 | Go to the place where a name is declared |
| Shift+F12 | List every place that uses the name |

## Look up a function

Press **F2** for all built-in functions. Search for a word such as `date` or `file`, read the description and press **Insert**. With the caret on a function name, **F1** opens the same window on that function. Resting the pointer on the name shows a short description.

![The function browser](images/functions.png)

## Find and replace

**Ctrl+F** searches the file on screen, and **Ctrl+H** adds a second box for the replacement. The status line counts the matches, for example "3 of 12". Three switches stand beside the box:

| Switch | Key | Effect |
|---|---|---|
| Aa | Alt+C | Match case. `Name` and `name` are different. |
| W | Alt+W | Whole words only. `cat` does not find `concat`. |
| .* | Alt+R | The text is a [regular expression](#regular-expressions). |

**Ctrl+Shift+H** opens the large window. It searches all code of the project while you type.

![Find and Replace with matches in three files](images/replace.png)

1. Type what you are looking for. Every match is listed below its file, with its line.
2. Double-click a match to go there. **F3** then continues in that file.
3. **Replace all** changes every match in the list. **Undo replace** takes it back in all files, as long as you have not edited them since.

**Keep the list** moves the matches to the Output panel. Double-click a line there to go to it, one after the other.

### Regular expressions

A regular expression describes a pattern. These parts are available:

| Write | To find |
|---|---|
| `.` | Any character |
| `\d` `\w` `\s` | A digit, a letter of a name, a space. Capitals mean the opposite: `\D` is anything but a digit. |
| `[abc]` `[a-z]` `[^0-9]` | One of these characters, one from a range, anything except these |
| `*` `+` `?` | The part before it any number of times, at least once, at most once |
| `{3}` `{2,5}` | The part before it exactly 3 times, 2 to 5 times |
| `*?` `+?` | The same with as few characters as possible |
| `^` `$` `\b` | The start of a line, the end of a line, the edge of a word |
| `(...)` and a bar | A group, and a choice between two patterns |
| `\n` `\t` | A new line, a tab |
| `\.` `\(` | The character itself |

In the replacement, `$1` to `$9` insert what the groups found and `$0` the whole match.

| Task | Find | Replace with |
|---|---|---|
| Swap two arguments | `swap\((\w+), (\w+)\)` | `swap($2, $1)` |
| Remove spaces at line ends | `[ \t]+$` | |
| Add a comment mark to every line | `^` | `// ` |

## Find your way in long files

| Key | Result |
|---|---|
| Ctrl+F, F3 | [Find](#find-and-replace), find next |
| Ctrl+H | Replace in the file on screen |
| Ctrl+Shift+H | Find and replace in the whole project |
| Ctrl+G | Go to a line |
| Ctrl+Shift+M | Hide or show the block around the caret |
| Ctrl+Shift+F, Ctrl+Shift+U | Hide the inside of all functions, show everything |
| Tab, Shift+Tab | Move the selected lines right or left |
| Ctrl+mouse wheel | Larger or smaller letters |

A right click on a line number offers breakpoints and folding. A right click on a tab offers closing and showing the file in its folder.

## Very long files

The editor is made for long files. Typing and scrolling stay fast in a file with two million lines. Some help needs the compiler to read the whole file, so it stops at a limit:

| Characters in the file | What changes |
|---|---|
| More than 2 million | No search for mistakes with memory while you type. |
| More than 5 million | No check while you type. The badge above the code says so. F5 still reports every mistake. |

## Make it yours

Choose one of twelve color schemes or your own colors, another font, word wrap and more under [Settings](settings.md).

![An editor with a light color scheme, a larger font and word wrap](images/scheme.png)
