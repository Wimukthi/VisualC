[Documentation](../../README.md) › [Reference](../../reference.md) › [Numbers](../../reference.md#numbers) › **Format**

# Format

Writes a number or a date the way you want it.

## Syntax

```c
String Format(double value[, String pattern])
```

## Parameters

| Name | Meaning |
|---|---|
| `value` | A number or a date. |
| `pattern` | How to write it. 0 always shows a digit, # shows a digit when there is one, yyyy, mm and dd show parts of a date. Names such as L"Currency", L"Percent", L"Standard", L"Long Date" and L"Short Time" work as well. |

## Return value

The formatted text.

## Example

```c
Format(1234.5, L"#,##0.00")        /* 1,234.50 */
Format(0.25, L"Percent")          /* 25.00% */
Format(Now(), L"yyyy-mm-dd hh:nn") /* 2027-01-31 14:05 */
```

## Requirements

Needs `#include "vc.h"` at the top of the file. New forms have this line, and VisualC adds it when you choose the function from a list.

## See also

[CStr](cstr.md) · [Text](text.md) · [Now](now.md)

---

← [CopyText](copytext.md) · [Val](val.md) →
