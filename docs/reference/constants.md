[Documentation](../README.md) › [Reference](../reference.md) › **Constants**

# Constants

Names with a fixed meaning. They need `#include "vb.h"`.

## Buttons of a message box

Add one of these to [MsgBox](functions/msgbox.md).

| Name | Meaning |
|---|---|
| `vbOKOnly` | OK |
| `vbOKCancel` | OK and Cancel |
| `vbYesNo` | Yes and No |
| `vbYesNoCancel` | Yes, No and Cancel |
| `vbRetryCancel` | Retry and Cancel |
| `vbAbortRetryIgnore` | Abort, Retry and Ignore |
| `vbDefaultButton2` | Enter presses the second button |
| `vbDefaultButton3` | Enter presses the third button |

## Icons of a message box

Add one of these with a plus sign.

| Name | Meaning |
|---|---|
| `vbInformation` | Something worth knowing |
| `vbQuestion` | A question |
| `vbExclamation` | A warning |
| `vbCritical` | An error |

## Answers of a message box

What MsgBox returns.

| Name | Meaning |
|---|---|
| `vbOK` | OK |
| `vbCancel` | Cancel or Esc |
| `vbYes` | Yes |
| `vbNo` | No |
| `vbRetry` | Retry |
| `vbAbort` | Abort |
| `vbIgnore` | Ignore |

## Text

Characters that are hard to type.

| Name | Meaning |
|---|---|
| `vbCrLf` | Starts a new line |
| `vbTab` | A tab |

## Letters

For [StrConv](functions/strconv.md) and comparisons.

| Name | Meaning |
|---|---|
| `vbUpperCase` | ALL CAPITALS |
| `vbLowerCase` | small letters |
| `vbProperCase` | Every Word Starts With A Capital |
| `vbTextCompare` | Ignores the difference between A and a |
| `vbBinaryCompare` | A and a are different |

## Days of the week

What [Weekday](functions/weekday.md) returns.

| Name | Meaning |
|---|---|
| `vbSunday` | Sunday |
| `vbMonday` | Monday |
| `vbTuesday` | Tuesday |
| `vbWednesday` | Wednesday |
| `vbThursday` | Thursday |
| `vbFriday` | Friday |
| `vbSaturday` | Saturday |
