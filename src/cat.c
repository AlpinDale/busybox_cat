/* vi: set sw=4 ts=4: */
/*
 * cat implementation for busybox
 *
 * Copyright (C) 2003  Manuel Novoa III  <mjn3@codepoet.org>
 *
 * Licensed under GPLv2, see file LICENSE in this source tree.
 */
/*
 * Standalone cat extracted from BusyBox
 * Supports: cat [-u] [-n] [-b] [-v] [-e] [-t] [-A] [FILE]...
 */

#include "libbb.h"

#if ENABLE_FEATURE_CATV
/*
 * cat -v implementation for busybox
 *
 * Copyright (C) 2006 Rob Landley <rob@landley.net>
 *
 * Licensed under GPLv2 or later, see file LICENSE in this source tree.
 */
#define CAT_OPT_e (1 << 0)
#define CAT_OPT_t (1 << 1)
#define CAT_OPT_v (1 << 2)
/* -A occupies bit (1<<3) */
#define CAT_OPT_n ((1 << 4) * ENABLE_FEATURE_CATN)
#define CAT_OPT_b ((1 << 5) * ENABLE_FEATURE_CATN)

static int catv(unsigned opts, char **argv) {
  int retval = EXIT_SUCCESS;
  int fd;
#if ENABLE_FEATURE_CATN
  bool eol_seen = (opts & (CAT_OPT_n | CAT_OPT_b));
  unsigned eol_char = (eol_seen ? '\n' : 0x100);
  unsigned skip_num_on = (opts & CAT_OPT_b) ? '\n' : 0x100;
  unsigned lineno = 0;
#endif

  BUILD_BUG_ON(CAT_OPT_e != VISIBLE_ENDLINE);
  BUILD_BUG_ON(CAT_OPT_t != VISIBLE_SHOW_TABS);

#define read_buf bb_common_bufsiz1
  setup_common_bufsiz();
  do {
    fd = open_or_warn_stdin(*argv);
    if (fd < 0) {
      retval = EXIT_FAILURE;
      continue;
    }
    for (;;) {
      int i, res;

      res = read(fd, read_buf, COMMON_BUFSIZE);
      if (res < 0)
        retval = EXIT_FAILURE;
      if (res <= 0)
        break;
      for (i = 0; i < res; i++) {
        unsigned char c = read_buf[i];
        char buf[sizeof("M-^c")];
#if ENABLE_FEATURE_CATN
        if (eol_seen && c != skip_num_on)
          printf("%6u  ", ++lineno);
        eol_seen = (c == eol_char);
#endif
        visible(c, buf, opts);
        fputs_stdout(buf);
      }
    }
    if (fd)
      close(fd);
  } while (*++argv);

  fflush_stdout_and_exit(retval);
}
#undef CAT_OPT_n
#undef CAT_OPT_b
#endif

int cat_main(int argc, char **argv);
int cat_main(int argc UNUSED_PARAM, char **argv) {
#if ENABLE_FEATURE_CATV || ENABLE_FEATURE_CATN
  unsigned opts;

  opts =
#endif
      getopt32(argv,
#if ENABLE_FEATURE_CATV
               "^"
#endif
  /* -u is ignored ("unbuffered") */
#if ENABLE_FEATURE_CATV
               "etvA"
#endif
#if ENABLE_FEATURE_CATN
               "nb"
#endif
               "u"
#if ENABLE_FEATURE_CATV
               "\0"
               "Aetv" /* -A == -vet */
#endif
      );
  argv += optind;

  /* Read from stdin if there's nothing else to do. */
  if (!argv[0])
    *--argv = (char *)"-";

#if ENABLE_FEATURE_CATV
  if (opts & 7)
    return catv(opts, argv);
  opts >>= 4;
#endif

#if ENABLE_FEATURE_CATN
#define CAT_OPT_n (1 << 0)
#define CAT_OPT_b (1 << 1)
  if (opts & (CAT_OPT_n | CAT_OPT_b)) { /* -n or -b */
    struct number_state ns;
    int exitcode;

    ns.width = 6;
    ns.start = 1;
    ns.inc = 1;
    ns.sep = "\t";
    ns.empty_str = NULL;
    ns.all = !(opts & CAT_OPT_b);     /* -n without -b */
    ns.nonempty = (opts & CAT_OPT_b); /* -b (with or without -n) */
    exitcode = EXIT_SUCCESS;
    do {
      exitcode |= print_numbered_lines(&ns, *argv);
    } while (*++argv);
    fflush_stdout_and_exit(exitcode);
  }
  /*opts >>= 2;*/
#endif

  return bb_cat(argv);
}

/*
 * Main entry point
 */
int main(int argc, char **argv) { return cat_main(argc, argv); }
