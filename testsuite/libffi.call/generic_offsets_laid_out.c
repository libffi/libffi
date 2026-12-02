/* Area:		Struct layout
   Purpose:		Check that ffi_get_struct_offsets leaves the size and
			alignment of an already laid out type alone.
   Limitations:		none.
   PR:			none.
   Originator:		ffi_get_struct_offsets re-layout regression.

   Regression test: ffi_get_struct_offsets laid out its argument again in
   place even when its size was already set.  A union described with the
   manual's recipe (one element, the size of the largest member and the
   largest alignment) lost its size and alignment, so the structs
   containing it came out smaller than the C compiler's and a function
   returning one wrote past a buffer of that size.  */

/* { dg-do run } */
#include "ffitest.h"
#include <stddef.h>

struct test_1
{
  char c;
  float f;
  char c2;
  int i;
};

union test_2
{
  char c[3];
  double d;
};

struct test_3
{
  char tag;
  union test_2 u;
};

int
main (void)
{
  ffi_type test_1_type, test_2_type, test_3_type, char3_type;
  ffi_type *test_1_elements[5], *test_2_elements[2], *test_3_elements[3];
  ffi_type *char3_elements[4];
  size_t test_1_offsets[4], test_2_offsets[1], test_3_offsets[2];
  unsigned short union_alignment;

  /* An ordinary struct: a repeated query gives the same answer and does
     not change the type.  */
  test_1_elements[0] = &ffi_type_schar;
  test_1_elements[1] = &ffi_type_float;
  test_1_elements[2] = &ffi_type_schar;
  test_1_elements[3] = &ffi_type_sint;
  test_1_elements[4] = NULL;

  test_1_type.size = 0;
  test_1_type.alignment = 0;
  test_1_type.type = FFI_TYPE_STRUCT;
  test_1_type.elements = test_1_elements;

  CHECK (ffi_get_struct_offsets (FFI_DEFAULT_ABI, &test_1_type, test_1_offsets)
	 == FFI_OK);
  CHECK (test_1_type.size == sizeof (struct test_1));

  memset (test_1_offsets, 0, sizeof (test_1_offsets));
  CHECK (ffi_get_struct_offsets (FFI_DEFAULT_ABI, &test_1_type, test_1_offsets)
	 == FFI_OK);
  CHECK (test_1_type.size == sizeof (struct test_1));
  CHECK (offsetof (struct test_1, f) == test_1_offsets[1]);
  CHECK (offsetof (struct test_1, c2) == test_1_offsets[2]);
  CHECK (offsetof (struct test_1, i) == test_1_offsets[3]);

  /* A union emulated as in the manual, listing only its char[3] member:
     neither its size nor its alignment can be derived from that element,
     so both must survive the call.  */
  char3_elements[0] = &ffi_type_schar;
  char3_elements[1] = &ffi_type_schar;
  char3_elements[2] = &ffi_type_schar;
  char3_elements[3] = NULL;
  char3_type.size = 0;
  char3_type.alignment = 0;
  char3_type.type = FFI_TYPE_STRUCT;
  char3_type.elements = char3_elements;
  CHECK (ffi_get_struct_offsets (FFI_DEFAULT_ABI, &char3_type, NULL)
	 == FFI_OK);

  union_alignment = offsetof (struct test_3, u);
  test_2_elements[0] = &char3_type;
  test_2_elements[1] = NULL;
  test_2_type.size = sizeof (union test_2);
  test_2_type.alignment = union_alignment;
  test_2_type.type = FFI_TYPE_STRUCT;
  test_2_type.elements = test_2_elements;

  CHECK (ffi_get_struct_offsets (FFI_DEFAULT_ABI, &test_2_type, test_2_offsets)
	 == FFI_OK);
  CHECK (test_2_type.size == sizeof (union test_2));
  CHECK (test_2_type.alignment == union_alignment);
  CHECK (test_2_offsets[0] == 0);

  /* So a struct containing it is laid out like the compiler's.  */
  test_3_elements[0] = &ffi_type_schar;
  test_3_elements[1] = &test_2_type;
  test_3_elements[2] = NULL;
  test_3_type.size = 0;
  test_3_type.alignment = 0;
  test_3_type.type = FFI_TYPE_STRUCT;
  test_3_type.elements = test_3_elements;

  CHECK (ffi_get_struct_offsets (FFI_DEFAULT_ABI, &test_3_type, test_3_offsets)
	 == FFI_OK);
  CHECK (test_3_offsets[1] == offsetof (struct test_3, u));
  CHECK (test_3_type.size == sizeof (struct test_3));

  exit (0);
}
