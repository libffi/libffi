/* Area:	ffi_call, closure_call
   Purpose:	Check FFI_FASTCALL integer arguments that follow a 64-bit
		integer or a struct.
   Limitations:	32-bit x86 with GCC or the Microsoft compiler; a no-op
		elsewhere.
   PR:		none.
   Originator:	i386 fastcall register assignment with the Microsoft
		compiler.

   GCC passes an integer argument that follows a 64-bit integer or a
   struct on the stack.  The Microsoft compiler passes it in ECX: only
   arguments of at most 32 bits use up a register there.  libffi has to
   do what the compiler it is built with does, for calls and for
   closures.  A closure that gets this wrong also pops the wrong number
   of bytes on return.  */

/* { dg-do run } */
#include "ffitest.h"

#if (defined(_MSC_VER) && defined(_M_IX86)) \
    || (defined(__i386__) && defined(__GNUC__) && !defined(__clang__))

typedef struct
{
  int a;
  int b;
} pair;

static int marker;
static int ran;

static int __FASTCALL__
after_int64 (unsigned long long big, int *p, int i)
{
  return big == 0x1122334455667788ULL && p == &marker && i == 42;
}

static int __FASTCALL__
after_struct (pair s, int *p, int i)
{
  return s.a == 0x11223344 && s.b == 0x55667788 && p == &marker && i == 42;
}

static void
after_int64_handler (ffi_cif *cif __UNUSED__, void *resp, void **args,
		     void *userdata __UNUSED__)
{
  ran++;
  *(ffi_arg *) resp = after_int64 (*(unsigned long long *) args[0],
				   *(int **) args[1], *(int *) args[2]);
}

static void
after_struct_handler (ffi_cif *cif __UNUSED__, void *resp, void **args,
		      void *userdata __UNUSED__)
{
  ran++;
  *(ffi_arg *) resp = after_struct (*(pair *) args[0],
				    *(int **) args[1], *(int *) args[2]);
}

/* Call the closures several times in a row from one frame, so that a
   wrong pop count does not go unnoticed.  */
static int
call_after_int64 (int (__FASTCALL__ *fn) (unsigned long long, int *, int))
{
  int i, ok = 0;

  for (i = 0; i < 4; i++)
    ok += fn (0x1122334455667788ULL, &marker, 42);
  return ok;
}

static int
call_after_struct (int (__FASTCALL__ *fn) (pair, int *, int))
{
  pair s = { 0x11223344, 0x55667788 };
  int i, ok = 0;

  for (i = 0; i < 4; i++)
    ok += fn (s, &marker, 42);
  return ok;
}

int
main (void)
{
  ffi_cif int64_cif, struct_cif;
  ffi_type pair_type;
  ffi_type *pair_elements[3];
  ffi_type *int64_args[3];
  ffi_type *struct_args[3];
  void *int64_values[3];
  void *struct_values[3];
  unsigned long long big = 0x1122334455667788ULL;
  pair s = { 0x11223344, 0x55667788 };
  int *p = &marker;
  int i = 42;
  ffi_closure *closure;
  void *code;
  ffi_arg res;

  pair_type.size = 0;
  pair_type.alignment = 0;
  pair_type.type = FFI_TYPE_STRUCT;
  pair_type.elements = pair_elements;
  pair_elements[0] = &ffi_type_sint;
  pair_elements[1] = &ffi_type_sint;
  pair_elements[2] = NULL;

  int64_args[0] = &ffi_type_uint64;
  int64_args[1] = &ffi_type_pointer;
  int64_args[2] = &ffi_type_sint;
  int64_values[0] = &big;
  int64_values[1] = &p;
  int64_values[2] = &i;

  struct_args[0] = &pair_type;
  struct_args[1] = &ffi_type_pointer;
  struct_args[2] = &ffi_type_sint;
  struct_values[0] = &s;
  struct_values[1] = &p;
  struct_values[2] = &i;

  CHECK (ffi_prep_cif (&int64_cif, FFI_FASTCALL, 3, &ffi_type_sint,
		       int64_args) == FFI_OK);
  CHECK (ffi_prep_cif (&struct_cif, FFI_FASTCALL, 3, &ffi_type_sint,
		       struct_args) == FFI_OK);

  res = 0;
  ffi_call (&int64_cif, FFI_FN (after_int64), &res, int64_values);
  CHECK ((int) res == 1);

  res = 0;
  ffi_call (&struct_cif, FFI_FN (after_struct), &res, struct_values);
  CHECK ((int) res == 1);

  closure = ffi_closure_alloc (sizeof (ffi_closure), &code);
  CHECK (closure != NULL);
  CHECK (ffi_prep_closure_loc (closure, &int64_cif, after_int64_handler,
			       NULL, code) == FFI_OK);
  ran = 0;
  CHECK (call_after_int64 ((int (__FASTCALL__ *) (unsigned long long, int *,
						   int)) code) == 4);
  CHECK (ran == 4);
  ffi_closure_free (closure);

  closure = ffi_closure_alloc (sizeof (ffi_closure), &code);
  CHECK (closure != NULL);
  CHECK (ffi_prep_closure_loc (closure, &struct_cif, after_struct_handler,
			       NULL, code) == FFI_OK);
  ran = 0;
  CHECK (call_after_struct ((int (__FASTCALL__ *) (pair, int *, int))
			    code) == 4);
  CHECK (ran == 4);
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
