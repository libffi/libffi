/* Area:	ffi_prep_raw_closure_loc
   Purpose:	Check i386 raw THISCALL closures: the signatures they accept,
		the raw arguments they deliver and the stack they pop.
   Limitations:	i386 + GNU inline asm only; a no-op elsewhere.
   PR:		none.

   ffi_closure_raw_THISCALL pushes %ecx in front of the stack arguments
   and hands that to the handler as the raw array.  That is the raw
   layout only when the argument passed in %ecx is the first one, so a
   cif whose first argument is a float or wider than a register (which
   the compilers do not pass in %ecx) must be refused; it used to be
   accepted and the handler read its arguments from the wrong words.
   The closure also popped only the %ecx slot on return, not the
   caller's stack arguments, although thiscall is callee-clean.  */

/* { dg-do run } */
#include "ffitest.h"

#if defined(__i386__) && defined(__GNUC__) && !defined(__APPLE__) \
    && FFI_CLOSURES && !FFI_NO_RAW_API

static void *received_this;
static uint64_t received_val;
static int ran;

static void
handler (ffi_cif *cif __UNUSED__, void *resp __UNUSED__, ffi_raw *raw,
	 void *userdata __UNUSED__)
{
  void *args[2];

  ffi_raw_to_ptrarray (cif, raw, args);
  received_this = *(void **) args[0];
  memcpy (&received_val, args[1], sizeof (received_val));
  ran++;
}

/* Call CODE as a thiscall function with ECXV in %ecx and the 8 bytes of
   STACKARG on the stack; return how many bytes the callee under-popped.
   See closure_thiscall_fastcall_pop.c.  */
static int
esp_delta (void *code, uint64_t stackarg, unsigned ecxv)
{
  unsigned delta;
  unsigned lo = (unsigned) stackarg;
  unsigned hi = (unsigned) (stackarg >> 32);
  __asm__ volatile (
      "movl %[lo], %%eax\n\t"
      "movl %[hi], %%edx\n\t"
      "movl %[code], %%edi\n\t"
      "movl %[ecxv], %%ecx\n\t"
      "movl %%esp, %%esi\n\t"
      "andl $-16, %%esp\n\t"
      "subl $8, %%esp\n\t"
      "pushl %%edx\n\t"
      "pushl %%eax\n\t"
      "calll *%%edi\n\t"
      "movl %%esi, %%eax\n\t"
      "andl $-16, %%eax\n\t"
      "subl $8, %%eax\n\t"
      "subl %%esp, %%eax\n\t"
      "movl %%esi, %%esp\n\t"
      "movl %%eax, %[delta]\n\t"
      : [delta] "=m" (delta)
      : [lo] "m" (lo), [hi] "m" (hi), [code] "m" (code), [ecxv] "m" (ecxv)
      : "memory", "cc", "eax", "ecx", "edx", "esi", "edi");
  return (int) delta;
}

static ffi_status
prep (ffi_raw_closure *closure, void *code, ffi_cif *cif,
      unsigned nargs, ffi_type **atypes)
{
  CHECK (ffi_prep_cif (cif, FFI_THISCALL, nargs, &ffi_type_void, atypes)
	 == FFI_OK);
  return ffi_prep_raw_closure_loc (closure, cif, handler, NULL, code);
}

int
main (void)
{
  ffi_type *this_u64[2] = { &ffi_type_pointer, &ffi_type_uint64 };
  ffi_type *double_ptr[2] = { &ffi_type_double, &ffi_type_pointer };
  ffi_type *float_int[2] = { &ffi_type_float, &ffi_type_sint };
  ffi_type *s64_int[2] = { &ffi_type_sint64, &ffi_type_sint };
  ffi_raw_closure *closure;
  ffi_cif cif;
  void *code;
  ffi_status status;
  int d;

  closure = ffi_closure_alloc (sizeof (ffi_raw_closure), &code);
  CHECK (closure != NULL);

  /* The first argument is not the one in %ecx: refused.  */
  CHECK (prep (closure, code, &cif, 2, double_ptr) == FFI_BAD_TYPEDEF);
  CHECK (prep (closure, code, &cif, 2, float_int) == FFI_BAD_TYPEDEF);
  CHECK (prep (closure, code, &cif, 2, s64_int) == FFI_BAD_TYPEDEF);

  /* this in %ecx, a uint64 on the stack.  Refused only if the target
     pads the argument area.  */
  status = prep (closure, code, &cif, 2, this_u64);
  CHECK (status == FFI_OK || status == FFI_BAD_TYPEDEF);
  if (status == FFI_OK)
    {
      ran = 0;
      d = esp_delta (code, 0x1122334455667788ULL, 0xdeadbeef);
      CHECK (ran == 1);
      CHECK (received_this == (void *) 0xdeadbeef);
      CHECK (received_val == 0x1122334455667788ULL);
      printf ("raw THISCALL this+uint64 esp delta: %d\n", d);
      CHECK (d == 0);
    }

  ffi_closure_free (closure);
  exit (0);
}

#else

int
main (void)
{
  exit (0);
}

#endif
