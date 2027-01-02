[Documentation](../README.md) › [Reference](../reference.md) › **Constants**

# Constants

Names with a fixed meaning. They need `#include "vc.h"`.

## Buttons of a message box

Add one of these to [MsgBox](functions/msgbox.md).

| Name | Meaning |
|---|---|
| `vcOKOnly` | OK |
| `vcOKCancel` | OK and Cancel |
| `vcYesNo` | Yes and No |
| `vcYesNoCancel` | Yes, No and Cancel |
| `vcRetryCancel` | Retry and Cancel |
| `vcAbortRetryIgnore` | Abort, Retry and Ignore |
| `vcDefaultButton2` | Enter presses the second button |
| `vcDefaultButton3` | Enter presses the third button |

## Icons of a message box

Add one of these with a plus sign.

| Name | Meaning |
|---|---|
| `vcInformation` | Something worth knowing |
| `vcQuestion` | A question |
| `vcExclamation` | A warning |
| `vcCritical` | An error |

## Answers of a message box

What MsgBox returns.

| Name | Meaning |
|---|---|
| `vcOK` | OK |
| `vcCancel` | Cancel or Esc |
| `vcYes` | Yes |
| `vcNo` | No |
| `vcRetry` | Retry |
| `vcAbort` | Abort |
| `vcIgnore` | Ignore |

## Text

Characters that are hard to type.

| Name | Meaning |
|---|---|
| `vcCrLf` | Starts a new line |
| `vcTab` | A tab |

## Letters

For [StrConv](functions/strconv.md) and comparisons.

| Name | Meaning |
|---|---|
| `vcUpperCase` | ALL CAPITALS |
| `vcLowerCase` | small letters |
| `vcProperCase` | Every Word Starts With A Capital |
| `vcTextCompare` | Ignores the difference between A and a |
| `vcBinaryCompare` | A and a are different |

## Days of the week

What [Weekday](functions/weekday.md) returns.

| Name | Meaning |
|---|---|
| `vcSunday` | Sunday |
| `vcMonday` | Monday |
| `vcTuesday` | Tuesday |
| `vcWednesday` | Wednesday |
| `vcThursday` | Thursday |
| `vcFriday` | Friday |
| `vcSaturday` | Saturday |
