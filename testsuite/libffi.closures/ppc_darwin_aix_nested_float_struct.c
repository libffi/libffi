/* Area:	ffi_call, closure_call
   Purpose:	Check a float that is the only member of nested structs,
		as argument and result, through ffi_call to a compiled
		function, to a closure, and from compiled code to a closure.
		Darwin PowerPC64 passes and returns such a struct in an FPR
		and used to look one level deep only.
   Limitations:	none.
   PR:		none.  */

/* { dg-do run } */
#include "ffitest.h"

typedef struct A {
  float a;
} A;

typedef struct B {
  struct A y;
} B;

static struct B B_fn(float b0, struct B b1, float b2)
{
  b1.y.a = b0 + b1.y.a * b2;
  return b1;
}

static void
B_gn(ffi_cif* cif __UNUSED__, void* resp, void** args,
     void* userdata __UNUSED__)
{
  float b0, b2;
  struct B b1;

  b0 = *(float*)(args[0]);
  b1 = *(struct B*)(args[1]);
  b2 = *(float*)(args[2]);

  *(B*)resp = B_fn(b0, b1, b2);
}

int main (void)
{
  ffi_cif cif;
  void *code;
  ffi_closure *pcl = ffi_closure_alloc(sizeof(ffi_closure), &code);
  void* args_dbl[4];
  ffi_type* cls_struct_fields[2];
  ffi_type* cls_struct_fields1[2];
  ffi_type cls_struct_type, cls_struct_type1;
  ffi_type* dbl_arg_types[4];

  float e_dbl = 12.125f;
  struct B f_dbl = { { 31.625f } };
  float g_dbl = 2.0f;

  struct B res_dbl;

  cls_struct_type.size = 0;
  cls_struct_type.alignment = 0;
  cls_struct_type.type = FFI_TYPE_STRUCT;
  cls_struct_type.elements = cls_struct_fields;

  cls_struct_type1.size = 0;
  cls_struct_type1.alignment = 0;
  cls_struct_type1.type = FFI_TYPE_STRUCT;
  cls_struct_type1.elements = cls_struct_fields1;

  cls_struct_fields[0] = &ffi_type_float;
  cls_struct_fields[1] = NULL;

  cls_struct_fields1[0] = &cls_struct_type;
  cls_struct_fields1[1] = NULL;

  dbl_arg_types[0] = &ffi_type_float;
  dbl_arg_types[1] = &cls_struct_type1;
  dbl_arg_types[2] = &ffi_type_float;
  dbl_arg_types[3] = NULL;

  res_dbl = B_fn(e_dbl, f_dbl, g_dbl);
  printf("0 res: %g\n", res_dbl.y.a);
  /* { dg-output "0 res: 75.375" } */

  CHECK(ffi_prep_cif(&cif, FFI_DEFAULT_ABI, 3, &cls_struct_type1,
		     dbl_arg_types) == FFI_OK);

  args_dbl[0] = &e_dbl;
  args_dbl[1] = &f_dbl;
  args_dbl[2] = &g_dbl;
  args_dbl[3] = NULL;

  ffi_call(&cif, FFI_FN(B_fn), &res_dbl, args_dbl);
  printf("1 res: %g\n", res_dbl.y.a);
  /* { dg-output "\n1 res: 75.375" } */
  CHECK_FLOAT_EQ(res_dbl.y.a, (e_dbl + f_dbl.y.a * g_dbl));

  CHECK(ffi_prep_closure_loc(pcl, &cif, B_gn, NULL, code) == FFI_OK);

  res_dbl = ((B(*)(float, B, float))(code))(e_dbl, f_dbl, g_dbl);
  printf("2 res: %g\n", res_dbl.y.a);
  /* { dg-output "\n2 res: 75.375" } */
  CHECK_FLOAT_EQ(res_dbl.y.a, (e_dbl + f_dbl.y.a * g_dbl));

  memset(&res_dbl, 0, sizeof(res_dbl));
  ffi_call(&cif, FFI_FN(code), &res_dbl, args_dbl);
  printf("3 res: %g\n", res_dbl.y.a);
  /* { dg-output "\n3 res: 75.375" } */
  CHECK_FLOAT_EQ(res_dbl.y.a, (e_dbl + f_dbl.y.a * g_dbl));

  exit(0);
}
