#include <stdbool.h>
#include <unistd.h>
#include "MCCommon.h"

#define HL_CODE_ENTRY(id, code) code, // just want the code in the array
static const char *const highlight_codes[] = {
  HIGHLIGHT_LIST(HL_CODE_ENTRY)
};
#undef HL_CODE_ENTRY

/* We want to allow GDB to temporarily set mcprintf_redirect to true,
 * so that mcprintf() does not immediately print to stdout.
 * A GDB script can then use:
 * gdb.execute("call mcprintf_redirect()")
 *   ...
 * gdb.execute("call mcprintf_stop_redirect()")
 * output = gdb.parse_and_eval("mcprintf_redirect_output").string()
 *   and later do:  (gdb) python print(output)
 *
 * The GDB variable max-value-size (default: 64 KB) determines
 * the maximum size of mcprintf_redirect_output[];
 */
static char mcprintf_redirect_output[10000];
#define NORMAL (-1)
static int mcprintf_idx = NORMAL;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
static void mcprintf_redirect()
{
  mcprintf_idx = 0;
  mcprintf_redirect_output[0] = '\0';
}
static void mcprintf_stop_redirect() { mcprintf_idx = NORMAL; }
#pragma GCC diagnostic pop

bool is_redirect_stdout(bool strip_newline) {
  if (mcprintf_idx != NORMAL && strip_newline) { mcprintf_idx--; }
  return mcprintf_idx != NORMAL;
}

int
vmcprintf(const char *format, va_list args)
{
  int ret = -1;
  if (! is_redirect_stdout(false)) {
    ret = vprintf(format, args);
    mcflush();
  } else {
    if (mcprintf_idx >= sizeof mcprintf_redirect_output - 200) {
      snprintf(mcprintf_redirect_output + sizeof mcprintf_redirect_output - 200,
               200, "%s",
               "\n*** McMini: mcprintf_redirect_output full;"
               " Increase it and GDB max-value-size?\n");
    } else {
      ret = vsnprintf(mcprintf_redirect_output + mcprintf_idx,
                      sizeof mcprintf_redirect_output - mcprintf_idx,
                      format, args);
      mcprintf_idx += ret;
      if (ret >= sizeof mcprintf_redirect_output) { // then truncate:
        mcprintf_redirect_output[sizeof(mcprintf_redirect_output) - 1] = '\0';
      }
    }
  }
  return ret;
}

// this should no longer be used
int
mcprintf(const char *format, ...)
{
  va_list args;
  va_start(args, format);
  int ret = vmcprintf(format, args);
  va_end(args);
  return ret;
}

int printf_highlight(enum highlight_options style, const char *format, ...){
  va_list args;
  va_start(args, format);

  if(style < 0 || style >= HL_COUNT) style = HL_NONE;
  
  // Only output the color if: we are in the terminal and the stdout is not redirected
  bool use_color =  style != HL_NONE &&
                    !is_redirect_stdout(false) &&
                    isatty(STDOUT_FILENO);        // man isatty: test whether a file descriptor refers to a terminal
  if(use_color) fputs(highlight_codes[style], stdout);

  int res = vmcprintf(format, args);

  if(use_color){
    fputs("\033[0m", stdout);
    mcflush(); // reset the color immediately
  }

  va_end(args);
  return res;
}

void
mcflush()
{
  fflush(stdout);
  fflush(stderr);
}

void
mcwrite(const char *str)
{}
