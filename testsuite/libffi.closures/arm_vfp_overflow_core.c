/* Area:	ffi_call, closure_call
   Purpose:	Check integer arguments that follow floating-point arguments
		overflowing the FP argument registers, with a 64-bit integer
		that no longer fits in the remaining core registers.  On ARM
		hard-float (AAPCS C.6) that integer retires the core registers,
		so every later integer argument is on the stack.
   Limitations:	none.
   PR:		none.
   Originator:	none.  */

/* { dg-do run } */
#include "ffitest.h"

#define NARGS 15

typedef int (*callee_t) (double, double, double, double, double, double,
			 double, double, double, int, int, int, long long,
			 int *, int);

static int
callee (double d0, double d1, double d2, double d3, double d4, double d5,
	double d6, double d7, double d8, int a, int b, int c, long long when,
	int *out, int value)
{
  printf ("%g %g %d %d %d %lld %d\n", d0, d8, a, b, c, when, value);
  CHECK (d0 == 1.0 && d1 == 2.0 && d2 == 3.0 && d3 == 4.0 && d4 == 5.0);
  CHECK (d5 == 6.0 && d6 == 7.0 && d7 == 8.0 && d8 == 9.0);
  CHECK (a == 10 && b == 11 && c == 12);
  CHECK (when == 0x123456789abcLL);
  CHECK (value == 0x41414140);
  *out = value;
  return 42;
}

static void
handler (ffi_cif *cif __UNUSED__, void *resp, void **args,
	 void *userdata __UNUSED__)
{
  *(ffi_arg *) resp
    = callee (*(double *) args[0], *(double *) args[1],
	      *(double *) args[2], *(double *) args[3],
	      *(double *) args[4], *(double *) args[5],
	      *(double *) args[6], *(double *) args[7],
	      *(double *) args[8], *(int *) args[9], *(int *) args[10],
	      *(int *) args[11], *(long long *) args[12],
	      *(int **) args[13], *(int *) args[14]);
}

int
main (void)
{
  ffi_cif cif;
  ffi_type *types[NARGS];
  void *values[NARGS];
  double d[9];
  int a = 10, b = 11, c = 12, value = 0x41414140, result = 0;
  int *out = &result;
  long long when = 0x123456789abcLL;
  ffi_arg rc;
  ffi_closure *pcl;
  void *code;
  int i;

  for (i = 0; i < 9; i++)
    {
      d[i] = i + 1.0;
      types[i] = &ffi_type_double;
      values[i] = &d[i];
    }
  types[9] = types[10] = types[11] = &ffi_type_sint;
  types[12] = &ffi_type_sint64;
  types[13] = &ffi_type_pointer;
  types[14] = &ffi_type_sint;
  values[9] = &a;
  values[10] = &b;
  values[11] = &c;
  values[12] = &when;
  values[13] = &out;
  values[14] = &value;

  CHECK (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, NARGS, &ffi_type_sint, types)
	 == FFI_OK);

  /* libffi calling compiled code.  */
  ffi_call (&cif, FFI_FN (callee), &rc, values);
  CHECK ((int) rc == 42);
  CHECK (result == 0x41414140);

  /* Compiled code calling a closure.  */
  result = 0;
  pcl = ffi_closure_alloc (sizeof (ffi_closure), &code);
  CHECK (pcl != NULL);
  CHECK (ffi_prep_closure_loc (pcl, &cif, handler, NULL, code) == FFI_OK);
  CHECK (((callee_t) code) (1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0,
			    10, 11, 12, 0x123456789abcLL, &result,
			    0x41414140) == 42);
  CHECK (result == 0x41414140);

  ffi_closure_free (pcl);
  printf ("OK\n");
  return 0;
}
