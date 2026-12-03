/* Area:	ffi_raw_call, ffi_raw_to_ptrarray
   Purpose:	Check that arguments after a 64-bit argument are taken from
		the right ffi_raw slot.
   Limitations:	none.
   PR:		none.
   Originator:	ffi_raw_to_ptrarray little-endian stride regression.

   Regression test: the little-endian ffi_raw_to_ptrarray advanced its
   ffi_raw cursor in units of sizeof (void *) rather than FFI_SIZEOF_ARG,
   so where a pointer is narrower than an ffi_raw slot (x32, aarch64
   ILP32, MIPS N32) every argument after an 8-byte one was read from a
   later slot, eventually past the end of the ffi_raw_size () buffer.  */

/* { dg-do run } */

#include "ffitest.h"

/* The raw API can be configured out (e.g. Emscripten builds with
   --disable-raw-api); match raw_api.c's own guard so the test links.  */
#if !FFI_NO_RAW_API

static int ABI_ATTR
wide_then_narrow (long long a, int b, double c, int d, long long e, int f)
{
  CHECK (a == 0x1111111122222222LL);
  CHECK (b == 0x33333333);
  CHECK (c == 2.5);
  CHECK (d == 0x44444444);
  CHECK (e == -7LL);
  CHECK (f == 0x55555555);
  return f;
}

int
main (void)
{
  ffi_cif cif;
  ffi_type *arg_types[6];
  void *args[6], *args_back[6];
  long long a = 0x1111111122222222LL, e = -7LL;
  int b = 0x33333333, d = 0x44444444, f = 0x55555555;
  double c = 2.5;
  size_t raw_size;
  unsigned char *buf;
  ffi_raw *raw;
  ffi_arg rint;
  int i;

  arg_types[0] = &ffi_type_sint64;
  arg_types[1] = &ffi_type_sint;
  arg_types[2] = &ffi_type_double;
  arg_types[3] = &ffi_type_sint;
  arg_types[4] = &ffi_type_sint64;
  arg_types[5] = &ffi_type_sint;

  args[0] = &a;
  args[1] = &b;
  args[2] = &c;
  args[3] = &d;
  args[4] = &e;
  args[5] = &f;

  CHECK (ffi_prep_cif (&cif, ABI_NUM, 6, &ffi_type_sint,
		       arg_types) == FFI_OK);

  /* The raw buffer is followed by poison, so a read past it is visible.  */
  raw_size = ffi_raw_size (&cif);
  buf = malloc (raw_size + 64);
  CHECK (buf != NULL);
  memset (buf, 0x5a, raw_size + 64);
  raw = (ffi_raw *) buf;

  ffi_ptrarray_to_raw (&cif, args, raw);

  /* Every argument pointer must stay inside the raw buffer.  */
  ffi_raw_to_ptrarray (&cif, raw, args_back);
  for (i = 0; i < 6; i++)
    CHECK ((unsigned char *) args_back[i] >= buf
	   && (unsigned char *) args_back[i] < buf + raw_size);

  rint = 0;
  ffi_raw_call (&cif, FFI_FN (wide_then_narrow), &rint, raw);
  CHECK ((int) rint == 0x55555555);

  free (buf);
  exit (0);
}

#else
int main (void) { return 0; }
#endif
