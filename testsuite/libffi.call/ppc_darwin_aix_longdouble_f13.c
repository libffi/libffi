/* Area:	ffi_call
   Purpose:	Pass a long double whose first half lands in the last FP
		argument register, followed by a double.
   Limitations:	none.
   PR:		none.

   On 64-bit AIX with a 128-bit long double, ffi_prep_args stored such a
   value as one 16-byte unit at the slot of f13, overwriting the saved r28
   of ffi_call_AIX, never wrote its parameter words, and let the next FP
   argument overwrite its second half.  */

/* { dg-do run } */
/* { dg-options -mlong-double-128 { target ppc64_longdouble128 } } */
#include "ffitest.h"

static int ok;

static void
callee (double d0, double d1, double d2, double d3, double d4, double d5,
	double d6, double d7, double d8, double d9, double d10, double d11,
	long double ld, double after)
{
  double d[12];
  int i;

  d[0] = d0; d[1] = d1; d[2] = d2; d[3] = d3; d[4] = d4; d[5] = d5;
  d[6] = d6; d[7] = d7; d[8] = d8; d[9] = d9; d[10] = d10; d[11] = d11;
  ok = 1;
  for (i = 0; i < 12; i++)
    if (d[i] != i + 1.5)
      ok = 0;
  if (ld != (long double) 1 / 3 || after != 42.25)
    ok = 0;
}

int
main (void)
{
  ffi_cif cif;
  ffi_type *args[14];
  void *values[14];
  double d[12];
  long double ld = (long double) 1 / 3;
  double after = 42.25;
  int i;

  for (i = 0; i < 12; i++)
    {
      d[i] = i + 1.5;
      args[i] = &ffi_type_double;
      values[i] = &d[i];
    }
  args[12] = &ffi_type_longdouble;
  values[12] = &ld;
  args[13] = &ffi_type_double;
  values[13] = &after;

  CHECK (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, 14, &ffi_type_void, args)
	 == FFI_OK);
  ffi_call (&cif, FFI_FN (callee), NULL, values);
  CHECK (ok);

  exit (0);
}
