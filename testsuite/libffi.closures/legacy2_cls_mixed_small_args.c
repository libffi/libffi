/* Area:	ffi_call, closure_call
   Purpose:	Check closure argument layout for a signature mixing a
		char before wider integers, 3-byte and nested 2-byte
		structs, and a double that starts in the sixth argument
		word.
   Limitations:	none.
   PR:		none.  */

/* { dg-do run } */
#include "ffitest.h"
#include <stddef.h>

/* The alignment of int, without relying on a compiler extension.  */
struct int_align { char c; int v; };
#define ALIGNOF_INT offsetof (struct int_align, v)

typedef struct s3 { unsigned char a, b, c; } s3;
typedef struct port { unsigned short n; } port;
typedef struct endpoint { port p; } endpoint;

static int ABI_ATTR
mixed_fn (signed char c, int i1, int i2, int i3, int i4, double d, int i5,
	  s3 s, endpoint e, int i6)
{
  printf ("%d %d %d %d %d %g %d %d %d %d %d %d\n", c, i1, i2, i3, i4, d, i5,
	  s.a, s.b, s.c, e.p.n, i6);
  CHECK (c == -7);
  CHECK (i1 == 1 && i2 == 2 && i3 == 3 && i4 == 4);
  CHECK (d == 2.5);
  CHECK (i5 == 77);
  CHECK (s.a == 10 && s.b == 20 && s.c == 30);
  CHECK (e.p.n == 0x1111);
  CHECK (i6 == 99);
  return c + i1 + i2 + i3 + i4 + (int) (d * 2) + i5 + s.a + s.b + s.c
    + e.p.n + i6;
}

static void
mixed_gn (ffi_cif *cif __UNUSED__, void *resp, void **args,
	  void *userdata __UNUSED__)
{
  CHECK (((uintptr_t) args[1] % ALIGNOF_INT) == 0);
  CHECK (((uintptr_t) args[5] % ALIGNOF_INT) == 0);
  *(ffi_arg *) resp
    = mixed_fn (*(signed char *) args[0], *(int *) args[1], *(int *) args[2],
		*(int *) args[3], *(int *) args[4], *(double *) args[5],
		*(int *) args[6], *(s3 *) args[7], *(endpoint *) args[8],
		*(int *) args[9]);
}

int main (void)
{
  ffi_cif cif;
  void *code;
  ffi_closure *pcl = ffi_closure_alloc (sizeof (ffi_closure), &code);
  ffi_type *s3_fields[] = { &ffi_type_uchar, &ffi_type_uchar,
			    &ffi_type_uchar, NULL };
  ffi_type s3_type = { 0, 0, FFI_TYPE_STRUCT, s3_fields };
  ffi_type *port_fields[] = { &ffi_type_ushort, NULL };
  ffi_type port_type = { 0, 0, FFI_TYPE_STRUCT, port_fields };
  ffi_type *endpoint_fields[] = { &port_type, NULL };
  ffi_type endpoint_type = { 0, 0, FFI_TYPE_STRUCT, endpoint_fields };
  ffi_type *arg_types[] = { &ffi_type_schar, &ffi_type_sint, &ffi_type_sint,
			    &ffi_type_sint, &ffi_type_sint, &ffi_type_double,
			    &ffi_type_sint, &s3_type, &endpoint_type,
			    &ffi_type_sint, NULL };
  signed char c = -7;
  int i1 = 1, i2 = 2, i3 = 3, i4 = 4, i5 = 77, i6 = 99;
  double d = 2.5;
  s3 s = { 10, 20, 30 };
  endpoint e = { { 0x1111 } };
  void *values[] = { &c, &i1, &i2, &i3, &i4, &d, &i5, &s, &e, &i6 };
  ffi_arg res;
  int expected = -7 + 1 + 2 + 3 + 4 + 5 + 77 + 10 + 20 + 30 + 0x1111 + 99;

  CHECK (pcl != NULL);
  CHECK (ffi_prep_cif (&cif, ABI_NUM, 10, &ffi_type_sint, arg_types)
	 == FFI_OK);

  ffi_call (&cif, FFI_FN (mixed_fn), &res, values);
  /* { dg-output "-7 1 2 3 4 2.5 77 10 20 30 4369 99" } */
  CHECK ((int) res == expected);

  CHECK (ffi_prep_closure_loc (pcl, &cif, mixed_gn, NULL, code) == FFI_OK);

  res = ((int (ABI_ATTR *) (signed char, int, int, int, int, double, int,
			    s3, endpoint, int)) code)
    (c, i1, i2, i3, i4, d, i5, s, e, i6);
  /* { dg-output "\n-7 1 2 3 4 2.5 77 10 20 30 4369 99" } */
  CHECK ((int) res == expected);

  /* And through ffi_call into the closure.  */
  ffi_call (&cif, FFI_FN (code), &res, values);
  /* { dg-output "\n-7 1 2 3 4 2.5 77 10 20 30 4369 99" } */
  CHECK ((int) res == expected);

  exit (0);
}
