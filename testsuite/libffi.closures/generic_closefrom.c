/* Area: ffi_closure_alloc, static trampolines
   Purpose: Closures keep working, and nothing but libffi's code runs, after
	    the host closes every descriptor above stderr behind libffi's
	    back and a data file takes over the descriptor number libffi
	    kept for its trampoline code table.
	    Before the fix the next trampoline table was mapped from the
	    data file and calling a closure executed its contents.
   PR: none  */

/* { dg-do run } */

#include "ffitest.h"

#if defined(__linux__)

#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>

/* More closures than one trampoline table holds on any port.  */
#define N 2048

static void
handler (ffi_cif *cif __UNUSED__, void *resp, void **args __UNUSED__,
	 void *userdata)
{
  *(ffi_arg *) resp = (ffi_arg) (uintptr_t) userdata;
}

static ffi_closure *closures[N];
static void *codes[N];

int
main (void)
{
  char name[] = "/tmp/libffi-closefrom-XXXXXX";
  ffi_cif cif;
  int fd, i;

  CHECK (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, 0, &ffi_type_sint, NULL)
	 == FFI_OK);

  closures[0] = ffi_closure_alloc (sizeof (ffi_closure), &codes[0]);
  CHECK (closures[0] != NULL);
  CHECK (ffi_prep_closure_loc (closures[0], &cif, handler,
			       (void *) (uintptr_t) 0, codes[0]) == FFI_OK);
  CHECK (((int (*)(void)) codes[0]) () == 0);

  /* Become a "daemon": close every descriptor we did not open.  */
  for (fd = 3; fd < 1024; fd++)
    close (fd);

  /* A file of zeros, opened read-only, lands on the lowest free number:
     the one libffi used.  */
  fd = mkstemp (name);
  CHECK (fd != -1);
  CHECK (ftruncate (fd, 64 << 20) == 0);
  close (fd);
  fd = open (name, O_RDONLY);
  CHECK (fd != -1);
  unlink (name);

  for (i = 1; i < N; i++)
    {
      closures[i] = ffi_closure_alloc (sizeof (ffi_closure), &codes[i]);
      CHECK (closures[i] != NULL);
      CHECK (ffi_prep_closure_loc (closures[i], &cif, handler,
				   (void *) (uintptr_t) i, codes[i]) == FFI_OK);
    }

  for (i = 0; i < N; i++)
    CHECK (((int (*)(void)) codes[i]) () == i);

  for (i = 0; i < N; i++)
    ffi_closure_free (closures[i]);
  close (fd);

  printf ("closefrom ok\n");
  exit (0);
}

#else

int
main (void)
{
  printf ("closefrom ok\n");
  exit (0);
}

#endif

/* { dg-output "closefrom ok" } */
