/* Area: ffi_closure_alloc, ffi_prep_closure_loc, ffi_closure_free
   Purpose: Allocating and preparing closures on one thread while another
	    frees closures in large batches.  The batch frees make dlmalloc
	    unmap empty segments, and the segment list (whose records live
	    in those segments) used to be walked without the allocator lock
	    by ffi_closure_alloc and ffi_tramp_is_present, which then read
	    unmapped memory.  A race: a pass does not
	    prove the absence of the bug, but a crash shows its presence.
   PR: none  */

/* { dg-do run { target *-*-linux* } } */
/* { dg-options "-pthread" { target *-*-linux* } } */
/* Emscripten's target is *-*-linux* too, but the test is a no-op there and
   -pthread makes emcc print messages while it builds its threaded system
   libraries, which counts as excess errors.  */
/* { dg-skip-if "threads test is for Linux proper" { wasm*-*-* } } */

#include "ffitest.h"

#if defined(__linux__)

#include <pthread.h>
#include <stdint.h>

#define BATCH 5000
#define ROUNDS 20

static ffi_cif cif;
static volatile int done;

static void
handler (ffi_cif *cif __UNUSED__, void *resp, void **args __UNUSED__,
	 void *userdata)
{
  *(ffi_arg *) resp = (ffi_arg) (uintptr_t) userdata;
}

static void *
batch_thread (void *arg __UNUSED__)
{
  static ffi_closure *closures[BATCH];
  void *code;
  int round, i;

  for (round = 0; round < ROUNDS; round++)
    {
      for (i = 0; i < BATCH; i++)
	{
	  closures[i] = ffi_closure_alloc (sizeof (ffi_closure), &code);
	  CHECK (closures[i] != NULL);
	  CHECK (ffi_prep_closure_loc (closures[i], &cif, handler,
				       (void *) (uintptr_t) i, code) == FFI_OK);
	}
      for (i = 0; i < BATCH; i++)
	ffi_closure_free (closures[i]);
    }
  done = 1;
  return NULL;
}

int
main (void)
{
  pthread_t thread;
  ffi_closure *closure;
  void *code;
  unsigned n = 0;

  CHECK (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, 0, &ffi_type_sint, NULL)
	 == FFI_OK);
  CHECK (pthread_create (&thread, NULL, batch_thread, NULL) == 0);

  while (!done)
    {
      closure = ffi_closure_alloc (sizeof (ffi_closure), &code);
      CHECK (closure != NULL);
      CHECK (ffi_prep_closure_loc (closure, &cif, handler,
				   (void *) (uintptr_t) (n & 0xffff), code)
	     == FFI_OK);
      CHECK (((int (*)(void)) code) () == (int) (n & 0xffff));
      ffi_closure_free (closure);
      n++;
    }

  CHECK (pthread_join (thread, NULL) == 0);
  printf ("threads ok\n");
  exit (0);
}

#else

int
main (void)
{
  printf ("threads ok\n");
  exit (0);
}

#endif

/* { dg-output "threads ok" } */
