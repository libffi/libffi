/* Area:	ffi_call, closure_call
   Purpose:	Check small structs returned by value whose members are not
		register sized, and a struct wrapping one double.
   Limitations:	x86 only.
   PR:		none.  */

/* { dg-do run } */
#include "ffitest.h"

#if defined(__i386__) || defined(__x86_64__)

/* A 4- or 8-byte struct that contains a 3- or 6-byte member is returned
   in memory on the i386 targets that otherwise return a struct of that
   size in registers (Darwin, the BSDs, MinGW); a struct whose only member
   is a double is returned like the double.  */

typedef struct
{
  unsigned char r, g, b;
} rgb_struct;

typedef struct
{
  rgb_struct colour;
  unsigned char alpha;
} pixel_struct;

typedef struct
{
  unsigned char o[6];
} mac_struct;

typedef struct
{
  mac_struct mac;
  unsigned short vlan;
} tagged_struct;

typedef struct
{
  double d;
} double_struct;

#if defined(__i386__) && !defined(_MSC_VER)
/* The extra alignment makes this struct larger than its only member, and
   it is returned in memory.  */
typedef struct
{
  double d;
} __attribute__ ((aligned (16))) aligned_struct;

static aligned_struct ABI_ATTR
f_aligned (unsigned a, unsigned b)
{
  aligned_struct d;

  d.d = (double) a + b;
  return d;
}

#if FFI_CLOSURES
static void
cls_aligned (ffi_cif *cif __UNUSED__, void *resp, void **args,
	     void *userdata __UNUSED__)
{
  ((double_struct *) resp)->d = f_aligned (*(unsigned *) args[0],
					   *(unsigned *) args[1]).d;
}
#endif
#endif

static pixel_struct ABI_ATTR
f_pixel (unsigned rgb, unsigned alpha)
{
  pixel_struct p;

  p.colour.r = rgb;
  p.colour.g = rgb >> 8;
  p.colour.b = rgb >> 16;
  p.alpha = alpha;
  return p;
}

static tagged_struct ABI_ATTR
f_tagged (unsigned lo, unsigned hi)
{
  tagged_struct t;
  int i;

  for (i = 0; i < 4; i++)
    t.mac.o[i] = lo >> (8 * i);
  t.mac.o[4] = hi;
  t.mac.o[5] = hi >> 8;
  t.vlan = hi >> 16;
  return t;
}

static double_struct ABI_ATTR
f_double (unsigned a, unsigned b)
{
  double_struct d;

  d.d = (double) a + b;
  return d;
}

#if FFI_CLOSURES
static void
cls_pixel (ffi_cif *cif __UNUSED__, void *resp, void **args,
	   void *userdata __UNUSED__)
{
  *(pixel_struct *) resp = f_pixel (*(unsigned *) args[0],
				    *(unsigned *) args[1]);
}

static void
cls_tagged (ffi_cif *cif __UNUSED__, void *resp, void **args,
	    void *userdata __UNUSED__)
{
  *(tagged_struct *) resp = f_tagged (*(unsigned *) args[0],
				      *(unsigned *) args[1]);
}

static void
cls_double (ffi_cif *cif __UNUSED__, void *resp, void **args,
	    void *userdata __UNUSED__)
{
  *(double_struct *) resp = f_double (*(unsigned *) args[0],
				      *(unsigned *) args[1]);
}
#endif

int
main (void)
{
  ffi_cif cif;
  ffi_type rgb_type, pixel_type, mac_type, tagged_type, double_type;
  ffi_type *rgb_elements[4], *pixel_elements[3], *mac_elements[7];
  ffi_type *tagged_elements[3], *double_elements[2];
  ffi_type *types[2];
  void *values[2];
#if FFI_CLOSURES
  ffi_closure *pcl;
  void *code;
#endif
  unsigned a = 0x11223344, b = 0x55667788;
  pixel_struct pixel;
  tagged_struct tagged;
  double_struct dbl;
  int i;

  rgb_elements[0] = &ffi_type_uchar;
  rgb_elements[1] = &ffi_type_uchar;
  rgb_elements[2] = &ffi_type_uchar;
  rgb_elements[3] = NULL;
  rgb_type.size = 0;
  rgb_type.alignment = 0;
  rgb_type.type = FFI_TYPE_STRUCT;
  rgb_type.elements = rgb_elements;

  pixel_elements[0] = &rgb_type;
  pixel_elements[1] = &ffi_type_uchar;
  pixel_elements[2] = NULL;
  pixel_type.size = 0;
  pixel_type.alignment = 0;
  pixel_type.type = FFI_TYPE_STRUCT;
  pixel_type.elements = pixel_elements;

  for (i = 0; i < 6; i++)
    mac_elements[i] = &ffi_type_uchar;
  mac_elements[6] = NULL;
  mac_type.size = 0;
  mac_type.alignment = 0;
  mac_type.type = FFI_TYPE_STRUCT;
  mac_type.elements = mac_elements;

  tagged_elements[0] = &mac_type;
  tagged_elements[1] = &ffi_type_ushort;
  tagged_elements[2] = NULL;
  tagged_type.size = 0;
  tagged_type.alignment = 0;
  tagged_type.type = FFI_TYPE_STRUCT;
  tagged_type.elements = tagged_elements;

  double_elements[0] = &ffi_type_double;
  double_elements[1] = NULL;
  double_type.size = 0;
  double_type.alignment = 0;
  double_type.type = FFI_TYPE_STRUCT;
  double_type.elements = double_elements;

  types[0] = &ffi_type_uint;
  types[1] = &ffi_type_uint;
  values[0] = &a;
  values[1] = &b;

  CHECK (ffi_prep_cif (&cif, ABI_NUM, 2, &pixel_type, types) == FFI_OK);
  memset (&pixel, 0, sizeof pixel);
  ffi_call (&cif, FFI_FN (f_pixel), &pixel, values);
  printf ("pixel: %x %x %x %x\n", pixel.colour.r, pixel.colour.g,
	  pixel.colour.b, pixel.alpha);
  CHECK (pixel.colour.r == 0x44 && pixel.colour.g == 0x33
	 && pixel.colour.b == 0x22 && pixel.alpha == 0x88);

#if FFI_CLOSURES
  pcl = ffi_closure_alloc (sizeof (ffi_closure), &code);
  CHECK (pcl != NULL);
  CHECK (ffi_prep_closure_loc (pcl, &cif, cls_pixel, NULL, code) == FFI_OK);
  pixel = ((pixel_struct (ABI_ATTR *) (unsigned, unsigned)) code) (a, b);
  printf ("closure pixel: %x %x %x %x\n", pixel.colour.r, pixel.colour.g,
	  pixel.colour.b, pixel.alpha);
  CHECK (pixel.colour.r == 0x44 && pixel.colour.g == 0x33
	 && pixel.colour.b == 0x22 && pixel.alpha == 0x88);
  ffi_closure_free (pcl);
#endif

  CHECK (ffi_prep_cif (&cif, ABI_NUM, 2, &tagged_type, types) == FFI_OK);
  memset (&tagged, 0, sizeof tagged);
  ffi_call (&cif, FFI_FN (f_tagged), &tagged, values);
  printf ("tagged: %x %x %x %x %x %x %x\n", tagged.mac.o[0], tagged.mac.o[1],
	  tagged.mac.o[2], tagged.mac.o[3], tagged.mac.o[4], tagged.mac.o[5],
	  tagged.vlan);
  CHECK (tagged.mac.o[0] == 0x44 && tagged.mac.o[1] == 0x33
	 && tagged.mac.o[2] == 0x22 && tagged.mac.o[3] == 0x11
	 && tagged.mac.o[4] == 0x88 && tagged.mac.o[5] == 0x77
	 && tagged.vlan == 0x5566);

#if FFI_CLOSURES
  pcl = ffi_closure_alloc (sizeof (ffi_closure), &code);
  CHECK (pcl != NULL);
  CHECK (ffi_prep_closure_loc (pcl, &cif, cls_tagged, NULL, code) == FFI_OK);
  tagged = ((tagged_struct (ABI_ATTR *) (unsigned, unsigned)) code) (a, b);
  printf ("closure tagged: %x %x %x %x %x %x %x\n", tagged.mac.o[0],
	  tagged.mac.o[1], tagged.mac.o[2], tagged.mac.o[3], tagged.mac.o[4],
	  tagged.mac.o[5], tagged.vlan);
  CHECK (tagged.mac.o[0] == 0x44 && tagged.mac.o[1] == 0x33
	 && tagged.mac.o[2] == 0x22 && tagged.mac.o[3] == 0x11
	 && tagged.mac.o[4] == 0x88 && tagged.mac.o[5] == 0x77
	 && tagged.vlan == 0x5566);
  ffi_closure_free (pcl);
#endif

  CHECK (ffi_prep_cif (&cif, ABI_NUM, 2, &double_type, types) == FFI_OK);
  /* Repeat the call so that a result left on the x87 stack overflows it.  */
  for (i = 0; i < 10; i++)
    {
      dbl.d = 0;
      ffi_call (&cif, FFI_FN (f_double), &dbl, values);
      CHECK_DOUBLE_EQ (dbl.d, (double) a + b);
    }
  printf ("double: %g\n", dbl.d);

#if FFI_CLOSURES
  pcl = ffi_closure_alloc (sizeof (ffi_closure), &code);
  CHECK (pcl != NULL);
  CHECK (ffi_prep_closure_loc (pcl, &cif, cls_double, NULL, code) == FFI_OK);
  dbl = ((double_struct (ABI_ATTR *) (unsigned, unsigned)) code) (a, b);
  printf ("closure double: %g\n", dbl.d);
  CHECK_DOUBLE_EQ (dbl.d, (double) a + b);
  ffi_closure_free (pcl);
#endif

#if defined(__i386__) && !defined(_MSC_VER)
  {
    aligned_struct al;

    double_type.size = sizeof (aligned_struct);
    double_type.alignment = 16;
    CHECK (ffi_prep_cif (&cif, ABI_NUM, 2, &double_type, types) == FFI_OK);
    al.d = 0;
    ffi_call (&cif, FFI_FN (f_aligned), &al, values);
    printf ("aligned: %g\n", al.d);
    CHECK_DOUBLE_EQ (al.d, (double) a + b);

#if FFI_CLOSURES
    pcl = ffi_closure_alloc (sizeof (ffi_closure), &code);
    CHECK (pcl != NULL);
    CHECK (ffi_prep_closure_loc (pcl, &cif, cls_aligned, NULL, code)
	   == FFI_OK);
    al = ((aligned_struct (ABI_ATTR *) (unsigned, unsigned)) code) (a, b);
    printf ("closure aligned: %g\n", al.d);
    CHECK_DOUBLE_EQ (al.d, (double) a + b);
    ffi_closure_free (pcl);
#endif
  }
#endif

  exit (0);
}

#else
int main (void) { return 0; }
#endif
