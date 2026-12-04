/* Area:		ffi_call
   Purpose:		Test a variadic call whose named argument and return
			value are homogeneous floating-point structs.  On
			Windows/ARM64 the named HFA still goes in FP registers
			and the HFA comes back in d0-d3, while the variadic
			doubles go in general registers.
   Limitations:	none.
   PR:			#1059.
   Originator:	none.  */

/* { dg-do run } */
/* SPARC64 classifies array members differently from nested structures,
   but libffi's documented array emulation has no distinct array tag.  */
/* { dg-skip-if "array members are not representable in the SPARC64 ABI" { sparc64-*-* } } */

#include "ffitest.h"
#include <stdarg.h>

typedef struct
{
  double v[4];
} hfa4;

static hfa4
test_fn (hfa4 value, int count, ...)
{
  va_list ap;
  double delta = 0;
  int i;

  va_start (ap, count);
  for (i = 0; i < count; i++)
    delta += va_arg (ap, double);
  va_end (ap);

  for (i = 0; i < 4; i++)
    value.v[i] += (i + 1) * delta;
  return value;
}

int
main (void)
{
  ffi_cif cif;
  ffi_type hfa4_type;
  ffi_type *hfa4_elements[5];
  ffi_type *arg_types[4];
  void *args[4];
  hfa4 in = { { 0.25, 1.25, 2.25, 3.25 } };
  hfa4 out;
  int count = 2;
  double first = 1.5, second = 2.25;

  hfa4_type.size = 0;
  hfa4_type.alignment = 0;
  hfa4_type.type = FFI_TYPE_STRUCT;
  hfa4_type.elements = hfa4_elements;
  hfa4_elements[0] = &ffi_type_double;
  hfa4_elements[1] = &ffi_type_double;
  hfa4_elements[2] = &ffi_type_double;
  hfa4_elements[3] = &ffi_type_double;
  hfa4_elements[4] = NULL;

  arg_types[0] = &hfa4_type;
  arg_types[1] = &ffi_type_sint;
  arg_types[2] = &ffi_type_double;
  arg_types[3] = &ffi_type_double;

  CHECK (ffi_prep_cif_var (&cif, FFI_DEFAULT_ABI, 2, 4, &hfa4_type,
			   arg_types) == FFI_OK);

  args[0] = &in;
  args[1] = &count;
  args[2] = &first;
  args[3] = &second;

  memset (&out, 0, sizeof (out));
  ffi_call (&cif, FFI_FN (test_fn), &out, args);

  printf ("%.2f %.2f %.2f %.2f\n", out.v[0], out.v[1], out.v[2], out.v[3]);
  /* { dg-output "4.00 8.75 13.50 18.25" } */
  CHECK (out.v[0] == 4.0);
  CHECK (out.v[1] == 8.75);
  CHECK (out.v[2] == 13.5);
  CHECK (out.v[3] == 18.25);

  /* The named argument must not have been clobbered.  */
  CHECK (in.v[0] == 0.25 && in.v[3] == 3.25);

  exit (0);
}
