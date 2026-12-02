#include "json.h"

#define STR_SIZE 1024

struct Parse {
    yaml_event_type_t type;
    char *value;
    size_t value_length;
}





DynValue Json_parse_file(char *filename) {
    DynValue out_ref = EMPTYVAL;
    DynValue cur_obj = EMPTYVAL;
    yaml_state_t levels[MAX_NESTING_DEPTH] = {YAML_NO_STATE};
    int top = -1, fail = 0;
    Lstring cur_key = LSTRING_NULL;
    DynValue stack[MAX_NESTING_DEPTH] = {EMPTYVAL};
    yaml_state_t levels[MAX_NESTING_DEPTH] = {YAML_NO_STATE};
    char valarray[STR_SIZE] = {'\0'};
    struct Parse event;
    event.type = YAML_SCALAR_EVENT;
    event.value = &(valarray[0]);
    event.value_length = 0;
    char *text = LoadFileText(filename);
    check(text, "text could not load");
    size_t text_len = strlen(text);
    char cur = '\0';

    for (size_t i = 0; i < text_len; i++) {
        printf(" %c", text[i]);
        switch (text[i]) {
        case '{':

            break;
        case '}':
            printf("<end object>");
            break;
        case '[':
            printf("<start array>");
            break;
        case ']':
            printf("<end array>");
            break;
        case '"':
            printf("<start_stop str>");
            break;
        default:
            // printf("<no struct event>");
            break;
        }
    }
error:
    UnloadFileText(text);
    return out_ref;
}
