[Documentation](README.md) › **Memory mistakes**

# Memory mistakes

C lets you use memory directly. That makes it fast, but C itself never checks whether you use the right place. VisualC checks for you, twice: while you type and while your program runs.

## While you type

![Two memory warnings with explanations](images/safety.png)

Shortly after you stop typing, VisualC follows the ways through your code and looks for mistakes with memory. They get a wavy line, and the tip explains why it is a mistake. **F8** goes to the next one. **Ctrl+.** repairs it when there is one right answer.

<!-- safety -->

| VisualC says | Why, and what to do |
|---|---|
| This memory was given back earlier | After free the memory can belong to something else. Use it before free, and set the pointer to NULL right after free. |
| This memory was already given back earlier | free works once for each malloc. Set the pointer to NULL after free, because free(NULL) does nothing. |
| The memory for the array is never given back | Each malloc, calloc and _wcsdup needs a free on every way out of the function. Otherwise the program uses more and more memory. |
| This file is never closed | Each fopen needs an fclose on every way out of the function. Until then other programs may not be able to use the file. |
| This goes past the end of the array | An array of 5 has the numbers 0 to 4. Count while i &lt; 5, not i &lt;= 5. Writing behind the end destroys other variables. |
| This goes in front of the beginning of the array | The first element of an array has the number 0. Nothing in front of it belongs to the array. |
| This number lies outside of the array | An array of 5 has the numbers 0 to 4. Check the number before you use it. |
| This writes more than the array can hold | The rest lands in other variables. Make the array larger, or copy less. |
| The variable can be NULL here | This function needs a real address. Ask first, for example: if (!p) return; |
| The variable disappears when this function ends | Local variables exist only while their function runs. Let the caller pass an array, or return memory from malloc. |
| This value was never set | A new variable contains whatever was in memory before. Give it a value where you declare it, for example int count = 0; |
| The variable may have no value here | There is a way to this line on which the variable never received a value. Give it one where you declare it. |
| gets cannot know how large the array is | One long line destroys other variables. Use fgets(text, sizeof text, stdin) instead. |
| This text is longer than the array | The letters that do not fit land in other variables. Remember that every text needs one more place for its end. |
| This text may be longer than the array | Nobody checks how long the text is. CopyText cuts it so that it always fits. |
| This size is larger than the array | The size counts characters, not bytes. sizeof text / sizeof *text is always right. |
| The size belongs to another type | Write malloc(count * sizeof *pointer), so the size always fits the pointer. |
| free only takes memory from malloc | Arrays and texts in quotation marks are given back by C itself. |

<!-- /safety -->

The check waits until the code has no errors. It looks at one source file at a time, so it does not see a mistake that spans two files. A program without warnings can still contain one.

## While your program runs

**Start (F5)** watches every use of memory. At the first mistake your program stops, and the editor shows the line.

![The program stopped in line 8 and Output explains why](images/mistake.png)

Output names the line, and also where the memory came from or where it was given back. Without this check, such a mistake often stays hidden and breaks something else much later.

- A watched program is slower and needs more memory. **File → Export Program** always writes the program without it.
- The check needs the bundled compiler. It is not available with the compiler of Visual Studio.
- **Ctrl+F5** starts the [debugger](debugging.md) without this check.
- It does not notice when an array inside a structure runs over into the next member.

## Turn it off

Both checks have a switch under **Tools → Settings**: **Watch out for memory mistakes** on the page Errors and help, and **Stop at memory mistakes while running** on the page Projects.

## Habits that prevent most mistakes

- Give every variable a value where you declare it: `int count = 0;`
- Count with `<`, not with `<=`. An array of 5 has the numbers 0 to 4.
- Ask `if (!p) return;` after every `malloc`.
- Write the `free` at once when you write the `malloc`, then fill in the lines between them.
- Use [CopyText](reference/functions/copytext.md) for copying text. It cuts a text that does not fit.
