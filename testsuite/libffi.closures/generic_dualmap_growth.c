/* Area: closure allocation (dual-mapped temporary file)
   Purpose: When writable and executable memory is refused and static
	    trampolines are not in use, closures come from a temporary file
	    mapped twice.  Released segments used to leave holes in that
	    file that were never reused, so creating and freeing closures
	    in bursts grew it without bound, and on 32-bit hosts the file
	    offset eventually wrapped onto live closures.  Check that the file stops growing.
   PR: none  */

/* { dg-do run { target *-*-linux* } } */
/* { dg-options "-Wl,--export-dynamic" { target *-*-linux* } } */

#define _GNU_SOURCE 1
#include "ffitest.h"

/* The mmap wrapper below must have the same off_t as the mmap it calls
   through dlsym.  On 32-bit targets whose toolchain selects 64-bit file
   offsets by default that is not the case (this file's mmap is then
   really mmap64, while dlsym returns the 32-bit one), so only run the
   test where off_t cannot differ.  */
#if defined(__GLIBC__) && defined(__LP64__)

#include <dlfcn.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#define BATCH 5000
#define ROUNDS 20

typedef void *(*mmap_fn) (void *, size_t, int, int, int, off_t);
static mmap_fn real_mmap;

/* With _FILE_OFFSET_BITS=64 on a 32-bit target (the default for Debian
   and Ubuntu's 32-bit toolchains since the 64-bit time_t transition),
   <sys/mman.h> renames the definition below to mmap64, which is also what
   libffi calls.  Forward to the real function with the same off_t, or the
   64-bit offset lands in the wrong argument slot and every mapping of the
   closure file starts at offset 0.  */
#if defined(_FILE_OFFSET_BITS) && _FILE_OFFSET_BITS == 64
#define REAL_MMAP_NAME "mmap64"
#else
#define REAL_MMAP_NAME "mmap"
#endif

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
    real_mmap = (mmap_fn) dlsym (RTLD_NEXT, REAL_MMAP_NAME);
  return real_mmap (addr, length, prot, flags, fd, offset);
}

/* Size of libffi's closure file, or 0 if it does not use one.  */
static off_t
closure_file_size (void)
{
  char path[64], target[256];
  struct stat st;
  off_t size = 0;
  ssize_t n;
  int fd;

  for (fd = 3; fd < 1024; fd++)
    {
      snprintf (path, sizeof (path), "/proc/self/fd/%d", fd);
      n = readlink (path, target, sizeof (target) - 1);
      if (n <= 0)
	continue;
      target[n] = '\0';
      if ((strstr (target, "memfd:libffi") != NULL
	   || strstr (target, "/ffi") != NULL)
	  && fstat (fd, &st) == 0 && st.st_size > size)
	size = st.st_size;
    }
  return size;
}

static void
handler (ffi_cif *cif __UNUSED__, void *resp, void **args __UNUSED__,
	 void *userdata)
{
  *(ffi_arg *) resp = (ffi_arg) (uintptr_t) userdata;
}

static ffi_closure *closures[BATCH];
static void *codes[BATCH];

int
main (void)
{
  ffi_cif cif;
  off_t first = 0;
  int round, i;

  CHECK (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, 0, &ffi_type_sint, NULL)
	 == FFI_OK);

  for (round = 0; round < ROUNDS; round++)
    {
      for (i = 0; i < BATCH; i++)
	{
	  closures[i] = ffi_closure_alloc (sizeof (ffi_closure), &codes[i]);
	  CHECK (closures[i] != NULL);
	  CHECK (ffi_prep_closure_loc (closures[i], &cif, handler,
				       (void *) (uintptr_t) i, codes[i])
		 == FFI_OK);
	}
      for (i = 0; i < BATCH; i += 97)
	CHECK (((int (*)(void)) codes[i]) () == i);
      for (i = 0; i < BATCH; i++)
	ffi_closure_free (closures[i]);
      if (round == 0)
	first = closure_file_size ();
    }

  /* The file may only hold the peak closure footprint.  */
  CHECK (closure_file_size () <= first);

  printf ("dual map growth ok\n");
  exit (0);
}

#else

int
main (void)
{
  printf ("dual map growth ok\n");
  exit (0);
}

#endif

/* { dg-output "dual map growth ok" } */
