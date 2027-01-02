/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
/* A Windows service without the usual paperwork. Write one function,
   Service_Run, and VisualC supplies everything around it.

   Started from VisualC or by hand the program runs as a test in a console
   window. In an administrator terminal it takes these commands:
       MyService install      add the service to Windows
       MyService start        start it
       MyService stop         stop it
       MyService uninstall    remove it again */
#pragma once
#include <wchar.h>

/* You write this one. Return when ServiceWait says so. */
void Service_Run(void);

/* Waits and returns 1, or returns 0 at once when the service must stop. */
int ServiceWait(double seconds);
/* Writes a line to the Windows event log, or to the console during a test. */
void ServiceLog(const wchar_t *text);
void ServiceError(const wchar_t *text);
/* 1 while the program runs as a test in a console window. */
int ServiceTesting(void);
