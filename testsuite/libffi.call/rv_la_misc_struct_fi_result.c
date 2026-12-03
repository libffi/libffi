/* Area:        ffi_call
   Purpose:     Check that returning struct { float; int32_t; } does not
		write past the result object.
   Limitations: none.  */

/* { dg-do run } */
#include "ffitest.h"

typedef struct { float gain; int32_t offset; } fi;

static fi
get_fi (void)
{
  fi r = { 1.5f, -3 };
  return r;
}

int
main (void)
{
  ffi_cif cif;
  ffi_type fi_type;
  ffi_type *fi_elements[3] = { &ffi_type_float, &ffi_type_sint32, NULL };
  /* The result is stored in table[0]; table[1] must stay untouched.  */
  fi table[2];

  fi_type.size = 0;
  fi_type.alignment = 0;
  fi_type.type = FFI_TYPE_STRUCT;
  fi_type.elements = fi_elements;

  CHECK (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, 0, &fi_type, NULL) == FFI_OK);
  CHECK (fi_type.size == sizeof (fi));

  table[0].gain = 0.0f;
  table[0].offset = 0;
  table[1].gain = 2.5f;
  table[1].offset = 7;

  ffi_call (&cif, FFI_FN (get_fi), &table[0], NULL);

  CHECK (table[0].gain == 1.5f && table[0].offset == -3);
  CHECK (table[1].gain == 2.5f && table[1].offset == 7);

  exit (0);
}
