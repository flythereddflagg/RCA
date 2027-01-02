#ifndef __VALARRAY_H__
#define __VALARRAY_H__
#include "dbg.h"
#include "dict.h"
#include "lstring.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#define INITAL_ARR_SIZE 2

struct ValArrayData {
    size_t size;
    int length;
    DynValue *vals;
    DynType *types;
};
ValArray ValArray_new();
ValArray ValArray_delete(ValArray arr);
DynValue ValArray_get_at(ValArray arr, int index);
DynType ValArray_type_at(ValArray arr, int index);
error_int ValArray_set_at(ValArray arr, int index, DynType type, DynValue val);
error_int ValArray_append(ValArray arr, DynType type, DynValue val);
error_int ValArray_insert(ValArray arr, int index, DynType type, DynValue val);
DynValue ValArray_remove(ValArray arr, int index);
bool ValArray_has_string(ValArray arr, char *cstring);
error_int ValArray_extend(ValArray arr1, ValArray arr2);
void ValArray_print(ValArray arr);
ValArray ValArray_copy(ValArray arr);
error_int ValArray_expand(ValArray arr);
#endif
