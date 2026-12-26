/* Area: closure allocation (dual-mapped temporary file), fork
   Purpose: When closures come from a temporary file mapped twice (writable
	    and executable memory refused, no static trampolines), a forked
	    child used to share the writable view of the parent's closures
	    and could rewrite them.  Check that after
	    fork () neither process sees the other's closure writes and that
	    the child's inherited and new closures work.
   PR: none  */

/* { dg-do run { target *-*-linux* *-*-openbsd* } } */
/* { dg-options "-Wl,--export-dynamic" { target *-*-linux* } } */

#define _GNU_SOURCE 1
#include "ffitest.h"

#if (defined(__GLIBC__) && defined(__LP64__)) \
    || defined(__OpenBSD__)

#include <stdint.h>
#include <sys/wait.h>
#include <unistd.h>

#if defined(__GLIBC__) && defined(__LP64__)
#include <dlfcn.h>
#include <errno.h>
#include <sys/mman.h>

/* The mmap wrapper below must have the same off_t as the mmap it calls
   through dlsym; see generic_dualmap_growth.c.  */
typedef void *(*mmap_fn) (void *, size_t, int, int, int, off_t);
static mmap_fn real_mmap;

/* Model a W^X policy: refuse writable and executable mappings.  */
void *
mmap (void *addr, size_t length, int prot, int flags, int fd, off_t offset)
{
  if ((prot & (PROT_WRITE | PROT_EXEC)) == (PROT_WRITE | PROT_EXEC))
    {
      errno = EPERM;
      return MAP_FAILED;
    }
  if (real_mmap == NULL)
    real_mmap = (mmap_fn) dlsym (RTLD_NEXT, "mmap");
  return real_mmap (addr, length, prot, flags, fd, offset);
}
#endif

static void
handler (ffi_cif *cif __UNUSED__, void *resp, void **args __UNUSED__,
	 void *userdata)
{
  *(ffi_arg *) resp = (ffi_arg) (uintptr_t) userdata;
}

int
main (void)
{
  ffi_closure *closure, *other;
  void *code, *other_code;
  ffi_cif cif;
  int status;
  pid_t pid;

  CHECK (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, 0, &ffi_type_sint, NULL)
	 == FFI_OK);

  closure = ffi_closure_alloc (sizeof (ffi_closure), &code);
  CHECK (closure != NULL);
  CHECK (ffi_prep_closure_loc (closure, &cif, handler, (void *) 42, code)
	 == FFI_OK);
  CHECK (((int (*)(void)) code) () == 42);

  pid = fork ();
  CHECK (pid != -1);
  if (pid == 0)
    {
      /* The child changes its copy of the closure and makes a new one.  */
      CHECK (((int (*)(void)) code) () == 42);
      CHECK (ffi_prep_closure_loc (closure, &cif, handler, (void *) 1337,
				   code) == FFI_OK);
      CHECK (((int (*)(void)) code) () == 1337);
      other = ffi_closure_alloc (sizeof (ffi_closure), &other_code);
      CHECK (other != NULL);
      CHECK (ffi_prep_closure_loc (other, &cif, handler, (void *) 666,
				   other_code) == FFI_OK);
      CHECK (((int (*)(void)) other_code) () == 666);
      _exit (0);
    }

  CHECK (waitpid (pid, &status, 0) == pid);
  CHECK (WIFEXITED (status) && WEXITSTATUS (status) == 0);

  /* The parent's closure is untouched, and a new one does not collide
     with the child's.  */
  CHECK (((int (*)(void)) code) () == 42);
  other = ffi_closure_alloc (sizeof (ffi_closure), &other_code);
  CHECK (other != NULL);
  CHECK (ffi_prep_closure_loc (other, &cif, handler, (void *) 7, other_code)
	 == FFI_OK);
  CHECK (((int (*)(void)) other_code) () == 7);
  CHECK (((int (*)(void)) code) () == 42);

  ffi_closure_free (other);
  ffi_closure_free (closure);
  printf ("dual map fork ok\n");
  exit (0);
}

#else

int
main (void)
{
  printf ("dual map fork ok\n");
  exit (0);
}

#endif

/* { dg-output "dual map fork ok" } */
