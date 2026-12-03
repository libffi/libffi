/* Area:		ffi_prep_cif, ffi_get_struct_offsets
   Purpose:		Check that struct nesting is bounded.
   Limitations:		none.
   PR:			none.
   Originator:		initialize_aggregate unbounded recursion.

   Regression test: initialize_aggregate (and ffi_type_contains_vector)
   recursed once per level of struct nesting with no limit, so a chain of
   one-member structs deep enough exhausted the stack instead of returning
   FFI_BAD_TYPEDEF.  A chain within the limit must keep working.  */

/* { dg-do run { target { ! cris-*-* } } } */
#include "ffitest.h"

#define SHALLOW 100
#define DEEP 1000

/* Build TYPES[0] = { TYPES[1] }, ..., TYPES[N - 1] = { uint8 }, none of
   them laid out yet.  */
static void
build_chain (ffi_type *types, ffi_type **members, int n)
{
  int i;

  for (i = 0; i < n; i++)
    {
      types[i].size = 0;
      types[i].alignment = 0;
      types[i].type = FFI_TYPE_STRUCT;
      types[i].elements = &members[2 * i];
      members[2 * i] = i + 1 < n ? &types[i + 1] : &ffi_type_uint8;
      members[2 * i + 1] = NULL;
    }
}

int
main (void)
{
  ffi_type *types = malloc (DEEP * sizeof (ffi_type));
  ffi_type **members = malloc (2 * DEEP * sizeof (ffi_type *));
  ffi_type *arg_types[1];
  ffi_cif cif;
  size_t offset;

  CHECK (types != NULL && members != NULL);

  /* Within the limit: laid out as before.  */
  build_chain (types, members, SHALLOW);
  arg_types[0] = &types[0];
  CHECK (ffi_prep_cif (&cif, ABI_NUM, 1, &ffi_type_uint8, arg_types)
	 == FFI_OK);
  CHECK (types[0].size == 1);

  /* Too deep: rejected, by both entry points.  */
  build_chain (types, members, DEEP);
  arg_types[0] = &types[0];
  CHECK (ffi_prep_cif (&cif, ABI_NUM, 1, &ffi_type_uint8, arg_types)
	 == FFI_BAD_TYPEDEF);

  build_chain (types, members, DEEP);
  CHECK (ffi_get_struct_offsets (FFI_DEFAULT_ABI, &types[0], &offset)
	 == FFI_BAD_TYPEDEF);

  free (types);
  free (members);
  exit (0);
}
