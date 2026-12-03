/* Area:	ffi_call, closure_call
   Purpose:	Check that ffi_call does not pass stale stack contents in
		the unused half of an SSE argument slot.
   Limitations:	x86-64 System V only.
   PR:		none.

   A struct { double d; float f; } is passed in two SSE registers, the
   second eightbyte holding just the float.  ffi_call wrote only the low
   4 bytes of that register slot and left the rest of its argument
   image uninitialised, so the padding of the struct reached the callee,
   here a closure that copies the eightbyte whole, as whatever an
   earlier call had left on the stack.  */

/* { dg-do run } */
#include "ffitest.h"

#if defined(__x86_64__) && !defined(_WIN32) && !defined(__CYGWIN__)

typedef struct
{
  double d;
  float f;
} df;

static unsigned char received[sizeof (df)];

static void
handler (ffi_cif *cif __UNUSED__, void *resp, void **args,
	 void *userdata __UNUSED__)
{
  memcpy (received, args[0], sizeof (df));
  *(ffi_arg *) resp = 0;
}

static void __attribute__ ((noinline))
dirty_stack (void)
{
  volatile unsigned char buf[8192];
  size_t i;

  for (i = 0; i < sizeof (buf); i++)
    buf[i] = 0x5a;
}

static void __attribute__ ((noinline))
do_call (ffi_cif *cif, void *code, void **values)
{
  ffi_arg res;

  ffi_call (cif, FFI_FN (code), &res, values);
}

int
main (void)
{
  ffi_type df_type;
  ffi_type *df_elements[3];
  ffi_type *arg_types[1];
  void *values[1];
  ffi_closure *closure;
  void *code;
  ffi_cif cif;
  df value;
  int round;

  df_type.size = 0;
  df_type.alignment = 0;
  df_type.type = FFI_TYPE_STRUCT;
  df_type.elements = df_elements;
  df_elements[0] = &ffi_type_double;
  df_elements[1] = &ffi_type_float;
  df_elements[2] = NULL;

  arg_types[0] = &df_type;
  CHECK (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, 1, &ffi_type_sint,
		       arg_types) == FFI_OK);

  closure = ffi_closure_alloc (sizeof (ffi_closure), &code);
  CHECK (closure != NULL);
  CHECK (ffi_prep_closure_loc (closure, &cif, handler, NULL, code)
	 == FFI_OK);

  memset (&value, 0, sizeof (value));
  value.d = 1.0;
  value.f = 2.0f;
  values[0] = &value;

  for (round = 0; round < 4; round++)
    {
      memset (received, 0xff, sizeof (received));
      dirty_stack ();
      do_call (&cif, code, values);
      /* The caller's bytes, padding included, are all that may arrive;
	 libffi may only replace the padding by zeros.  */
      CHECK (memcmp (received, &value, sizeof (value)) == 0);
    }

  ffi_closure_free (closure);
  exit (0);
}

#else
int main (void) { return 0; }
#endif
