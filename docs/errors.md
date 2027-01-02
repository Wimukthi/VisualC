[Documentation](README.md) › **Errors explained**

# Errors explained

A C compiler is precise but short. VisualC adds these explanations below the message, in the tip over the marked place and in the list of problems. Turn them off under [Settings](settings.md#errors-and-help).

![A mistake with its explanation](images/quickfix.png)

The first problem is the one to repair. Those after it are often its consequences.

| The message contains | What to do |
|---|---|
| `expected ';' after expression` | Every statement in C ends with a semicolon. Put ; at the end of this line. |
| `expected ';' at end of declaration` | A variable declaration ends with a semicolon. Put ; at the end of this line. |
| `expected ';' after return` | A return statement ends with a semicolon. |
| `expected ';' after struct` | The } of a struct needs a semicolon behind it. |
| `expected ';'` | A semicolon is missing here or at the end of the line above. |
| `expected '}'` | A { was opened and never closed. Count the braces, or press Ctrl+Shift+M to see which ones belong together. |
| `extraneous closing brace` | There is one } too many. Every } needs a { before it. |
| `expected ')'` | A closing parenthesis is missing. Every ( needs a ). |
| `expected ']'` | A closing bracket is missing. Every [ needs a ]. |
| `expected '(' after` | The condition of if, while, for and switch stands in parentheses, for example if (count > 3). |
| `missing terminating '"'` | The text has no closing quotation mark. Text looks like L"Hello" and stays on one line. |
| `missing terminating '''` | A single character stands between two apostrophes, for example 'A'. Use L"..." for text. |
| `unterminated /* comment` | A comment was opened with /* and never closed with */. |
| `call to undeclared function` | C does not know a function with this name. Check the spelling and the capital letters. The built-in functions need #include "vc.h" at the top of the file. |
| `call to undeclared library function` | This function needs an #include line for its header at the top of the file. |
| `use of undeclared identifier 'form'` | Only event handlers know the form. Add Main *form to the parameters of this function and pass it on when you call it. |
| `use of undeclared identifier` | C does not know this name. Declare the variable first, as in "int count;", or check the spelling and the capital letters. |
| `unknown type name` | C does not know this type. Check the spelling, or add the #include line that declares it. |
| `no member named` | Nothing on this form has that name. Look up the name in the Properties window. Your own variables are found under form->state. |
| `is a pointer; did you mean to use '->'` | The form is reached through an arrow: form->button1, not form.button1. |
| `is not a pointer; did you mean to use '.'` | Variables inside state use a point: form->state.count. |
| `incompatible pointer types passing 'char` | Text needs an L in front of the quotation mark: L"Hello". |
| `incompatible pointer types` | Two different kinds of value meet here. Text needs an L in front of the quotation mark: L"Hello". |
| `incompatible integer to pointer conversion` | A text is expected here, and this is a number. Use CStr to turn a number into text. |
| `incompatible pointer to integer conversion` | A number is expected here, and this is a text. Use Val to turn text into a number. |
| `array type 'wchar_t` | C cannot assign text to an array with =. Use CopyText(target, text). |
| `array initializer must be` | Give the text in quotation marks here, or fill the array later with CopyText. |
| `too few arguments` | This function needs more values between its parentheses. Rest the pointer on its name to see them. |
| `too many arguments` | There are more values between the parentheses than this function takes. Rest the pointer on its name to see them. |
| `using the result of an assignment as a condition` | A single = stores a value. Use == to compare. |
| `equality comparison result unused` | == compares two values and does nothing else. Use a single = to store a value. |
| `expression result unused` | This line calculates something and throws it away. Store the result in a variable, or call a function. |
| `result of comparison against a string literal` | == compares the places in memory, not the letters. Use StrComp(a, b) == 0. |
| `self-comparison` | A value is compared with itself. One of the two names is probably wrong. |
| `unused variable` | This variable is never used. Remove it, or use it. |
| `set but not used` | The variable receives a value that is never read. |
| `unused function` | No other code calls this function. |
| `is uninitialized` | The variable has no value yet. Give it one where you declare it, for example int count = 0;. |
| `redefinition of` | This name exists twice. Rename one of them or remove it. |
| `conflicting types for` | The function was declared with other parameters further up. Both lines have to match. |
| `expression is not assignable` | The left side of = has to be a variable. |
| `invalid operands to binary expression` | These two values cannot be combined with this operator. Join texts with Concat, not with + or &. |
| `should return a value` | The function promised a result. End it with return and a value. |
| `non-void function does not return a value` | The function promised a result. End it with return and a value. |
| `void function` | This function has no result. Write return; without a value, or change void at its beginning. |
| `format specifies type` | The % code does not match the value. Use %d for a whole number, %.2f for a number with decimals and %ls for text. |
| `more '%' conversions than` | There are more % codes in the text than values behind it. |
| `data argument not used` | There are more values than % codes in the text. |
| `function definition is not allowed here` | A function starts inside another one. The } of the function above is missing. |
| `expected identifier` | A name is missing here, or something before it is incomplete. |
| `expected expression` | Something is missing here, for example a value after an operator or a comma. |
| `expected statement` | A statement is missing here. |
| `file not found` | The file named in #include does not exist. Add it with Files above the code, or check its name. |
| `implicit conversion` | The value changes when it is stored in this type. Decimals or large numbers can be lost. |
| `division by zero` | A number cannot be divided by zero. |
| `'break' statement not in` | break only works inside a loop or a switch. |
| `'continue' statement not in` | continue only works inside a loop. |
| `duplicate case value` | Two case lines have the same value. |
| `use of undeclared label` | goto needs a line with that name followed by a colon. |
| `empty body` | The ; right after the condition ends the statement, so nothing depends on it. Remove the semicolon. |
