/* Area: ffi_closure_alloc, static trampolines
   Purpose: A process that has no free file descriptor when it allocates
	    its first closure must not be left without static trampolines
	    (and with writable and executable closures) for the rest of
	    its life.
   PR: none  */

/* { dg-do run } */

#include "ffitest.h"

#if defined(__linux__) && defined(FFI_EXEC_STATIC_TRAMP)

#include <stdint.h>
#include <string.h>
#include <sys/resource.h>
#include <unistd.h>

#define MAXFD 64

static void
handler (ffi_cif *cif __UNUSED__, void *resp, void **args __UNUSED__,
	 void *userdata __UNUSED__)
{
  *(ffi_arg *) resp = 42;
}

/* Return the permissions of the mapping that holds ADDR.  */
static void
perms_of (void *addr, char perms[5])
{
  unsigned long start, end, a = (unsigned long) (uintptr_t) addr;
  char line[4096];
  FILE *fp = fopen ("/proc/self/maps", "r");

  CHECK (fp != NULL);
  strcpy (perms, "????");
  while (fgets (line, sizeof (line), fp) != NULL)
    if (sscanf (line, "%lx-%lx %4s", &start, &end, perms) == 3
	&& a >= start && a < end)
      break;
  fclose (fp);
}

int
main (void)
{
  struct rlimit rl;
  ffi_closure *closure;
  void *code = NULL;
  ffi_cif cif;
  int fds[MAXFD], nfds = 0, i;
  char perms[5];

  CHECK (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, 0, &ffi_type_sint, NULL)
	 == FFI_OK);

  /* Use up every descriptor the process may have.  */
  CHECK (getrlimit (RLIMIT_NOFILE, &rl) == 0);
  rl.rlim_cur = MAXFD;
  CHECK (setrlimit (RLIMIT_NOFILE, &rl) == 0);
  while (nfds < MAXFD && (fds[nfds] = dup (0)) != -1)
    nfds++;

  /* Whether this fails or not, it must not decide anything for good.  */
  closure = ffi_closure_alloc (sizeof (ffi_closure), &code);
  if (closure != NULL)
    ffi_closure_free (closure);

  for (i = 0; i < nfds; i++)
    close (fds[i]);

  code = NULL;
  closure = ffi_closure_alloc (sizeof (ffi_closure), &code);
  CHECK (closure != NULL);
  CHECK (ffi_prep_closure_loc (closure, &cif, handler, NULL, code) == FFI_OK);
  CHECK (((int (*)(void)) code) () == 42);

  /* The code the closure runs must not be writable.  Under the 64-bit
     PowerPC ELFv1 ABI CODE is a function descriptor inside the closure,
     which is data and stays writable; there is no closure code.  */
  perms_of (code, perms);
#if !(defined (__powerpc64__) && (!defined (_CALL_ELF) || _CALL_ELF != 2))
  CHECK (perms[1] != 'w');
#endif

  ffi_closure_free (closure);
  printf ("fd shortage ok\n");
  exit (0);
}

#else

int
main (void)
{
  printf ("fd shortage ok\n");
  exit (0);
}

#endif

/* { dg-output "fd shortage ok" } */
