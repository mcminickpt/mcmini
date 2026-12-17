#ifndef INCLUDE_MCMINI_MCCOMMON_HPP
#define INCLUDE_MCMINI_MCCOMMON_HPP

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

// None: normal output
// Red: program error
// Dark red: mcmini error
// Green: success / common sense use case
// Yellow: warning
// blue: whatever else needs to be highlighted but can't find a color (e.g. [ Done ] )

#define HIGHLIGHT_LIST(X)            \
  X(HL_NONE,     "")                 \
  X(HL_RED,      "\033[31m")         \
  X(HL_DARKRED,  "\033[38;5;88m")    \
  X(HL_GREEN,    "\033[32m")         \
  X(HL_YELLOW,   "\033[33m")         \
  X(HL_BLUE,     "\033[34m")



#define HL_ENUM_ENTRY(id, code) id, // we only want id here
enum highlight_options {
  HIGHLIGHT_LIST(HL_ENUM_ENTRY)
  HL_COUNT // the last member of the enum, = get the count
};
#undef HL_ENUM_ENTRY

int vmcprintf(const char *format, va_list args);
int mcprintf(const char *format, ...);
int printf_highlight(enum highlight_options style, const char *format, ...);
void mcwrite(const char *str);
void mcflush();
bool is_redirect_stdout(bool strip_newline);

#endif /* INCLUDE_MCMINI_MCCOMMON_HPP */
