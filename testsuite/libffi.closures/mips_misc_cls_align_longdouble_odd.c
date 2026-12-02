/* Area:	ffi_call, closure_call
   Purpose:	Check a small struct containing a long double that follows an
		odd number of argument slots, with further arguments after it.
		On SPARC64 such a struct must start in an even slot.
   Limitations:	none.
   PR:		none.
   Originator:	none  */

/* { dg-do run } */
/* On 64-bit big-endian PowerPC Linux (ELFv1) libffi passes a struct holding
   a single IBM long double as a 16-byte-aligned aggregate in the general
   registers, which is not how the compiler passes it.  Skip the test there
   until that port is fixed.  */
/* { dg-skip-if "struct of one long double is misplaced on ppc64 ELFv1" { powerpc64-*-linux* } } */

#include "ffitest.h"

typedef struct cls_struct_ld {
  long double v;
} cls_struct_ld;

typedef struct cls_struct_big {
  long a, b, c;
} cls_struct_big;

#define TAG 0x4141414141414140ULL

static long cls_struct_ld_fn(int channel, cls_struct_ld reading,
			     unsigned long long tag, cls_struct_big details)
{
  printf("%d %g %d %ld %ld %ld\n", channel, (double)reading.v,
	 tag == TAG, details.a, details.b, details.c);

  CHECK(channel == 7);
  CHECK(reading.v == 1);
  CHECK(tag == TAG);
  CHECK(details.a == 11);
  CHECK(details.b == 22);
  CHECK(details.c == 33);

  return details.a + details.b + details.c;
}

static void
cls_struct_ld_gn(ffi_cif* cif __UNUSED__, void* resp, void** args,
		 void* userdata __UNUSED__)
{
  int channel = *(int *)args[0];
  cls_struct_ld reading = *(cls_struct_ld *)args[1];
  unsigned long long tag = *(unsigned long long *)args[2];
  cls_struct_big details = *(cls_struct_big *)args[3];

  *(ffi_arg *)resp = cls_struct_ld_fn(channel, reading, tag, details);
}

int main (void)
{
  ffi_cif cif;
  void *code;
  ffi_closure *pcl = ffi_closure_alloc(sizeof(ffi_closure), &code);
  void* args[5];
  ffi_type* cls_struct_ld_fields[2];
  ffi_type* cls_struct_big_fields[4];
  ffi_type cls_struct_ld_type;
  ffi_type cls_struct_big_type;
  ffi_type* arg_types[5];

  int channel = 7;
  cls_struct_ld reading = { 1 };
  unsigned long long tag = TAG;
  cls_struct_big details = { 11, 22, 33 };
  ffi_arg res;

  cls_struct_ld_type.size = 0;
  cls_struct_ld_type.alignment = 0;
  cls_struct_ld_type.type = FFI_TYPE_STRUCT;
  cls_struct_ld_type.elements = cls_struct_ld_fields;

  cls_struct_ld_fields[0] = &ffi_type_longdouble;
  cls_struct_ld_fields[1] = NULL;

  cls_struct_big_type.size = 0;
  cls_struct_big_type.alignment = 0;
  cls_struct_big_type.type = FFI_TYPE_STRUCT;
  cls_struct_big_type.elements = cls_struct_big_fields;

  cls_struct_big_fields[0] = &ffi_type_slong;
  cls_struct_big_fields[1] = &ffi_type_slong;
  cls_struct_big_fields[2] = &ffi_type_slong;
  cls_struct_big_fields[3] = NULL;

  arg_types[0] = &ffi_type_sint;
  arg_types[1] = &cls_struct_ld_type;
  arg_types[2] = &ffi_type_uint64;
  arg_types[3] = &cls_struct_big_type;
  arg_types[4] = NULL;

  CHECK(ffi_prep_cif(&cif, FFI_DEFAULT_ABI, 4, &ffi_type_slong,
		     arg_types) == FFI_OK);

  args[0] = &channel;
  args[1] = &reading;
  args[2] = &tag;
  args[3] = &details;
  args[4] = NULL;

  ffi_call(&cif, FFI_FN(cls_struct_ld_fn), &res, args);
  /* { dg-output "7 1 1 11 22 33" } */
  printf("res: %ld\n", (long)res);
  /* { dg-output "\nres: 66" } */
  CHECK(res == 66);

  CHECK(ffi_prep_closure_loc(pcl, &cif, cls_struct_ld_gn, NULL, code) == FFI_OK);

  res = ((long(*)(int, cls_struct_ld, unsigned long long, cls_struct_big))(code))
    (channel, reading, tag, details);
  /* { dg-output "\n7 1 1 11 22 33" } */
  printf("res: %ld\n", (long)res);
  /* { dg-output "\nres: 66" } */
  CHECK(res == 66);

  exit(0);
}
