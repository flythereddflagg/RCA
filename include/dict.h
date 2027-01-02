#ifndef __DICT_H__
#define __DICT_H__
#include "dbg.h"
#include "lstring.h"
typedef struct DictData *Dict;
typedef union DynValueData DynValue;
typedef enum DynTypeData DynType;
typedef struct ValArrayData *ValArray;
#include "valarray.h"
#include <stdlib.h>
#include <string.h>
#define INITAL_DICT_SIZE 2
#define DICT_KEY_LENGTH 32
#define YAML_PATH_FORMAT "/%31[A-Z_a-z][%d]%n"
#define HASHPRIME 31
#define NO_NEXT -1
#define INVALID_INDEX -43

#define dynval(T, V)                                                           \
    (DynValue) { .T = V }
#define EMPTYVAL                                                               \
    (DynValue) { ._obj_ = NULL }

enum DynTypeData { NONE, DICT, ARR, STR, INT, FLOAT, BOOL, OBJ };
union DynValueData {
    Dict _dict_;
    ValArray _arr_;
    Lstring _str_;
    int _int_;
    float _float_;
    bool _bool_;
    void *_obj_;
    // NULL none;
};
struct DictData {
    size_t size;
    Lstring *keys;
    DynType *types;
    DynValue *vals;
    size_t *next;
};
void Dict_print(Dict dict);
Dict Dict_delete(Dict dict);
int Dict_hash(const Lstring key);
int Dict_get_index(const Dict dict, const Lstring key);
int Dict_set(Dict dict, char *cstring, DynType type, DynValue val);
int Dict_blind_set(Dict dict, Lstring key, DynType type, DynValue val);
int Dict_delkey(Dict dict, char *cstring);
DynValue Dict_get(Dict dict, char *cstring, DynValue _default);
bool Dict_key_in(Dict dict, char *key);
int Dict_merge(Dict dict, Dict new_dict);
int Dict_clear(Dict dict);
void Dict_print(Dict dict);
void Dict_debug_print(Dict dict);
Dict Dict_new();
Dict Dict_copy(Dict dict);
Dict Dict_delete(Dict dict);
error_int Dict_expand(Dict dict);
void *Dict_get_obj(Dict dict, char *cstring);
int test_dict();

#endif
