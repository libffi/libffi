/* -----------------------------------------------------------------------
   ffi_wasi.c - Copyright (c) 2026  Yousef AbuHashem

   WebAssembly Foreign Function Interface without JavaScript (wasm32-wasi)

   Permission is hereby granted, free of charge, to any person obtaining
   a copy of this software and associated documentation files (the
   ``Software''), to deal in the Software without restriction, including
   without limitation the rights to use, copy, modify, merge, publish,
   distribute, sublicense, and/or sell copies of the Software, and to
   permit persons to whom the Software is furnished to do so, subject to
   the following conditions:

   The above copyright notice and this permission notice shall be included
   in all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED ``AS IS'', WITHOUT WARRANTY OF ANY KIND,
   EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
   NONINFRINGEMENT.  IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
   HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
   WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
   OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
   DEALINGS IN THE SOFTWARE.
   ----------------------------------------------------------------------- */

/* WebAssembly code can only call a function whose signature is known when the
   module is compiled, so a call with a signature built at run time needs code
   that does not exist yet.  The Emscripten port (ffi.c) makes that code in
   JavaScript.  Here the embedder, the program that instantiates the module,
   makes it: for each signature it compiles a module of one function and puts
   that function in the program's function table.  The module imports four
   functions from "env":

     __wasm_ffi_caller(signature)
       Returns the address of a function
       `void call(void (*fn)(void), void *values, void *result)` which loads
       the parameters from `values`, calls `fn` with them and stores what it
       returns at `result`.  Returns NULL if the engine refuses the signature
       (engines accept at most 1000 parameters).
     __wasm_ffi_closure_alloc()
       Reserves an entry of the function table and returns its index, which
       is the closure's function address.
     __wasm_ffi_closure_prepare(code, signature, enter, data)
       Makes `code` a function of that signature which stores its parameters
       in consecutive slots on the stack and calls
       `enter(values, result, data)`, then returns what `enter` stored at
       `result`.  Returns 0 if it cannot, 1 otherwise.
     __wasm_ffi_closure_free(code)
       Releases an address from __wasm_ffi_closure_alloc.

   A signature is text: one letter per WebAssembly parameter, a colon, then
   the result's letter if there is one.  `i` is i32, `I` i64, `f` f32 and `d`
   f64, so `int f(double, long long)` is "dI:i".  Every value has a slot of 8
   bytes, in order, and `result` points to one such slot.

   The embedder needs the program's memory, function table (which it grows)
   and stack pointer.  A statically linked program exports them when linked
   with -Wl,--export-table,--growable-table,--export=__stack_pointer.
   testsuite/wasi/ffi-host.mjs implements the four functions for JavaScript
   engines.

   Types are passed as clang passes them (the "basic C ABI"): a struct with one
   scalar member travels as that scalar; any other struct, and a complex
   number, as a pointer to a copy, and is returned through a pointer passed
   first; a long double is two i64, and is returned through a pointer; variadic
   arguments are written to memory and passed as one last pointer.  */


#include <ffi.h>
#include <ffi_common.h>
#include <stdint.h>
#include <stdlib.h>

#define IMPORT(name) __attribute__((import_module("env"), import_name(#name))) name

typedef void (*caller)(void (*)(void), void *, void *);
extern caller IMPORT(__wasm_ffi_caller)(const char *signature);
extern void *IMPORT(__wasm_ffi_closure_alloc)(void);
extern int IMPORT(__wasm_ffi_closure_prepare)(void *code, const char *signature,
                                              void (*enter)(void *, void *, void *), void *data);
extern void IMPORT(__wasm_ffi_closure_free)(void *code);

/* How a value travels: 'i', 'I', 'f' or 'd' as that WebAssembly type, 'q' as
   two i64 (long double), 'p' as a pointer to it, 'v' not at all. */
static char kind(const ffi_type *type)
{
  /* As in clang, the member must fill the struct: a union or an array is
     often described as a larger struct with one member.  */
  while (type->type == FFI_TYPE_STRUCT && type->elements[0] && !type->elements[1]
         && type->elements[0]->size == type->size)
    type = type->elements[0];
  switch (type->type) {
    case FFI_TYPE_VOID: return 'v';
    case FFI_TYPE_FLOAT: return 'f';
    case FFI_TYPE_DOUBLE: return 'd';
    case FFI_TYPE_UINT64:
    case FFI_TYPE_SINT64: return 'I';
    case FFI_TYPE_LONGDOUBLE: return 'q';
    case FFI_TYPE_STRUCT:
    case FFI_TYPE_COMPLEX: return 'p';
    default: return 'i';
  }
}

static size_t size_of(char kind)
{
  return kind == 'v' ? 0 : kind == 'q' ? 16 : kind == 'I' || kind == 'd' ? 8 : 4;
}

static int in_memory(char kind) { return kind == 'p' || kind == 'q'; }

/* Needs room for two letters per argument and four more. */
static void signature(const ffi_cif *cif, char *text)
{
  char result = kind(cif->rtype);
  if (in_memory(result))
    *text++ = 'i';
  for (unsigned i = 0; i < cif->nfixedargs; i++) {
    char argument = kind(cif->arg_types[i]);
    if (argument == 'q')
      *text++ = 'I', *text++ = 'I';
    else if (argument != 'v')
      *text++ = argument == 'p' ? 'i' : argument;
  }
  if (cif->nfixedargs < cif->nargs || cif->flags)
    *text++ = 'i';
  *text++ = ':';
  if (!in_memory(result) && result != 'v')
    *text++ = result;
  *text = 0;
}

static ffi_status prepare(ffi_cif *cif, unsigned nfixedargs, unsigned variadic)
{
  char text[2 * cif->nargs + 4];
  cif->nfixedargs = nfixedargs;
  cif->flags = variadic;
  signature(cif, text);
  cif->call = __wasm_ffi_caller(text);
  return cif->call ? FFI_OK : FFI_BAD_TYPEDEF;
}

ffi_status FFI_HIDDEN ffi_prep_cif_machdep(ffi_cif *cif)
{
  return prepare(cif, cif->nargs, 0);
}

ffi_status FFI_HIDDEN ffi_prep_cif_machdep_var(ffi_cif *cif, unsigned nfixedargs, unsigned ntotalargs)
{
  (void) ntotalargs;
  return prepare(cif, nfixedargs, 1);
}

/* Writes a value at `to` as it is passed and returns its size there.
   `copies` is where the next value passed by pointer is copied to. */
static size_t lower(char *to, const ffi_type *type, void *value, char **copies)
{
  char how = kind(type);
  if (how == 'p') {
    memcpy(*copies, value, type->size);
    memcpy(to, copies, sizeof *copies);
    *copies += FFI_ALIGN(type->size, 16);
  } else if (how == 'i' && type->size < 4) {
    /* Integers shorter than an i32 are passed extended to one. */
    int32_t wide = type->type == FFI_TYPE_SINT8    ? *(int8_t *) value
                   : type->type == FFI_TYPE_SINT16 ? *(int16_t *) value
                   : type->size == 1               ? *(uint8_t *) value
                                                   : *(uint16_t *) value;
    memcpy(to, &wide, 4);
  } else {
    memcpy(to, value, size_of(how));
  }
  return size_of(how);
}

void ffi_call(ffi_cif *cif, void (*fn)(void), void *rvalue, void **avalue)
{
  char result = kind(cif->rtype);
  size_t copied = 0;
  for (unsigned i = 0; i < cif->nargs; i++)
    if (kind(cif->arg_types[i]) == 'p')
      copied += FFI_ALIGN(cif->arg_types[i]->size, 16);
  char *copies = alloca(copied);
  char *variadic = alloca(16 * (cif->nargs - cif->nfixedargs + 1));
  uint64_t values[2 * cif->nargs + 2], returned = 0;
  char *to = (char *) values;

  if (in_memory(result)) {
    if (!rvalue)
      rvalue = alloca(cif->rtype->size);
    memcpy(to, &rvalue, sizeof rvalue);
    to += 8;
  }
  for (unsigned i = 0; i < cif->nfixedargs; i++)
    to += FFI_ALIGN(lower(to, cif->arg_types[i], avalue[i], &copies), 8);
  if (cif->nfixedargs < cif->nargs || cif->flags) {
    /* Each variadic argument is aligned to its own size. */
    char *next = variadic;
    memcpy(to, &variadic, sizeof variadic);
    for (unsigned i = cif->nfixedargs; i < cif->nargs; i++) {
      size_t size = size_of(kind(cif->arg_types[i]));
      next = (char *) FFI_ALIGN((uintptr_t) next, size ? size : 1);
      next += lower(next, cif->arg_types[i], avalue[i], &copies);
    }
  }

  cif->call(fn, values, &returned);
  if (rvalue && !in_memory(result))
    memcpy(rvalue, &returned,
           cif->rtype->type == FFI_TYPE_STRUCT ? cif->rtype->size : size_of(result));
}

/* What a closure's code calls: hands the stored arguments to the closure's function. */
static void enter(void *values, void *result, void *data)
{
  ffi_closure *closure = data;
  ffi_cif *cif = closure->cif;
  char returns = kind(cif->rtype);
  char *from = values;
  void *avalue[cif->nargs + 1];
  uint64_t returned = 0;
  void *rvalue = &returned;

  if (in_memory(returns)) {
    memcpy(&rvalue, from, sizeof rvalue);
    from += 8;
  }
  for (unsigned i = 0; i < cif->nargs; i++) {
    char how = kind(cif->arg_types[i]);
    size_t size = size_of(how);
    /* The last slot points to the variadic arguments, laid out as in ffi_call. */
    if (i == cif->nfixedargs)
      from = *(char **) from;
    if (i >= cif->nfixedargs)
      from = (char *) FFI_ALIGN((uintptr_t) from, size ? size : 1);
    avalue[i] = from;
    if (how == 'p')
      memcpy(&avalue[i], from, sizeof avalue[i]);
    from += i < cif->nfixedargs ? FFI_ALIGN(size, 8) : size;
  }
  closure->fun(cif, rvalue, avalue, closure->user_data);
  memcpy(result, &returned, sizeof returned);
}

void *ffi_closure_alloc(size_t size, void **code)
{
  ffi_closure *closure = malloc(size);
  if (closure)
    *code = closure->ftramp = __wasm_ffi_closure_alloc();
  return closure;
}

void ffi_closure_free(void *closure)
{
  __wasm_ffi_closure_free(((ffi_closure *) closure)->ftramp);
  free(closure);
}

ffi_status ffi_prep_closure_loc(ffi_closure *closure, ffi_cif *cif,
                                void (*fun)(ffi_cif *, void *, void **, void *),
                                void *user_data, void *codeloc)
{
  if (cif->abi != FFI_WASM32)
    return FFI_BAD_ABI;
  char text[2 * cif->nargs + 4];
  signature(cif, text);
  closure->cif = cif;
  closure->fun = fun;
  closure->user_data = user_data;
  return __wasm_ffi_closure_prepare(codeloc, text, enter, closure) ? FFI_OK : FFI_BAD_TYPEDEF;
}
