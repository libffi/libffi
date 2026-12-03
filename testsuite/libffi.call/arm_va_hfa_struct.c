/* Area:		ffi_call
   Purpose:		Test passing homogeneous floating-point structs in
			variable argument lists.  Windows/ARM64 passes these like
			any other composite in a variadic call, not as HFAs.
   Limitations:	none.
   PR:			none.
   Originator:	none.  */

/* { dg-do run } */

#include "ffitest.h"
#include <stdarg.h>

struct float2
{
  float a;
  float b;
};

struct float3
{
  float a;
  float b;
  float c;
};

struct double2
{
  double a;
  double b;
};

struct double4
{
  double a;
  double b;
  double c;
  double d;
};

static double
test_fn (int n, ...)
{
  va_list ap;
  struct float2 f2;
  struct float3 f3;
  struct double2 d2;
  struct double4 d4;
  long long ll;
  double total;

  (void) n;
  va_start (ap, n);
  f2 = va_arg (ap, struct float2);
  ll = va_arg (ap, long long);
  f3 = va_arg (ap, struct float3);
  d2 = va_arg (ap, struct double2);
  d4 = va_arg (ap, struct double4);
  va_end (ap);

  printf ("%.1f %.1f %lld %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f\n",
	  f2.a, f2.b, ll, f3.a, f3.b, f3.c, d2.a, d2.b, d4.a, d4.b, d4.c, d4.d);

  CHECK(f2.a == 1.0f);
  CHECK(f2.b == 2.0f);
  CHECK(ll == 1234567890123LL);
  CHECK(f3.a == 3.0f);
  CHECK(f3.b == 4.0f);
  CHECK(f3.c == 5.0f);
  CHECK(d2.a == 6.0);
  CHECK(d2.b == 7.0);
  CHECK(d4.a == 8.0);
  CHECK(d4.b == 9.0);
  CHECK(d4.c == 10.0);
  CHECK(d4.d == 11.0);

  total = f2.a + f2.b + (double) ll + f3.a + f3.b + f3.c + d2.a + d2.b
	  + d4.a + d4.b + d4.c + d4.d;
  return total;
}

int
main (void)
{
  ffi_cif cif;
  void* args[7];
  ffi_type* arg_types[7];

  ffi_type f2_type, f3_type, d2_type, d4_type;
  ffi_type *f2_elements[3];
  ffi_type *f3_elements[4];
  ffi_type *d2_elements[3];
  ffi_type *d4_elements[5];

  struct float2 f2;
  struct float3 f3;
  struct double2 d2;
  struct double4 d4;
  long long ll;
  int n;
  double res;

  f2_type.size = 0;
  f2_type.alignment = 0;
  f2_type.type = FFI_TYPE_STRUCT;
  f2_type.elements = f2_elements;
  f2_elements[0] = &ffi_type_float;
  f2_elements[1] = &ffi_type_float;
  f2_elements[2] = NULL;

  f3_type.size = 0;
  f3_type.alignment = 0;
  f3_type.type = FFI_TYPE_STRUCT;
  f3_type.elements = f3_elements;
  f3_elements[0] = &ffi_type_float;
  f3_elements[1] = &ffi_type_float;
  f3_elements[2] = &ffi_type_float;
  f3_elements[3] = NULL;

  d2_type.size = 0;
  d2_type.alignment = 0;
  d2_type.type = FFI_TYPE_STRUCT;
  d2_type.elements = d2_elements;
  d2_elements[0] = &ffi_type_double;
  d2_elements[1] = &ffi_type_double;
  d2_elements[2] = NULL;

  d4_type.size = 0;
  d4_type.alignment = 0;
  d4_type.type = FFI_TYPE_STRUCT;
  d4_type.elements = d4_elements;
  d4_elements[0] = &ffi_type_double;
  d4_elements[1] = &ffi_type_double;
  d4_elements[2] = &ffi_type_double;
  d4_elements[3] = &ffi_type_double;
  d4_elements[4] = NULL;

  arg_types[0] = &ffi_type_sint;
  arg_types[1] = &f2_type;
  arg_types[2] = &ffi_type_sint64;
  arg_types[3] = &f3_type;
  arg_types[4] = &d2_type;
  arg_types[5] = &d4_type;
  arg_types[6] = NULL;

  CHECK(ffi_prep_cif_var(&cif, FFI_DEFAULT_ABI, 1, 6, &ffi_type_double,
			 arg_types) == FFI_OK);

  f2.a = 1.0f;
  f2.b = 2.0f;
  ll = 1234567890123LL;
  f3.a = 3.0f;
  f3.b = 4.0f;
  f3.c = 5.0f;
  d2.a = 6.0;
  d2.b = 7.0;
  d4.a = 8.0;
  d4.b = 9.0;
  d4.c = 10.0;
  d4.d = 11.0;

  n = 5;

  args[0] = &n;
  args[1] = &f2;
  args[2] = &ll;
  args[3] = &f3;
  args[4] = &d2;
  args[5] = &d4;
  args[6] = NULL;

  ffi_call(&cif, FFI_FN(test_fn), &res, args);
  /* { dg-output "1.0 2.0 1234567890123 3.0 4.0 5.0 6.0 7.0 8.0 9.0 10.0 11.0" } */
  printf("res: %.1f\n", res);
  /* { dg-output "\nres: 1234567890189.0" } */
  CHECK(res == 1234567890189.0);

  return 0;
}
