/* Area:        ffi_call
   Purpose:     Check that a register-returned struct { double; double; }
		result is discarded when rvalue is NULL.
   Limitations: none.  */

/* { dg-do run } */
#include "ffitest.h"

typedef struct { double a; double b; } dd;

static int called;

static dd
f0 (void)
{
  dd r = { 1.0, -2.0 };
  called++;
  return r;
}

static dd
f9 (int i1, int i2, int i3, int i4, int i5, int i6, int i7, int i8, int i9)
{
  dd r = { 3.0, -4.0 };
  called += i1 + i2 + i3 + i4 + i5 + i6 + i7 + i8 + i9;
  return r;
}

int
main (void)
{
  ffi_cif cif;
  ffi_type dd_type;
  ffi_type *dd_elements[3] = { &ffi_type_double, &ffi_type_double, NULL };
  ffi_type *args[9];
  void *values[9];
  int ints[9];
  dd result;
  int i;

  dd_type.size = 0;
  dd_type.alignment = 0;
  dd_type.type = FFI_TYPE_STRUCT;
  dd_type.elements = dd_elements;

  for (i = 0; i < 9; i++)
    {
      args[i] = &ffi_type_sint;
      ints[i] = 1;
      values[i] = &ints[i];
    }

  CHECK (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, 0, &dd_type, NULL) == FFI_OK);
  ffi_call (&cif, FFI_FN (f0), NULL, NULL);
  CHECK (called == 1);
  ffi_call (&cif, FFI_FN (f0), &result, NULL);
  CHECK (called == 2);
  CHECK (result.a == 1.0 && result.b == -2.0);

  CHECK (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, 9, &dd_type, args) == FFI_OK);
  ffi_call (&cif, FFI_FN (f9), NULL, values);
  CHECK (called == 11);
  ffi_call (&cif, FFI_FN (f9), &result, values);
  CHECK (called == 20);
  CHECK (result.a == 3.0 && result.b == -4.0);

  exit (0);
}
