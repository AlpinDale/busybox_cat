/* vi: set sw=4 ts=4: */
/*
 * Standalone libbb implementation for busybox cat
 * Extracted from BusyBox and simplified for standalone use.
 *
 * Copyright (C) 1999-2004 by Erik Andersen <andersen@codepoet.org>
 * Copyright (C) 2006 Rob Landley
 * Copyright (C) 2006 Denys Vlasenko
 *
 * Licensed under GPLv2, see file LICENSE in this source tree.
 */
#include "libbb.h"

/* Global variables */
const char *applet_name = "cat";
smallint logmode = LOGMODE_STDIO;
const char *msg_eol = "\n";
uint8_t xfunc_error_retval = EXIT_FAILURE;
void (*die_func)(void) = NULL;
const char *const bb_argv_dash[] = {"-", NULL};
uint32_t option_mask32 = 0;

/* Common buffer */
char bb_common_bufsiz1[COMMON_BUFSIZE]
    __attribute__((aligned(sizeof(long long))));

/*
 * Memory allocation functions
 */
void FAST_FUNC bb_die_memory_exhausted(void) {
  bb_simple_error_msg_and_die(bb_msg_memory_exhausted);
}

void *FAST_FUNC xmalloc(size_t size) {
  void *ptr = malloc(size);
  if (ptr == NULL && size != 0)
    bb_die_memory_exhausted();
  return ptr;
}

void *FAST_FUNC xzalloc(size_t size) {
  void *ptr = xmalloc(size);
  memset(ptr, 0, size);
  return ptr;
}

void *FAST_FUNC xrealloc(void *ptr, size_t size) {
  ptr = realloc(ptr, size);
  if (ptr == NULL && size != 0)
    bb_die_memory_exhausted();
  return ptr;
}

char *FAST_FUNC xstrdup(const char *s) {
  char *t;
  if (s == NULL)
    return NULL;
  t = strdup(s);
  if (t == NULL)
    bb_die_memory_exhausted();
  return t;
}

void *FAST_FUNC mmap_anon(size_t size) {
  return mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS,
              -1, 0);
}

/*
 * I/O functions
 */
ssize_t FAST_FUNC safe_read(int fd, void *buf, size_t count) {
  ssize_t n;
  for (;;) {
    n = read(fd, buf, count);
    if (n >= 0 || errno != EINTR)
      break;
    errno = 0;
  }
  return n;
}

ssize_t FAST_FUNC safe_write(int fd, const void *buf, size_t count) {
  ssize_t n;
  for (;;) {
    n = write(fd, buf, count);
    if (n >= 0 || errno != EINTR)
      break;
    errno = 0;
  }
  return n;
}

ssize_t FAST_FUNC full_read(int fd, void *buf, size_t len) {
  ssize_t cc;
  ssize_t total = 0;

  while (len) {
    cc = safe_read(fd, buf, len);
    if (cc < 0) {
      if (total)
        return total;
      return cc;
    }
    if (cc == 0)
      break;
    buf = ((char *)buf) + cc;
    total += cc;
    len -= cc;
  }
  return total;
}

ssize_t FAST_FUNC full_write(int fd, const void *buf, size_t len) {
  ssize_t cc;
  ssize_t total = 0;

  while (len) {
    cc = safe_write(fd, buf, len);
    if (cc < 0) {
      if (total)
        return total;
      return cc;
    }
    total += cc;
    buf = ((const char *)buf) + cc;
    len -= cc;
  }
  return total;
}

/*
 * Copy file descriptor until EOF
 */
#define SENDFILE_BIGBUF (16 * 1024 * 1024)

static off_t bb_full_fd_action(int src_fd, int dst_fd, off_t size) {
  int status = -1;
  off_t total = 0;
  bool continue_on_write_error = 0;
#if CONFIG_FEATURE_COPYBUF_KB > 4
  char *buffer = buffer;
  int buffer_size = 0;
#else
  char buffer[CONFIG_FEATURE_COPYBUF_KB * 1024];
  enum { buffer_size = sizeof(buffer) };
#endif

  if (size < 0) {
    size = -size;
    continue_on_write_error = 1;
  }

  if (src_fd < 0)
    goto out;

  if (!size) {
    size = SENDFILE_BIGBUF;
    status = 1; /* copy until eof */
  }

  while (1) {
    ssize_t rd;

#if CONFIG_FEATURE_COPYBUF_KB > 4
    if (buffer_size == 0) {
      if (size > 0 && size <= 4 * 1024)
        goto use_small_buf;
      buffer = mmap_anon(CONFIG_FEATURE_COPYBUF_KB * 1024);
      buffer_size = CONFIG_FEATURE_COPYBUF_KB * 1024;
      if (buffer == MAP_FAILED) {
      use_small_buf:
        buffer = alloca(4 * 1024);
        buffer_size = 4 * 1024;
      }
    }
#endif
    rd = safe_read(src_fd, buffer, size > buffer_size ? buffer_size : size);
    if (rd < 0) {
      bb_simple_perror_msg(bb_msg_read_error);
      break;
    }
    if (!rd) {
      status = 0;
      break;
    }
    if (dst_fd >= 0) {
      ssize_t wr = full_write(dst_fd, buffer, rd);
      if (wr < rd) {
        if (!continue_on_write_error) {
          bb_simple_perror_msg(bb_msg_write_error);
          break;
        }
        dst_fd = -1;
      }
    }
    total += rd;
    if (status < 0) {
      size -= rd;
      if (!size) {
        status = 0;
        break;
      }
    }
  }
out:

#if CONFIG_FEATURE_COPYBUF_KB > 4
  if (buffer_size > 4 * 1024)
    munmap(buffer, buffer_size);
#endif
  return status ? -1 : total;
}

off_t FAST_FUNC bb_copyfd_eof(int fd1, int fd2) {
  return bb_full_fd_action(fd1, fd2, 0);
}

/*
 * File opening functions
 */
int FAST_FUNC open_or_warn(const char *pathname, int flags) {
  int ret = open(pathname, flags);
  if (ret < 0) {
    bb_simple_perror_msg(pathname);
  }
  return ret;
}

FILE *FAST_FUNC fopen_or_warn(const char *path, const char *mode) {
  FILE *fp = fopen(path, mode);
  if (!fp) {
    bb_simple_perror_msg(path);
  }
  return fp;
}

FILE *FAST_FUNC fopen_or_warn_stdin(const char *filename) {
  FILE *fp = stdin;

  if (filename != bb_msg_standard_input && NOT_LONE_DASH(filename)) {
    fp = fopen_or_warn(filename, "r");
  }
  return fp;
}

int FAST_FUNC open_or_warn_stdin(const char *filename) {
  int fd = STDIN_FILENO;

  if (filename != bb_msg_standard_input && NOT_LONE_DASH(filename)) {
    fd = open_or_warn(filename, O_RDONLY);
  }

  return fd;
}

/*
 * Error handling functions
 */
void FAST_FUNC bb_verror_msg(const char *s, va_list p, const char *strerr) {
  if (!logmode)
    return;

  fflush_all();
  fprintf(stderr, "%s: ", applet_name);
  if (s && s[0]) {
    vfprintf(stderr, s, p);
    if (strerr)
      fprintf(stderr, ": %s", strerr);
  } else if (strerr) {
    fprintf(stderr, "%s", strerr);
  }
  fprintf(stderr, "%s", msg_eol);
}

void FAST_FUNC bb_error_msg(const char *s, ...) {
  va_list p;
  va_start(p, s);
  bb_verror_msg(s, p, NULL);
  va_end(p);
}

void FAST_FUNC bb_simple_error_msg(const char *s) { bb_error_msg("%s", s); }

void FAST_FUNC bb_error_msg_and_die(const char *s, ...) {
  va_list p;
  va_start(p, s);
  bb_verror_msg(s, p, NULL);
  va_end(p);
  xfunc_die();
}

void FAST_FUNC bb_simple_error_msg_and_die(const char *s) {
  bb_error_msg_and_die("%s", s);
}

void FAST_FUNC bb_perror_msg(const char *s, ...) {
  va_list p;
  va_start(p, s);
  bb_verror_msg(s, p, errno ? strerror(errno) : NULL);
  va_end(p);
}

void FAST_FUNC bb_simple_perror_msg(const char *s) { bb_perror_msg("%s", s); }

void FAST_FUNC bb_perror_msg_and_die(const char *s, ...) {
  va_list p;
  va_start(p, s);
  bb_verror_msg(s, p, errno ? strerror(errno) : NULL);
  va_end(p);
  xfunc_die();
}

void FAST_FUNC bb_simple_perror_msg_and_die(const char *s) {
  bb_perror_msg_and_die("%s", s);
}

void FAST_FUNC xfunc_die(void) {
  if (die_func)
    die_func();
  exit(xfunc_error_retval);
}

/*
 * Output functions
 */
int FAST_FUNC fputs_stdout(const char *s) { return fputs(s, stdout); }

void fflush_all(void) { fflush(NULL); }

void FAST_FUNC fflush_stdout_and_exit(int retval) {
  if (fflush(stdout))
    bb_simple_perror_msg_and_die(bb_msg_standard_output);
  xfunc_error_retval = retval;
  xfunc_die();
}

/*
 * Option parsing - simplified version of getopt32
 */
uint32_t FAST_FUNC getopt32(char **argv, const char *applet_opts, ...) {
  uint32_t flags = 0;
  int c;
  const char *opts = applet_opts;
  char *complementary = NULL;

  /* Skip '^' prefix if present (used for complementary options) */
  if (*opts == '^')
    opts++;

  /* Find the complementary options string (after \0) */
  {
    const char *p = opts;
    while (*p)
      p++;
    if (p != opts && p[1])
      complementary = (char *)(p + 1);
  }

  /* Build a clean option string for getopt */
  char clean_opts[64];
  int i = 0;
  const char *p = opts;
  while (*p && i < 63) {
    clean_opts[i++] = *p++;
  }
  clean_opts[i] = '\0';

  /* Count argc */
  int argc = 0;
  while (argv[argc])
    argc++;

  /* Reset getopt */
  optind = 1;

  while ((c = getopt(argc, argv, clean_opts)) != -1) {
    if (c == '?') {
      /* Unknown option */
      continue;
    }
    /* Find position of option in opts */
    const char *pos = strchr(opts, c);
    if (pos) {
      int bit = 0;
      const char *q = opts;
      while (q < pos) {
        if (*q != ':' && *q != '+' && *q != '*')
          bit++;
        q++;
      }
      flags |= (1u << bit);
    }
  }

  /* Process complementary options (e.g., "Aetv" means -A implies -e, -t, -v) */
  if (complementary) {
    const char *cp = complementary;
    while (*cp) {
      char main_opt = *cp++;
      /* Find main option's bit position */
      const char *main_pos = strchr(opts, main_opt);
      if (!main_pos)
        continue;
      int main_bit = 0;
      const char *q = opts;
      while (q < main_pos) {
        if (*q != ':' && *q != '+' && *q != '*')
          main_bit++;
        q++;
      }
      /* If main option is set, set all following options */
      if (flags & (1u << main_bit)) {
        while (*cp && *cp != ':') {
          const char *sub_pos = strchr(opts, *cp);
          if (sub_pos) {
            int sub_bit = 0;
            q = opts;
            while (q < sub_pos) {
              if (*q != ':' && *q != '+' && *q != '*')
                sub_bit++;
              q++;
            }
            flags |= (1u << sub_bit);
          }
          cp++;
        }
      } else {
        /* Skip to next group */
        while (*cp && *cp != ':')
          cp++;
      }
      if (*cp == ':')
        cp++;
    }
  }

  option_mask32 = flags;
  return flags;
}

/*
 * visible - convert character to visible representation
 */
void FAST_FUNC visible(unsigned ch, char *buf, int flags) {
  if (ch == '\t' && !(flags & VISIBLE_SHOW_TABS)) {
    goto raw;
  }
  if (ch == '\n') {
    if (flags & VISIBLE_ENDLINE)
      *buf++ = '$';
  } else {
    if (ch >= 128) {
      ch -= 128;
      *buf++ = 'M';
      *buf++ = '-';
    }
    if (ch < 32 || ch == 127) {
      *buf++ = '^';
      ch ^= 0x40;
    }
  }
raw:
  *buf++ = ch;
  *buf = '\0';
}

/*
 * Get line from file, remove trailing \n
 */
static char *bb_get_chunk_from_file(FILE *file, size_t *end) {
  int ch;
  size_t idx = 0;
  char *linebuf = NULL;

  while ((ch = getc(file)) != EOF) {
    if (!(idx & 0xff)) {
      if (idx == ((size_t)-1) - 0xff)
        bb_die_memory_exhausted();
      linebuf = xrealloc(linebuf, idx + 0x100);
    }
    linebuf[idx++] = (char)ch;
    if (ch == '\0')
      break;
    if (end && ch == '\n')
      break;
  }
  if (end)
    *end = idx;
  if (linebuf) {
    linebuf = xrealloc(linebuf, idx + 1);
    linebuf[idx] = '\0';
  }
  return linebuf;
}

char *FAST_FUNC xmalloc_fgetline(FILE *file) {
  size_t i;
  char *c = bb_get_chunk_from_file(file, &i);

  if (i && c[--i] == '\n')
    c[i] = '\0';

  return c;
}

/*
 * print_numbered_lines - for cat -n/-b
 */
int FAST_FUNC print_numbered_lines(struct number_state *ns,
                                   const char *filename) {
  FILE *fp = fopen_or_warn_stdin(filename);
  unsigned N;
  char *line;

  if (!fp)
    return EXIT_FAILURE;

  N = ns->start;
  while ((line = xmalloc_fgetline(fp)) != NULL) {
    if (ns->all || (ns->nonempty && line[0])) {
      printf("%*u%s", ns->width, N, ns->sep);
      N += ns->inc;
    } else if (ns->empty_str)
      fputs_stdout(ns->empty_str);
    puts(line);
    free(line);
  }
  ns->start = N;

  fclose(fp);

  return EXIT_SUCCESS;
}

/*
 * bb_cat - core cat implementation
 */
int FAST_FUNC bb_cat(char **argv) {
  int fd;
  int retval = EXIT_SUCCESS;

  if (!*argv)
    argv = (char **)&bb_argv_dash;

  do {
    fd = open_or_warn_stdin(*argv);
    if (fd >= 0) {
      off_t r = bb_copyfd_eof(fd, STDOUT_FILENO);
      if (fd != STDIN_FILENO)
        close(fd);
      if (r >= 0)
        continue;
    }
    retval = EXIT_FAILURE;
  } while (*++argv);

  return retval;
}
