/* Area:		ffi_call, closure_call
   Purpose:		Test narrow arguments behind wide ones in a variable argument list.
   Limitations:	none.
   PR:			none.
   Originator:	none  */

/* { dg-do run } */

#include "ffitest.h"
#include <stdarg.h>

/* A 4 byte int and a pointer each directly behind an 8 byte double, so the
   padding in front of each double must not end up behind it instead.  */
static int
test_fn (const char *s, ...)
{
  va_list ap;
  double d1, d2;
  int i;
  const char *p;

  va_start (ap, s);
  d1 = va_arg (ap, double);
  i = va_arg (ap, int);
  d2 = va_arg (ap, double);
  p = va_arg (ap, const char *);
  va_end (ap);

  printf ("%s %.1f %d %.1f %s\n", s, d1, i, d2, p);
  CHECK (d1 == 1.5);
  CHECK (i == 42);
  CHECK (d2 == 2.5);
  CHECK (p == s);
  return 7;
}

static void
cls_fn (ffi_cif *cif __UNUSED__, void *resp, void **args,
	void *userdata __UNUSED__)
{
  const char *s = *(const char **) args[0];
  double d1 = *(double *) args[1];
  int i = *(int *) args[2];
  double d2 = *(double *) args[3];
  const char *p = *(const char **) args[4];

  printf ("%s %.1f %d %.1f %s\n", s, d1, i, d2, p);
  CHECK (d1 == 1.5);
  CHECK (i == 42);
  CHECK (d2 == 2.5);
  CHECK (p == s);
  *(ffi_arg *) resp = 7;
}

int
main (void)
{
  ffi_cif cif;
  void *code;
  ffi_closure *pcl = ffi_closure_alloc (sizeof (ffi_closure), &code);
  ffi_type *arg_types[6];
  void *args[6];
  const char *s = "hello";
  double d1 = 1.5;
  int i = 42;
  double d2 = 2.5;
  const char *p = s;
  ffi_arg res = 0;

  arg_types[0] = &ffi_type_pointer;
  arg_types[1] = &ffi_type_double;
  arg_types[2] = &ffi_type_sint;
  arg_types[3] = &ffi_type_double;
  arg_types[4] = &ffi_type_pointer;
  arg_types[5] = NULL;

  CHECK (ffi_prep_cif_var (&cif, FFI_DEFAULT_ABI, 1, 5, &ffi_type_sint,
			   arg_types) == FFI_OK);

  args[0] = &s;
  args[1] = &d1;
  args[2] = &i;
  args[3] = &d2;
  args[4] = &p;
  args[5] = NULL;

  ffi_call (&cif, FFI_FN (test_fn), &res, args);
  /* { dg-output "hello 1.5 42 2.5 hello" } */
  CHECK (res == 7);

  CHECK (ffi_prep_closure_loc (pcl, &cif, cls_fn, NULL, code) == FFI_OK);

  res = ((int (*) (const char *, ...)) code) (s, d1, i, d2, p);
  /* { dg-output "\nhello 1.5 42 2.5 hello" } */
  CHECK (res == 7);

  exit (0);
}
