/* Area:	closure_call
   Purpose:	Check that a closure handler gets a 128-bit integer argument
		at an address aligned for its type.
   Limitations:	x86-64 System V with __int128.
   PR:		none.

   An __int128 that starts in %rsi or %rcx was handed to the handler as
   a pointer into the register save area, which is only 8-byte aligned
   there, so a handler reading it with an aligned 16-byte load crashed.  */

/* { dg-do run } */
#include "ffitest.h"

#if defined(__x86_64__) && !defined(_WIN32) && !defined(__CYGWIN__) \
    && defined(FFI_TARGET_HAS_INT128) && defined(__SIZEOF_INT128__)

typedef __int128_t i128;

static const i128 VAL =
  ((i128) 0x0102030405060708ull << 64) | 0x090a0b0c0d0e0f10ull;

static void
handler (ffi_cif *cif, void *ret, void **args, void *ud __UNUSED__)
{
  unsigned k = cif->nargs - 1;

  /* The pointer must satisfy the type's alignment.  */
  CHECK (((uintptr_t) args[k] & (cif->arg_types[k]->alignment - 1)) == 0);
  memcpy (ret, args[k], sizeof (i128));
}

typedef i128 (*fn0) (i128);
typedef i128 (*fn1) (long, i128);
typedef i128 (*fn2) (long, long, i128);
typedef i128 (*fn3) (long, long, long, i128);
typedef i128 (*fn4) (long, long, long, long, i128);
typedef i128 (*fn5) (long, long, long, long, long, i128);

int
main (void)
{
  ffi_type *args[6];
  unsigned nlong;

  CHECK (ffi_type_sint128.alignment == 16);

  for (nlong = 0; nlong <= 5; nlong++)
    {
      ffi_cif cif;
      ffi_closure *cl;
      void *code;
      i128 r = 0;
      unsigned k;

      for (k = 0; k < nlong; k++)
	args[k] = &ffi_type_slong;
      args[nlong] = &ffi_type_sint128;

      CHECK (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, nlong + 1,
			   &ffi_type_sint128, args) == FFI_OK);
      cl = ffi_closure_alloc (sizeof (ffi_closure), &code);
      CHECK (cl != NULL);
      CHECK (ffi_prep_closure_loc (cl, &cif, handler, NULL, code) == FFI_OK);

      switch (nlong)
	{
	case 0: r = ((fn0) code) (VAL); break;
	case 1: r = ((fn1) code) (1, VAL); break;
	case 2: r = ((fn2) code) (1, 2, VAL); break;
	case 3: r = ((fn3) code) (1, 2, 3, VAL); break;
	case 4: r = ((fn4) code) (1, 2, 3, 4, VAL); break;
	case 5: r = ((fn5) code) (1, 2, 3, 4, 5, VAL); break;
	}
      CHECK (r == VAL);
      ffi_closure_free (cl);
    }

  exit (0);
}

#else
int main (void) { return 0; }
#endif
