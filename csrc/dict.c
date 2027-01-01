#include "dict.h"

int Dict_hash(const Lstring key) {
    check(key.cstring && key.cstring[0], "invalid key to hash %s", key.cstring);
    char hash = 0;
    int i = 0;
    for (i = 0; i < key.length; i++) {
        hash = hash ^ key.cstring[i];
    }
    return (int)hash;
error:
    return -1;
}

int Dict_get_index(const Dict dict, const Lstring key) {
    // TODO reimplement this more simply
    check(dict, "invalid dict supplied");
    check(key.cstring && key.cstring[0], "invalid key '%s' supplied",
          key.cstring);
    int hash_i = Dict_hash(key) % dict->size, index = 0, i = 0;
    // debug("%d", hash_i);

    // if the key at that index is not empty follow the linked list to the end
    while (dict->next[hash_i] != NO_NEXT) {
        if (Lstring_equal(key, dict->keys[hash_i]))
            return hash_i;
        hash_i = dict->next[hash_i];
    }
    // debug("%d", hash_i);

    // now we have the end of the current hash list
    // so we increment by 1 until we either find an empty slot or the given key
    index = hash_i;

    for (i = 0; i < dict->size; i++) {
        if (Lstring_equal(key, dict->keys[hash_i]) ||
            !dict->keys[index].cstring)
            break;
        index++;
        // wrap around
        if (index >= dict->size)
            index = index % dict->size;
    }
    // check(i < dict->size, "Dict is full");
    if (i >= dict->size) {
        check(!Dict_expand(dict), "Dict expansion failed");
        return Dict_get_index(dict, key);
    }
    // then if we needed to find another slot, we link to it in the previous one
    if (hash_i != index)
        dict->next[hash_i] = index;

    check(index >= 0 && index < dict->size, "invalid index '%d' detected",
          index);

    return index;
error:
    return -1;
}

error_int Dict_expand(Dict dict) {
    check(dict, "dict is NULL");
    // debug("attempting DICT expansion from %lu to %lu", dict->size,
    //       dict->size * 2);
    Lstring *keys = dict->keys;
    DynType *types = dict->types;
    DynValue *vals = dict->vals;
    size_t *next = dict->next;
    size_t size = dict->size;

    dict->size *= 2;
    dict->keys = (Lstring *)malloc(sizeof(Lstring) * dict->size);
    check_mem(dict->keys);
    dict->types = (DynType *)malloc(sizeof(DynType) * dict->size);
    check_mem(dict->types);
    dict->vals = (DynValue *)malloc(sizeof(DynValue) * dict->size);
    check_mem(dict->vals);
    dict->next = (size_t *)malloc(sizeof(size_t) * dict->size);
    check_mem(dict->next);

    for (size_t i = 0; i < dict->size; i++) {
        dict->keys[i] = LSTRING_NULL;
        dict->types[i] = NONE;
        dict->vals[i] = EMPTYVAL;
        dict->next[i] = NO_NEXT;
    }
    for (size_t i = 0; i < size; i++) {
        if (!keys[i].cstring) {
            continue;
        }
        check(!Dict_blind_set(dict, keys[i].cstring, types[i], vals[i]),
              "expansion set error for '%s'", keys[i].cstring);
        keys[i] = Lstring_delete(keys[i]);
    }
    free(keys);
    free(types);
    free(vals);
    free(next);

    return 0;
error:
    return -1;
}

error_int Dict_set(Dict dict, char *cstring, DynType type, DynValue val) {
    check(dict, "invalid dict supplied");
    check(cstring && cstring[0], "invalid key supplied: '%s'", cstring);
    Lstring key = Lstring_new(cstring);
    int index = Dict_get_index(dict, key);
    check(index >= 0 && index < dict->size, "Index error '%d'", index);

    dict->keys[index] = Lstring_delete(dict->keys[index]);
    // if a substruct exists, delete it
    if (dict->types[index] == DICT)
        dict->vals[index]._dict_ = Dict_delete(dict->vals[index]._dict_);
    else if (dict->types[index] == ARR)
        dict->vals[index]._arr_ = ValArray_delete(dict->vals[index]._arr_);
    else if (dict->types[index] == STR)
        dict->vals[index]._str_ = Lstring_delete(dict->vals[index]._str_);
    // then put in the new one
    dict->keys[index] = key;
    dict->types[index] = type;
    dict->vals[index] = val;
    return 0;
error:
    return -1;
}

error_int Dict_blind_set(Dict dict, char *cstring, DynType type, DynValue val) {
    /* like Dict_set but it does not delete substructs */
    check(dict, "invalid dict supplied");
    check(cstring && cstring[0], "invalid key supplied: '%s'", cstring);
    Lstring key = Lstring_new(cstring);
    int index = Dict_get_index(dict, key);
    check(index >= 0 && index < dict->size, "Index error '%d'", index);

    dict->keys[index] = Lstring_delete(dict->keys[index]);
    // overwrite substructs and values indiscriminantly
    dict->keys[index] = key;
    dict->types[index] = type;
    dict->vals[index] = val;
    return 0;
error:
    return -1;
}

error_int Dict_delkey(Dict dict, char *cstring) {
    check(dict, "invalid dict supplied");
    check(cstring && cstring[0], "invalid key '%s' supplied", cstring);
    Lstring key = to_Lstring(cstring);
    int prev = Dict_hash(key) % dict->size, index = prev;
    // if keys do not match follow the linked list and error if we reach the end
    while (!dict->keys[index].cstring ||
           Lstring_equal(key, dict->keys[index])) {
        check(dict->next[index] != NO_NEXT, "'" LSTRING_FMT "' Key not found",
              Lstring_format(key));
        prev = index;
        index = dict->next[index];
    }

    // we now have the index which we erase saving the 'next' value
    int tmp_next = dict->next[index];
    dict->keys[index] = Lstring_delete(dict->keys[index]);
    dict->next[index] = NO_NEXT;
    // then we set the prev item to be the next
    dict->next[prev] = tmp_next;
    return 0;
error:
    return -1;
}

DynValue Dict_get(Dict dict, char *cstring, DynValue _default) {
    check(dict, "invalid dict supplied");
    check(cstring && cstring[0], "invalid key '%s' supplied", cstring);
    Lstring key = to_Lstring(cstring);
    int index = Dict_get_index(dict, key);
    check_debug(Lstring_equal(dict->keys[index], key),
                "key '" LSTRING_FMT "' not found!", Lstring_format(key));
    return dict->vals[index];

error:
    return _default;
}

DynType Dict_get_type(Dict dict, char *cstring) {
    check(dict, "invalid dict supplied");
    check(cstring && cstring[0], "invalid key '%s' supplied", cstring);
    Lstring key = to_Lstring(cstring);
    int index = Dict_get_index(dict, key);
    check_debug(Lstring_equal(dict->keys[index], key),
                "key '" LSTRING_FMT "' not found!", Lstring_format(key));
    return dict->types[index];

error:
    return NONE;
}

void *Dict_get_obj(Dict dict, char *cstring) {
    void *obj = Dict_get(dict, cstring, EMPTYVAL)._obj_;
    check(obj, "get object failed");
error:
    return obj;
}

bool Dict_key_in(Dict dict, char *key) {
    Lstring key_in = Lstring_new(key);
    check(dict, "dict is NULL");
    check(key, "key is NULL");
    for (int i = 0; i < dict->size; i++) {
        if (Lstring_equal(key_in, dict->keys[i])) {
            key_in = Lstring_delete(key_in);
            return true;
        }
    }

error:
    key_in = Lstring_delete(key_in);
    return false;
}

error_int Dict_sync_with(Dict dict, Dict new_vals) {
    /*
     * overwrites values in 'dict' with those in 'new_vals', it then clears all
     * of 'new_vals' and blind-copies all data from dict into new_vals so that
     * both dicts are "synced"
     */
    check(dict, "dict is null");
    check(new_vals, "new_vals dict is null");
    for (int i = 0; i < new_vals->size; i++) {
        if (!new_vals->keys[i].cstring) {
            continue;
        }
        debug("%s", new_vals->keys[i].cstring);
        check(!Dict_set(dict, new_vals->keys[i].cstring, new_vals->types[i],
                        new_vals->vals[i]),
              "dict update failed on key '%s'", new_vals->keys[i].cstring);
        Lstring_delete(new_vals->keys[i]);
    }
    Dict_clear(new_vals);
    for (int i = 0; i < dict->size; i++) {
        if (!dict->keys[i].cstring) {
            continue;
        }
        debug("%s", new_vals->keys[i].cstring);

        // use blind set to avoid double free issues
        check(!Dict_blind_set(new_vals, dict->keys[i].cstring, dict->types[i],
                              dict->vals[i]),
              "dict update failed on key '%s'", dict->keys[i].cstring);
    }
    return 0;
error:
    return -1;
}

error_int Dict_clear(Dict dict) {
    /*
     * clears dict of values so ownership is relinquished. USE WITH CAUTION
     */
    check(dict, "dict is null");
    for (int i = 0; i < dict->size; i++) {
        dict->keys[i] = LSTRING_NULL;
        dict->types[i] = NONE;
        dict->vals[i] = EMPTYVAL;
        dict->next[i] = NO_NEXT;
    }
    return 0;
error:
    return -1;
}

void Dict_print(Dict dict) {
    check(dict, "NULL dict supplied");
    printf("{");
    bool zero = true;
    for (int i = 0; i < dict->size; i++) {
        if (!dict->keys[i].cstring || !dict->keys[i].cstring[0])
            continue;
        zero = false;
        printf("\"%s\" : ", dict->keys[i].cstring);
        switch (dict->types[i]) {
        case NONE:
            printf("null");
            break;
        case DICT:
            Dict_print(dict->vals[i]._dict_);
            break;
        case ARR:
            ValArray_print(dict->vals[i]._arr_);
            break;
        case STR:
            printf("\"" LSTRING_FMT "\"", Lstring_format(dict->vals[i]._str_));
            break;
        case INT:
            printf("%d", dict->vals[i]._int_);
            break;
        case FLOAT:
            printf("%f", dict->vals[i]._float_);
            break;
        case BOOL:
            printf("%s", dict->vals[i]._bool_ ? "true" : "false");
            break;
        case OBJ:
            printf("%p", dict->vals[i]._obj_);
            break;
        default:
            sentinel("invalid type");
            break;
        }
        printf(", ");
    }
    if (zero)
        printf("}");
    else
        printf("\b\b}");
error:
    return;
}

void Dict_debug_print(Dict dict) {
    check(dict, "NULL dict supplied");
    printf("{ ");
    printf("\n[ind]        key |  type                  val | next\n");
    printf("----------------------------------------------------\n");

    for (int i = 0; i < dict->size; i++) {
        if (!dict->keys[i].cstring || !dict->keys[i].cstring[0])
            continue;
        printf("[%3d] %10s | ", i, dict->keys[i].cstring);
        switch (dict->types[i]) {
        case NONE:
            printf(" none %20s", "null");
            break;
        case DICT:
            printf(" dict ");
            Dict_print(dict->vals[i]._dict_);
            break;
        case ARR:
            printf("  arr ");
            ValArray_print(dict->vals[i]._arr_);
            break;
        case STR:
            // TODO fix padding
            /*
            The "%*.*s" can be placed before OR after your "%s", depending
            desire for LEFT or RIGHT padding.
            https://stackoverflow.com/questions/276827/string-padding-in-c
             */

            printf("  str \"%-19.*s\"", Lstring_format(dict->vals[i]._str_));
            break;
        case INT:
            printf("  int %20d", dict->vals[i]._int_);
            break;
        case FLOAT:
            printf("float %20f", dict->vals[i]._float_);
            break;
        case BOOL:
            printf(" bool %20s", dict->vals[i]._bool_ ? "true" : "false");
            break;
        case OBJ:
            printf("  obj %20p", dict->vals[i]._obj_);
            break;
        default:
            sentinel("invalid type") break;
        }
        if (dict->next[i] == NO_NEXT)
            printf(" | null\n");
        else
            printf(" | %lu\n", dict->next[i]);
    }
    printf("\n}");
error:
    return;
}

Dict Dict_new() {
    Dict dict = (Dict)malloc(sizeof(struct DictData));
    check_mem(dict);
    dict->size = INITAL_DICT_SIZE;
    dict->keys = (Lstring *)malloc(sizeof(Lstring) * dict->size);
    check_mem(dict->keys);
    dict->types = (DynType *)malloc(sizeof(DynType) * dict->size);
    check_mem(dict->types);
    dict->vals = (DynValue *)malloc(sizeof(DynValue) * dict->size);
    check_mem(dict->vals);
    dict->next = (size_t *)malloc(sizeof(size_t) * dict->size);
    check_mem(dict->next);

    for (int i = 0; i < dict->size; i++) {
        dict->keys[i] = LSTRING_NULL;
        dict->types[i] = NONE;
        dict->vals[i] = EMPTYVAL;
        dict->next[i] = NO_NEXT;
    }
    return dict;
error:
    return NULL;
}
ValArray ValArray_copy(ValArray arr);

Dict Dict_copy(Dict dict) {
    Dict copy = Dict_new();
    check(dict, "dict to copy is NULL");
    check(copy, "Dict copy failed.");
    char *key;
    DynValue val;
    for (int i = 0; i < dict->size; i++) {
        if (!dict->keys[i].cstring || !dict->keys[i].cstring[0])
            continue;
        key = dict->keys[i].cstring;
        val = dict->vals[i];
        switch (dict->types[i]) {
        case NONE:
            Dict_set(copy, key, NONE, dynval(_obj_, NULL));
            break;
        case DICT:
            Dict_set(copy, key, DICT, dynval(_dict_, Dict_copy(val._dict_)));
            Dict_set(copy, key, ARR, dynval(_arr_, ValArray_copy(val._arr_)));
            break;
        case ARR:
            Dict_set(copy, key, ARR, dynval(_arr_, ValArray_copy(val._arr_)));
            break;
        case STR:
            Dict_set(copy, key, STR,
                     dynval(_str_, Lstring_new(val._str_.cstring)));
            break;
        case INT:
            Dict_set(copy, key, INT, val);
            break;
        case FLOAT:
            Dict_set(copy, key, FLOAT, val);
            break;
        case BOOL:
            Dict_set(copy, key, BOOL, val);
            break;
        case OBJ:
            Dict_set(copy, key, OBJ, val);
            break;
        default:
            sentinel("invalid type") break;
        }
    }
error:
    return copy;
}

Dict Dict_delete(Dict dict) {
    // // then clear and delete the new dict to transfer ownership of the items
    // check(!Dict_clear(new_yaml_dict), "yaml clear failed");
    // new_yaml_dict = Dict_delete(new_yaml_dict);
    if (dict) {
        for (int i = 0; i < dict->size; i++) {
            dict->keys[i] = Lstring_delete(dict->keys[i]);
            if (dict->types[i] == DICT)
                dict->vals[i]._dict_ = Dict_delete(dict->vals[i]._dict_);
            else if (dict->types[i] == ARR)
                dict->vals[i]._arr_ = ValArray_delete(dict->vals[i]._arr_);
            else if (dict->types[i] == STR)
                dict->vals[i]._str_ = Lstring_delete(dict->vals[i]._str_);
        }
        if (dict->keys)
            free(dict->keys);
        if (dict->types)
            free(dict->types);
        if (dict->vals)
            free(dict->vals);
        if (dict->next)
            free(dict->next);
        free(dict);
    }
    return NULL;
}

DynValue Dict_get_from_path(Dict dict, char *cstring, DynValue _default) {
    check(dict, "invalid dict supplied");
    check(cstring && cstring[0], "invalid key '%s' supplied", cstring);

    char key_buffer[DICT_KEY_LENGTH] = {'\0'};
    char *key = &key_buffer[0];
    int offset = 0;
    int array_index = INVALID_INDEX;
    DynValue current = dynval(_dict_, dict);
    DynType cur_type = DICT;
    size_t cstring_length = strnlen(cstring, MAX_LSTRING_LEN);

    for (char *cstring_start = cstring;
         (size_t)(cstring - cstring_start) < cstring_length;
         cstring += offset) {
        check(sscanf(cstring, YAML_PATH_FORMAT, key, &array_index, &offset),
              "Scan failed!");
        check(cur_type != NONE, "NONE type detected");
        if (cur_type == DICT) {
            check(offset < DICT_KEY_LENGTH, "Buffer size exceeded!");
            check(key && *key, "empty key scanned!");
            cur_type = Dict_get_type(current._dict_, key);
            check(cur_type != NONE, "NONE type detected");
            current = Dict_get(current._dict_, key, EMPTYVAL);
            check(current._obj_, "NULL object detected");
        }
        if (cur_type == ARR) {
            cur_type = ValArray_type_at(current._arr_, array_index);
            check(cur_type != NONE, "NONE type detected");
            current = ValArray_get_at(current._arr_, array_index);
            check(current._obj_, "NULL object detected");
        }
        // reset for next loop
        array_index = INVALID_INDEX;
        memset(key, '\0', DICT_KEY_LENGTH);
    }
    check(current._obj_, "Invalid value found!");
    return current;

error:
    return _default;
}

#ifdef __DICT_TEST__
#include "dict.h"
error_int test_dict() {
    log_info("compile successful");
    Dict dict = Dict_new();
    Dict dict2 = Dict_new();

    Dict_set(dict, "pickle", INT, dynval(_int_, 25));
    Dict_set(dict, "cheese", STR, dynval(_str_, Lstring_new("23")));
    Dict_set(dict, "crackers", STR,
             dynval(_str_, Lstring_new("holy guacamole")));
    Dict_set(dict, "crackers2", STR,
             dynval(_str_, Lstring_new("holy guacamole")));
    Dict_print(dict);
    Dict_delkey(dict, "pickle");
    Dict_print(dict);
    Dict_set(dict, "pickle", FLOAT, dynval(_float_, 26.2));
    Dict_print(dict);
    Dict_delkey(dict, "pickl");
    debug("getting value of pickle as %f",
          Dict_get(dict, "pickle", EMPTYVAL)._float_);
    Dict_set(dict, "cheese", OBJ, dynval(_obj_, dict));
    Dict_print(dict);
    Dict_delkey(dict, "pickle");
    Dict_delkey(dict, "cheese");
    Dict_delkey(dict, "crackers");
    Dict_print(dict);
    // dict 2
    Dict_set(dict2, "noob", INT, dynval(_int_, 25));
    Dict_set(dict2, "cheese", STR, dynval(_str_, Lstring_new("24")));
    Dict_set(dict2, "crackers", STR,
             dynval(_str_, Lstring_new("holy guacamolesdkajf")));

    Dict_print(dict);
    printf("\n\n");
    Dict_print(dict2);
    // Dict_sync_with(dict, dict2);
    log_info("new dict");
    printf("\n\n");
    Dict_print(dict);
    printf("\n\n");
    Dict_print(dict2);
    printf("\n\n");
    dict = Dict_delete(dict);

    dict2 = Dict_delete(dict2);
    return 0;
}

#include "yaml_parse.h"

error_int test_sync() {
    char *init_path = "assets/init.yaml";
    char *dict_path = "/new_game_add_in[0]";
    char *dict2_path = "/new_game_add_in[0]/yaml";
    Dict yaml_dict = YamlParse_process_yaml_file(init_path)._dict_;
    Dict init = Dict_get_from_path(yaml_dict, dict_path, EMPTYVAL)._dict_;
    Lstring yaml_path =
        Dict_get_from_path(yaml_dict, dict2_path, EMPTYVAL)._str_;
    debug("%s", yaml_path.cstring);
    Dict new_yaml_dict = YamlParse_process_yaml_file(yaml_path.cstring)._dict_;
    Dict_debug_print(init);
    Dict_debug_print(new_yaml_dict);

    // sync the two dicts
    check(!Dict_sync_with(new_yaml_dict, init), "yaml update failed");
    // then clear and delete the new dict to transfer ownership of the items
    check(!Dict_clear(new_yaml_dict), "yaml clear failed");

    Dict_debug_print(init);
    Dict_debug_print(new_yaml_dict);
    
    yaml_dict = Dict_delete(yaml_dict);
    new_yaml_dict = Dict_delete(new_yaml_dict);
    return 0;
error:
    return -1;
}

error_int test_scanf() {
    char line[] = "100 185 400 11 1000";
    char *data = line;
    int offset;
    int n;
    int sum = 0;

    while (sscanf(data, " %d%n", &n, &offset) == 1) {
        sum += n;
        data += offset;
        printf("read: %5d; sum = %5d; offset = %5d\n", n, sum, offset);
    }

    printf("sum = %d\n", sum);
    return 0;
}

int main() {
    log_info("compile successful");

    return test_dict() || test_sync(); // || test_scanf();
}
#endif
