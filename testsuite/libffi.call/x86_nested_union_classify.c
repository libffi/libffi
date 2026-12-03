/* Area:	ffi_prep_cif, ffi_call
   Purpose:	Check that ffi_prep_cif returns in bounded time for a
		deeply nested union that lists each member type twice.
   Limitations:	x86-64 System V only.
   PR:		none.

   union U0 { char a; }; union Uk { union U(k-1) a, b; }; described the
   way CPython's ctypes describes unions: a one-byte FFI_TYPE_STRUCT
   listing both members.  The x86-64 classification walked the expanded
   tree, 2^k elements for k+1 types, on every ffi_prep_cif and ffi_call,
   so at depth 64 ffi_prep_cif did not return.  */

/* { dg-do run } */
#include "ffitest.h"

#if defined(__x86_64__) && !defined(_WIN32) && !defined(__CYGWIN__)

#define DEPTH 64

typedef struct
{
  char c;
} one_byte;

static int
take (one_byte u, int i)
{
  return u.c + i;
}

int
main (void)
{
  static ffi_type u[DEPTH + 1];
  static ffi_type *elems[DEPTH + 1][3];
  ffi_type *args[2];
  void *values[2];
  ffi_cif cif;
  ffi_status status;
  one_byte val;
  int i = 2;
  ffi_arg res;
  int k;

  elems[0][0] = &ffi_type_schar;
  elems[0][1] = NULL;
  for (k = 0; k <= DEPTH; k++)
    {
      if (k > 0)
	{
	  elems[k][0] = &u[k - 1];
	  elems[k][1] = &u[k - 1];
	  elems[k][2] = NULL;
	}
      u[k].size = 1;
      u[k].alignment = 1;
      u[k].type = FFI_TYPE_STRUCT;
      u[k].elements = elems[k];
    }

  /* Shallow nesting is an ordinary type and must keep working.  */
  args[0] = &u[4];
  args[1] = &ffi_type_sint;
  CHECK (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, 2, &ffi_type_sint, args)
	 == FFI_OK);
  val.c = 40;
  values[0] = &val;
  values[1] = &i;
  ffi_call (&cif, FFI_FN (take), &res, values);
  CHECK ((int) res == 42);

  /* The deep one may be accepted or refused, but must not hang.  */
  args[0] = &u[DEPTH];
  status = ffi_prep_cif (&cif, FFI_DEFAULT_ABI, 2, &ffi_type_sint, args);
  CHECK (status == FFI_OK || status == FFI_BAD_TYPEDEF);
  if (status == FFI_OK)
    {
      ffi_call (&cif, FFI_FN (take), &res, values);
      CHECK ((int) res == 42);
    }

  /* Likewise as a return type.  */
  status = ffi_prep_cif (&cif, FFI_DEFAULT_ABI, 0, &u[DEPTH], NULL);
  CHECK (status == FFI_OK || status == FFI_BAD_TYPEDEF);

  /* The Windows ABI backend has no vector support and checks every type
     with the generic ffi_type_contains_vector, as ffi_prep_cif does on
     ports without vector types.  That walk must not hang either, and a
     type without a vector must still be accepted.  */
  args[0] = &u[DEPTH];
  CHECK (ffi_prep_cif (&cif, FFI_GNUW64, 2, &ffi_type_sint, args) == FFI_OK);
  CHECK (ffi_prep_cif (&cif, FFI_GNUW64, 0, &u[DEPTH], NULL) == FFI_OK);

  exit (0);
}

#else
int main (void) { return 0; }
#endif
