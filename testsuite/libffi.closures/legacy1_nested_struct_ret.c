/* Area:	ffi_call, closure_call
   Purpose:	Check return values of small structs that contain structs.
   Limitations:	none.
   PR:		none.  */

/* { dg-do run } */

#include "ffitest.h"

/* Some ABIs return a small struct in registers only if every struct
   nested in it could be returned in registers as well.  The place of
   the nested struct among the members makes no difference.  */

typedef struct { struct { short x; short y; } in; int b; } s_first8;
typedef struct { struct { signed char x; } in; signed char b; short c; } s_first4;
typedef struct { signed char a; struct { signed char x, y, z; } in; } s_last4;
typedef struct { short a; struct { short x, y, z; } in; } s_last8;

#define DEFINE(name, eq, ...)						\
static name ABI_ATTR							\
fn_##name (int k)							\
{									\
  name r = { __VA_ARGS__ };						\
  return r;								\
}									\
									\
static void								\
cls_##name (ffi_cif *cif __UNUSED__, void *resp, void **argv,		\
	    void *userdata __UNUSED__)					\
{									\
  *(name *) resp = fn_##name (*(int *) argv[0]);			\
}									\
									\
static int								\
eq_##name (name x, name y)						\
{									\
  return eq;								\
}

DEFINE (s_first8, (x.in.x == y.in.x && x.in.y == y.in.y && x.b == y.b),
	{ 11 * k, -12 * k }, 100000 * k)
DEFINE (s_first4, (x.in.x == y.in.x && x.b == y.b && x.c == y.c),
	{ 11 * k }, -12 * k, 1300 * k)
DEFINE (s_last4, (x.a == y.a && x.in.x == y.in.x && x.in.y == y.in.y
		  && x.in.z == y.in.z),
	11 * k, { -12 * k, 13 * k, -14 * k })
DEFINE (s_last8, (x.a == y.a && x.in.x == y.in.x && x.in.y == y.in.y
		  && x.in.z == y.in.z),
	1100 * k, { -1200 * k, 1300 * k, -1400 * k })

#define CHECK_ONE(name, inner, ...)					\
  do {									\
    ffi_type *elements[] = { __VA_ARGS__, NULL };			\
    ffi_type type;							\
    ffi_type *args[1] = { &ffi_type_sint };				\
    void *values[1] = { &k };						\
    ffi_cif cif;							\
    ffi_closure *pcl;							\
    void *code;								\
    union { ffi_arg align; name value; } result;				\
    name want = fn_##name (k), got;					\
									\
    type.size = 0;							\
    type.alignment = 0;							\
    type.type = FFI_TYPE_STRUCT;					\
    type.elements = elements;						\
    CHECK (ffi_prep_cif (&cif, ABI_NUM, 1, &type, args) == FFI_OK);	\
    CHECK (type.size == sizeof (name));					\
    CHECK ((inner).size == sizeof (want.in));				\
									\
    memset (&result, 0, sizeof (result));				\
    ffi_call (&cif, FFI_FN (fn_##name), &result, values);		\
    CHECK (eq_##name (result.value, want));				\
									\
    pcl = ffi_closure_alloc (sizeof (ffi_closure), &code);		\
    CHECK (pcl != NULL);						\
    CHECK (ffi_prep_closure_loc (pcl, &cif, cls_##name, NULL, code)	\
	   == FFI_OK);							\
    memset (&got, 0, sizeof (got));					\
    got = ((name (ABI_ATTR *)(int)) code) (k);				\
    CHECK (eq_##name (got, want));					\
    ffi_closure_free (pcl);						\
    printf ("%s: ok\n", #name);						\
  } while (0)

int
main (void)
{
  int k = 3;

  ffi_type *sshort2_elements[] = { &ffi_type_sshort, &ffi_type_sshort, NULL };
  ffi_type *sshort3_elements[] = { &ffi_type_sshort, &ffi_type_sshort,
				   &ffi_type_sshort, NULL };
  ffi_type *schar1_elements[] = { &ffi_type_schar, NULL };
  ffi_type *schar3_elements[] = { &ffi_type_schar, &ffi_type_schar,
				  &ffi_type_schar, NULL };
  ffi_type sshort2 = { 0, 0, FFI_TYPE_STRUCT, sshort2_elements };
  ffi_type sshort3 = { 0, 0, FFI_TYPE_STRUCT, sshort3_elements };
  ffi_type schar1 = { 0, 0, FFI_TYPE_STRUCT, schar1_elements };
  ffi_type schar3 = { 0, 0, FFI_TYPE_STRUCT, schar3_elements };

  CHECK_ONE (s_first8, sshort2, &sshort2, &ffi_type_sint);
  CHECK_ONE (s_first4, schar1, &schar1, &ffi_type_schar, &ffi_type_sshort);
  CHECK_ONE (s_last4, schar3, &ffi_type_schar, &schar3);
  CHECK_ONE (s_last8, sshort3, &ffi_type_sshort, &sshort3);

  exit (0);
}
