/* vi: set sw=4 ts=4: */
/*
 * Standalone libbb.h for busybox cat
 * Extracted from BusyBox and simplified for standalone use.
 *
 * Licensed under GPLv2, see file LICENSE in this source tree.
 */
#ifndef LIBBB_H
#define LIBBB_H 1

/* Feature configuration */
#define ENABLE_FEATURE_CATV 1
#define ENABLE_FEATURE_CATN 1
#define ENABLE_FEATURE_USE_SENDFILE 0
#define ENABLE_FEATURE_SYSLOG 0
#define ENABLE_LFS 1
#define CONFIG_FEATURE_COPYBUF_KB 4

/* Standard includes */
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

/* Compiler attributes */
#undef __GNUC_PREREQ
#if defined __GNUC__ && defined __GNUC_MINOR__
#define __GNUC_PREREQ(maj, min)                                                \
  ((__GNUC__ << 16) + __GNUC_MINOR__ >= ((maj) << 16) + (min))
#else
#define __GNUC_PREREQ(maj, min) 0
#endif

#define UNUSED_PARAM __attribute__((__unused__))
#define NORETURN __attribute__((__noreturn__))
#define RETURNS_MALLOC __attribute__((malloc))
#define PACKED __attribute__((__packed__))
#define ALIGNED(m) __attribute__((__aligned__(m)))

#if __GNUC_PREREQ(3, 0) && !defined(__NO_INLINE__)
#define ALWAYS_INLINE __attribute__((always_inline)) inline
#define NOINLINE __attribute__((__noinline__))
#else
#define ALWAYS_INLINE inline
#define NOINLINE
#endif

/* FAST_FUNC - may optimize function calls on some architectures */
#ifndef FAST_FUNC
#if __GNUC_PREREQ(3, 0) && defined(i386)
#define FAST_FUNC __attribute__((regparm(3), stdcall))
#else
#define FAST_FUNC
#endif
#endif

#if __GNUC_PREREQ(4, 1)
#define EXTERNALLY_VISIBLE __attribute__((visibility("default")))
#else
#define EXTERNALLY_VISIBLE
#endif

/* Alignment macros */
#if !defined(__s390__)
#define ALIGN1 __attribute__((aligned(1)))
#define ALIGN2 __attribute__((aligned(2)))
#else
#define ALIGN1
#define ALIGN2
#endif

/* Size-saving small integers */
#if defined(i386) || defined(__x86_64__) || defined(__mips__) ||               \
    defined(__cris__)
typedef signed char smallint;
typedef unsigned char smalluint;
#else
typedef int smallint;
typedef unsigned smalluint;
#endif

/* Large file support */
#if ENABLE_LFS
#if ULONG_MAX > 0xffffffff
typedef unsigned long uoff_t;
#define OFF_FMT "l"
#else
typedef unsigned long long uoff_t;
#define OFF_FMT "ll"
#endif
#else
typedef unsigned long uoff_t;
#define OFF_FMT "l"
#endif

#define OFF_T_MAX ((off_t) ~((off_t)1 << (sizeof(off_t) * 8 - 1)))

/* Useful macros */
#undef FALSE
#define FALSE ((int)0)
#undef TRUE
#define TRUE ((int)1)

#ifndef MIN
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#endif

#ifndef MAX
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#endif

/* String macros */
#define LONE_DASH(s) ((s)[0] == '-' && !(s)[1])
#define NOT_LONE_DASH(s) ((s)[0] != '-' || (s)[1])
#define LONE_CHAR(s, c) ((s)[0] == (c) && !(s)[1])
#define NOT_LONE_CHAR(s, c) ((s)[0] != (c) || (s)[1])

/* Exit codes */
#ifndef EXIT_SUCCESS
#define EXIT_SUCCESS 0
#endif
#ifndef EXIT_FAILURE
#define EXIT_FAILURE 1
#endif

/* Error message constants */
#define bb_msg_memory_exhausted "out of memory"
#define bb_msg_standard_input "standard input"
#define bb_msg_standard_output "standard output"
#define bb_msg_read_error "read error"
#define bb_msg_write_error "write error"

/* Logging mode */
enum {
  LOGMODE_NONE = 0,
  LOGMODE_STDIO = (1 << 0),
  LOGMODE_SYSLOG = 0,
  LOGMODE_BOTH = LOGMODE_STDIO,
};

/* visible() flags */
enum {
  VISIBLE_ENDLINE = 1 << 0,
  VISIBLE_SHOW_TABS = 1 << 1,
};

/* Printable flags */
enum { PRINTABLE_META = 0x100 };

/* Global variables */
extern const char *applet_name;
extern smallint logmode;
extern const char *msg_eol;
extern uint8_t xfunc_error_retval;
extern void (*die_func)(void);
extern const char *const bb_argv_dash[];
extern uint32_t option_mask32;

/* Common buffer */
#define COMMON_BUFSIZE 1024
extern char bb_common_bufsiz1[COMMON_BUFSIZE];
#define setup_common_bufsiz() ((void)0)

/* Compile-time assertion */
#define BUILD_BUG_ON(condition) ((void)sizeof(char[1 - 2 * !!(condition)]))

/* Structure for numbered lines (cat -n/-b) */
struct number_state {
  unsigned width;
  unsigned start;
  unsigned inc;
  const char *sep;
  const char *empty_str;
  smallint all;
  smallint nonempty;
};

/* Function prototypes */

/* Memory allocation */
void *FAST_FUNC xmalloc(size_t size);
void *FAST_FUNC xzalloc(size_t size);
void *FAST_FUNC xrealloc(void *ptr, size_t size);
char *FAST_FUNC xstrdup(const char *s);
void *FAST_FUNC mmap_anon(size_t size);
void FAST_FUNC bb_die_memory_exhausted(void);

/* I/O functions */
ssize_t FAST_FUNC safe_read(int fd, void *buf, size_t count);
ssize_t FAST_FUNC safe_write(int fd, const void *buf, size_t count);
ssize_t FAST_FUNC full_read(int fd, void *buf, size_t len);
ssize_t FAST_FUNC full_write(int fd, const void *buf, size_t len);
off_t FAST_FUNC bb_copyfd_eof(int fd1, int fd2);

/* File opening */
FILE *FAST_FUNC fopen_or_warn(const char *path, const char *mode);
FILE *FAST_FUNC fopen_or_warn_stdin(const char *filename);
int FAST_FUNC open_or_warn(const char *pathname, int flags);
int FAST_FUNC open_or_warn_stdin(const char *filename);

/* Error handling */
void FAST_FUNC bb_verror_msg(const char *s, va_list p, const char *strerr);
void FAST_FUNC bb_error_msg(const char *s, ...)
    __attribute__((format(printf, 1, 2)));
void FAST_FUNC bb_simple_error_msg(const char *s);
void FAST_FUNC bb_error_msg_and_die(const char *s, ...)
    __attribute__((noreturn, format(printf, 1, 2)));
void FAST_FUNC bb_simple_error_msg_and_die(const char *s) NORETURN;
void FAST_FUNC bb_perror_msg(const char *s, ...)
    __attribute__((format(printf, 1, 2)));
void FAST_FUNC bb_simple_perror_msg(const char *s);
void FAST_FUNC bb_perror_msg_and_die(const char *s, ...)
    __attribute__((noreturn, format(printf, 1, 2)));
void FAST_FUNC bb_simple_perror_msg_and_die(const char *s) NORETURN;
void FAST_FUNC xfunc_die(void) NORETURN;

/* Option parsing */
uint32_t FAST_FUNC getopt32(char **argv, const char *applet_opts, ...);

/* Output functions */
int FAST_FUNC fputs_stdout(const char *s);
void FAST_FUNC fflush_stdout_and_exit(int retval) NORETURN;
void fflush_all(void);

/* cat specific */
int FAST_FUNC bb_cat(char **argv);
void FAST_FUNC visible(unsigned ch, char *buf, int flags);
int FAST_FUNC print_numbered_lines(struct number_state *ns,
                                   const char *filename);
char *FAST_FUNC xmalloc_fgetline(FILE *file);

#endif /* LIBBB_H */
