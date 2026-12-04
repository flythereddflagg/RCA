#include "json.h"

#define STR_SIZE 1024

struct Json_Event {
    yaml_event_type_t type;
    char *value;
    size_t value_length;
};

struct Json_Parser_State {
    char *text;
    size_t text_len;
    bool in_str;
    size_t cur_value_len;
    size_t cursor;
};

int Json_parser_parse(struct Json_Parser_State *parser,
                      struct Json_Event *event) {
    for (size_t i = 0; i < text_len; i++) {
        switch (parser.text[i]) {
        case '{':
            printf("<start object>");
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
            if (parser.in_str) {
                valarray[parser.cur_value_len] = '\0';
            }
            parser.in_str = !parser.in_str;
            break;
        default:
            // printf("<no struct event>");
            printf("%c", parser.text[i]);
            break;
        }

        return 0;
    }

    DynValue Json_parse_file(char *filename) {
        DynValue out_ref = EMPTYVAL;
        DynValue cur_obj = EMPTYVAL;
        yaml_state_t levels[MAX_NESTING_DEPTH] = {YAML_NO_STATE};
        DynValue stack[MAX_NESTING_DEPTH] = {EMPTYVAL};
        char valarray[STR_SIZE] = {'\0'};
        int top = -1, fail = 0;
        Lstring cur_key = LSTRING_NULL;

        struct Json_Event event;
        event.type = YAML_SCALAR_EVENT;
        event.value = &(valarray[0]);
        event.value_length = 0;

        struct Json_Parser_State parser;
        parser.in_str = false;
        parser.cur_value_len = 0;
        parser.text = LoadFileText(filename);
        check(parser.text, "text could not load");
        parser.text_len = strlen(parser.text);
        parser.cursor = 0;
        size_t text_len = parser.text_len;

        while (Json_parser_parse(&parser, &event)) {
        }
    }
error:
    UnloadFileText(parser.text);
    return out_ref;
}
