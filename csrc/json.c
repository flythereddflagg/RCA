#include "json.h"
#define BUFFER_SIZE 1024
#define MAX_NEST_DEPTH 10

typedef enum {
    JSON_NO_STATE,
    JSON_MAP_STATE,
    JSON_SEQ_STATE,
    JSON_KEY_STATE,
    JSON_VAL_STATE
} JsonState;

DynTypeVal Json_parse_value(char *cstring) {
    /*
    check that the value is not 0 if it is return int = 0
    try to parse as a int and a float. If int and float are the same value and
    there is no e, E or '.' in the string, parse as int, otherwise parse as
    float (use --strtol and strtof--) if parsing error occurs then check for
    bool lower("true") and lower("false") only if all of these fail do you parse
    as string
    */
    Lstring str_value = Lstring_new(cstring);
    Lstring val_copy = Lstring_new(str_value.cstring);
    // printf("%s -> ", val_copy.cstring);

    DynValue value = EMPTYVAL;
    DynType type = NONE;
    int i_val = (int)strtol(str_value.cstring, NULL, 0);
    float f_val = strtof(str_value.cstring, NULL);
    if (Lstring_cstring_equal("0", str_value.cstring)) {
        value = dynval(_int_, 0);
        type = INT;
        str_value = Lstring_delete(str_value);
    } else {
        if (i_val == 0 && f_val == 0.0f) { // so not a number

            for (size_t i = 0; i < val_copy.length; i++)
                val_copy.cstring[i] = (char)tolower(val_copy.cstring[i]);

            if (Lstring_cstring_equal("true", val_copy.cstring)) {
                value = dynval(_bool_, true);
                type = BOOL;

                str_value = Lstring_delete(str_value);
            } else if (Lstring_cstring_equal("false", val_copy.cstring)) {
                value = dynval(_bool_, false);
                type = BOOL;

                str_value = Lstring_delete(str_value);
            } else {
                if (Lstring_cstring_equal("", str_value.cstring)) {
                    value = dynval(_obj_, NULL);
                    type = NONE;

                    str_value = Lstring_delete(str_value);
                } else {
                    value = dynval(_str_, str_value);
                    type = STR;

                    // DO NOT DELETE IF ITS A STRING
                    // str_value = Lstring_delete(str_value);
                }
            }

        } else if ((float)i_val == f_val && !strchr(str_value.cstring, 'e') &&
                   !strchr(str_value.cstring, 'E') &&
                   !strchr(str_value.cstring, '.')) {
            value = dynval(_int_, i_val);
            type = INT;

            Lstring_delete(str_value);
        } else {
            value = dynval(_float_, f_val);
            type = FLOAT;

            Lstring_delete(str_value);
        }
    }

    Lstring_delete(val_copy);
    return (DynTypeVal){.value = value, .type = type};
}

int Json_set_val(char *val, char *key, JsonState state, DynValue stack_val,
                 bool is_str) {
    DynTypeVal type_value =
        is_str ? (DynTypeVal){.type = STR, .value = dynval(_str_, Lstring_new(val))}
               : Json_parse_value(val);
    if (state == JSON_SEQ_STATE) {
        check(!ValArray_append(stack_val._arr_, type_value.type,
                               type_value.value),
              "ARR append failed");
    } else if (state == JSON_MAP_STATE) {
        check(!Dict_key_in(stack_val._dict_, key), "Overwrite key \"%s\"", key);
        check(
            !Dict_set(stack_val._dict_, key, type_value.type, type_value.value),
            "DICT set failed");
    }
    memset(val, '\0', BUFFER_SIZE * sizeof(char));
    memset(key, '\0', BUFFER_SIZE * sizeof(char));

    return 0;
error:
    return -1;
}

DynValue Json_parse_file(char *filename) {
    DynValue out_obj = EMPTYVAL;
    bool in_str = false;
    bool next_is_str = false;
    size_t cur_length = 0;
    char str_buffer[BUFFER_SIZE] = {'\0'};
    char key_buffer[BUFFER_SIZE] = {'\0'};
    char val_buffer[BUFFER_SIZE] = {'\0'};
    DynValue stack[MAX_NEST_DEPTH] = {EMPTYVAL};
    memset(&stack[0], '\0', sizeof(stack));
    JsonState levels[MAX_NEST_DEPTH] = {JSON_NO_STATE};
    int depth = -1;
    char *text = LoadFileText(filename);
    check(text, "text is NULL");
    size_t text_len = strlen(text);

    for (size_t i = 0; i < text_len; i++) {
        if (out_obj._obj_ == NULL && stack[0]._obj_ != NULL)
            out_obj = stack[0];
        if (in_str && text[i] != '\"') {
            str_buffer[cur_length] = text[i];
            cur_length++;
            continue;
        }
        switch (text[i]) {
        case '{':
            depth++;
            stack[depth]._dict_ = Dict_new();
            levels[depth] = JSON_MAP_STATE;
            if (depth > 0 && levels[depth - 1] == JSON_MAP_STATE) {
                check(!Dict_set(stack[depth - 1]._dict_, &key_buffer[0], DICT,
                                stack[depth]),
                      "DICT set failed at char[%lu]", i);
            } else if (depth > 0 && levels[depth - 1] == JSON_SEQ_STATE) {
                check(!ValArray_append(stack[depth - 1]._arr_, DICT,
                                       stack[depth]),
                      "ARR append failed at char[%lu]", i);
            }
            break;
        case '}':
            Dict_print(stack[depth]._dict_);
            str_buffer[cur_length] = '\0';
            if (key_buffer[0] && str_buffer[0]) {
                check(!Json_set_val(&str_buffer[0], &key_buffer[0],
                                    levels[depth], stack[depth], next_is_str),
                      "Json set_val failed at char[%lu]", i);
                next_is_str = false;
            }
            memset(&str_buffer[0], '\0', BUFFER_SIZE * sizeof(char));
            cur_length = 0;
            stack[depth] = EMPTYVAL;
            levels[depth] = JSON_NO_STATE;
            depth--;

            break;
        case '[':
            depth++;
            stack[depth]._arr_ = ValArray_new();
            levels[depth] = JSON_SEQ_STATE;
            if (depth > 0 && levels[depth - 1] == JSON_MAP_STATE) {
                check(!Dict_set(stack[depth - 1]._dict_, &key_buffer[0], ARR,
                                stack[depth]),
                      "DICT set failed at char[%lu]", i);
            } else if (depth > 0 && levels[depth - 1] == JSON_SEQ_STATE) {
                check(
                    !ValArray_append(stack[depth - 1]._arr_, ARR, stack[depth]),
                    "ARR append failed at char[%lu]", i);
            }
            break;
        case ']':
            if (val_buffer[0]) {
                check(!Json_set_val(&val_buffer[0], &key_buffer[0],
                                    levels[depth], stack[depth], next_is_str),
                      "Json set_val failed at char[%lu]", i);
                next_is_str = false;
            }
            stack[depth] = EMPTYVAL;
            levels[depth] = JSON_NO_STATE;
            depth--;
            break;
        case ',':
            check(cur_length < BUFFER_SIZE, "invalid string!");
            if (!cur_length) {
                break;
            }
            str_buffer[cur_length] = '\0';
            memset(&val_buffer[0], '\0', BUFFER_SIZE * sizeof(char));
            strcpy(&val_buffer[0], &str_buffer[0]);
            memset(&str_buffer[0], '\0', BUFFER_SIZE * sizeof(char));
            cur_length = 0;
            check(!Json_set_val(&val_buffer[0], &key_buffer[0], levels[depth],
                                stack[depth], next_is_str),
                  "Json set_val failed at char[%lu]", i);
            next_is_str = false;
            break;
        case ':':
            check(cur_length > 0 && cur_length < BUFFER_SIZE,
                  "Empty or invalid string!");
            str_buffer[cur_length] = '\0';
            memset(&key_buffer[0], '\0', BUFFER_SIZE * sizeof(char));
            strcpy(&key_buffer[0], &str_buffer[0]);
            memset(&str_buffer[0], '\0', BUFFER_SIZE * sizeof(char));
            cur_length = 0;
            next_is_str = false;
            break;
        case '"':
            in_str = !in_str;
            if (!in_str)
                next_is_str = true;
            break;
        case ' ':
        case '\r':
        case '\t':
        case '\n':
            break;
        default:
            // printf("(%lu->%c)", cur_length, text[i]);
            str_buffer[cur_length] = text[i];
            cur_length++;
            break;
        }
    }
error:
    UnloadFileText(text);
    return out_obj;
}

#ifdef __JSON_MAIN__
#include "json.h"
int main() {
    DynValue val = Json_parse_file("assets/actor/larry/face.json");
    printf("\n\nFINAL DICT -> ");
    Dict_print(val._dict_);
    val._dict_ = Dict_delete(val._dict_);
    return 0;
}
#endif
