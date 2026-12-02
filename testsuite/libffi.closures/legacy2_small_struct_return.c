/* Area:	ffi_call, closure_call
   Purpose:	Check returning small structures whose register/memory
		classification depends on their members: a lone pointer,
		two pointers, and a 3-byte struct next to an int.
   Limitations:	none.
   PR:		none.  */

/* { dg-do run } */
#include "ffitest.h"

typedef struct one_ptr { void *p; } one_ptr;
typedef struct two_ptr { void *a; void *b; } two_ptr;
typedef struct rgb { unsigned char r, g, b; } rgb;
typedef struct rgb_level { rgb c; int level; } rgb_level;

static int obj_a, obj_b;

static one_ptr ABI_ATTR one_ptr_fn (void)
{
  one_ptr r;
  r.p = &obj_a;
  return r;
}

static two_ptr ABI_ATTR two_ptr_fn (void)
{
  two_ptr r;
  r.a = &obj_a;
  r.b = &obj_b;
  return r;
}

static rgb_level ABI_ATTR rgb_level_fn (void)
{
  rgb_level r;
  r.c.r = 0x11;
  r.c.g = 0x22;
  r.c.b = 0x33;
  r.level = 0x44444444;
  return r;
}

static void
one_ptr_gn (ffi_cif *cif __UNUSED__, void *resp, void **args __UNUSED__,
	    void *userdata __UNUSED__)
{
  *(one_ptr *) resp = one_ptr_fn ();
}

static void
two_ptr_gn (ffi_cif *cif __UNUSED__, void *resp, void **args __UNUSED__,
	    void *userdata __UNUSED__)
{
  *(two_ptr *) resp = two_ptr_fn ();
}

static void
rgb_level_gn (ffi_cif *cif __UNUSED__, void *resp, void **args __UNUSED__,
	      void *userdata __UNUSED__)
{
  *(rgb_level *) resp = rgb_level_fn ();
}

int main (void)
{
  ffi_cif cif;
  void *code;
  ffi_closure *pcl;

  ffi_type *one_ptr_fields[] = { &ffi_type_pointer, NULL };
  ffi_type one_ptr_type = { 0, 0, FFI_TYPE_STRUCT, one_ptr_fields };
  ffi_type *two_ptr_fields[] = { &ffi_type_pointer, &ffi_type_pointer, NULL };
  ffi_type two_ptr_type = { 0, 0, FFI_TYPE_STRUCT, two_ptr_fields };
  ffi_type *rgb_fields[] = { &ffi_type_uchar, &ffi_type_uchar,
			     &ffi_type_uchar, NULL };
  ffi_type rgb_type = { 0, 0, FFI_TYPE_STRUCT, rgb_fields };
  ffi_type *rgb_level_fields[] = { &rgb_type, &ffi_type_sint, NULL };
  ffi_type rgb_level_type = { 0, 0, FFI_TYPE_STRUCT, rgb_level_fields };

  one_ptr r1;
  two_ptr r2;
  rgb_level r3;

  /* struct { void *; } */
  CHECK (ffi_prep_cif (&cif, ABI_NUM, 0, &one_ptr_type, NULL) == FFI_OK);
  memset (&r1, 0, sizeof r1);
  ffi_call (&cif, FFI_FN (one_ptr_fn), &r1, NULL);
  CHECK (r1.p == &obj_a);

  pcl = ffi_closure_alloc (sizeof (ffi_closure), &code);
  CHECK (pcl != NULL);
  CHECK (ffi_prep_closure_loc (pcl, &cif, one_ptr_gn, NULL, code) == FFI_OK);
  memset (&r1, 0, sizeof r1);
  r1 = ((one_ptr (ABI_ATTR *) (void)) code) ();
  CHECK (r1.p == &obj_a);
  ffi_closure_free (pcl);

  /* struct { void *; void *; } */
  CHECK (ffi_prep_cif (&cif, ABI_NUM, 0, &two_ptr_type, NULL) == FFI_OK);
  memset (&r2, 0, sizeof r2);
  ffi_call (&cif, FFI_FN (two_ptr_fn), &r2, NULL);
  CHECK (r2.a == &obj_a);
  CHECK (r2.b == &obj_b);

  pcl = ffi_closure_alloc (sizeof (ffi_closure), &code);
  CHECK (pcl != NULL);
  CHECK (ffi_prep_closure_loc (pcl, &cif, two_ptr_gn, NULL, code) == FFI_OK);
  memset (&r2, 0, sizeof r2);
  r2 = ((two_ptr (ABI_ATTR *) (void)) code) ();
  CHECK (r2.a == &obj_a);
  CHECK (r2.b == &obj_b);
  ffi_closure_free (pcl);

  /* struct { struct { unsigned char r, g, b; } c; int level; } */
  CHECK (ffi_prep_cif (&cif, ABI_NUM, 0, &rgb_level_type, NULL) == FFI_OK);
  CHECK (rgb_level_type.size == sizeof (rgb_level));
  memset (&r3, 0, sizeof r3);
  ffi_call (&cif, FFI_FN (rgb_level_fn), &r3, NULL);
  CHECK (r3.c.r == 0x11 && r3.c.g == 0x22 && r3.c.b == 0x33);
  CHECK (r3.level == 0x44444444);

  pcl = ffi_closure_alloc (sizeof (ffi_closure), &code);
  CHECK (pcl != NULL);
  CHECK (ffi_prep_closure_loc (pcl, &cif, rgb_level_gn, NULL, code) == FFI_OK);
  memset (&r3, 0, sizeof r3);
  r3 = ((rgb_level (ABI_ATTR *) (void)) code) ();
  CHECK (r3.c.r == 0x11 && r3.c.g == 0x22 && r3.c.b == 0x33);
  CHECK (r3.level == 0x44444444);
  ffi_closure_free (pcl);

  exit (0);
}
