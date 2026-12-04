#include "json.h"

#define STR_SIZE 1024

struct JsonEvent {
    yaml_event_type_t type;
    char *value;
    size_t value_length;
};

struct JsonParserState {
    char *text;
    size_t text_len;
    bool in_str;
    size_t cursor;
};

DynTypeVal Json_parse_value(struct JsonEvent *event) {
    /*
    check that the value is not 0 if it is return int = 0
    try to parse as a int and a float. If int and float are the same value and
    there is no e, E or '.' in the string, parse as int, otherwise parse as
    float (use --strtol and strtof--) if parsing error occurs then check for
    bool lower("true") and lower("false") only if all of these fail do you parse
    as string
    */
    Lstring event_value = Lstring_new((char *)event->value);
    Lstring val_copy = Lstring_new(event_value.cstring);

    DynValue value = EMPTYVAL;
    DynType type = NONE;
    int i_val = (int)strtol(event_value.cstring, NULL, 0);
    float f_val = strtof(event_value.cstring, NULL);
    if (Lstring_cstring_equal("0", event_value.cstring)) {
        value = dynval(_int_, 0);
        event_value = Lstring_delete(event_value);
    } else {
        if (i_val == 0 && f_val == 0.0f) { // so not a number

            for (size_t i = 0; i < val_copy.length; i++)
                val_copy.cstring[i] = (char)tolower(val_copy.cstring[i]);

            if (Lstring_cstring_equal("true", val_copy.cstring)) {
                value = dynval(_bool_, true);
                type = BOOL;
                event_value = Lstring_delete(event_value);
            } else if (Lstring_cstring_equal("false", val_copy.cstring)) {
                value = dynval(_bool_, false);
                type = BOOL;
                event_value = Lstring_delete(event_value);
            } else {
                if (Lstring_cstring_equal("", event_value.cstring)) {
                    value = dynval(_obj_, NULL);
                    type = NONE;
                    event_value = Lstring_delete(event_value);
                } else {
                    value = dynval(_str_, event_value);
                    type = STR;
                    // DO NOT DELETE IF ITS A STRING
                    // event_value = Lstring_delete(event_value);
                }
            }

        } else if ((float)i_val == f_val && !strchr(event_value.cstring, 'e') &&
                   !strchr(event_value.cstring, 'e') &&
                   !strchr(event_value.cstring, '.')) {
            value = dynval(_int_, i_val);
            type = INT;
            Lstring_delete(event_value);
        } else {
            value = dynval(_float_, f_val);
            type = FLOAT;
            Lstring_delete(event_value);
        }
    }
    Lstring_delete(val_copy);
    return (DynTypeVal){.value = value, .type = type};
}

int Json_parser_parse(struct JsonParserState *parser, struct JsonEvent *event) {
    while (parser->cursor < parser->text_len &&
           parser->text[parser->cursor] != '\0') {
        if (parser->in_str && parser->text[parser->cursor] != '"') {
            event->value[event->value_length] = parser->text[parser->cursor];
            event->value_length++;
        } else {
            switch (parser->text[parser->cursor]) {
            case '{':
                event->type = YAML_MAPPING_START_EVENT;
                parser->cursor++;
                return 1;
                break;
            case '}':
                event->type = YAML_MAPPING_END_EVENT;
                parser->cursor++;
                return 1;
                break;
            case '[':
                event->type = YAML_SEQUENCE_START_EVENT;
                parser->cursor++;
                return 1;
                break;
            case ']':
                event->type = YAML_SEQUENCE_END_EVENT;
                parser->cursor++;
                return 1;
                break;
            case '"':
                if (parser->in_str) {
                    parser->in_str = false;
                    event->value[event->value_length] = '\0';
                    event->type = YAML_SCALAR_EVENT;
                    return 1;
                } else {
                    parser->in_str = true;
                }
                break;
            case ',':

                event->value[event->value_length] = '\0';
                event->type = YAML_SCALAR_EVENT;
                parser->cursor++;
                return 1;
                break;
            case ':':
                break;
            case '\n':
                break;
            case ' ':
                break;
            case '\t':
                break;
            default:
                event->value[event->value_length] =
                    parser->text[parser->cursor];
                event->value_length++;
                break;
            }
        }
        parser->cursor++;
    }
    return 0;
}

int JsonEvent_delete(struct JsonEvent *event) {
    event->type = YAML_NO_EVENT;
    event->value[0] = '\0';
    event->value_length = 0;
    return 0;
}

DynValue Json_parse_file(char *filename) {
    DynValue out_obj = EMPTYVAL;
    DynValue cur_obj = EMPTYVAL;
    yaml_state_t levels[MAX_NESTING_DEPTH] = {YAML_NO_STATE};
    DynValue stack[MAX_NESTING_DEPTH] = {EMPTYVAL};
    char valarray[STR_SIZE] = {'\0'};
    int top = -1, fail = 0;
    Lstring cur_key = LSTRING_NULL;

    struct JsonEvent event;
    event.type = YAML_NO_EVENT;
    event.value = &(valarray[0]);
    event.value_length = 0;

    struct JsonParserState parser;
    parser.in_str = false;
    parser.text = LoadFileText(filename);
    check(parser.text, "text could not load");
    parser.text_len = strlen(parser.text);
    parser.cursor = 0;
    printf("%c", parser.text[parser.cursor]);
    printf("%s", event.value);
    bool key = false;
    while (Json_parser_parse(&parser, &event)) {
        printf("%c", parser.text[parser.cursor]);
        printf("|%s>", event.value);
        if (out_obj._obj_ == NULL && cur_obj._obj_ != NULL)
            out_obj = cur_obj;
        switch (event.type) {
        case YAML_MAPPING_START_EVENT:
            cur_obj._dict_ = Dict_new();
            if (top >= 0 && levels[top] == YAML_MAP_STATE) {
                fail =
                    Dict_set(stack[top]._dict_, cur_key.cstring, DICT, cur_obj);
                check(!fail, "Dict failure detected");
            } else if (top >= 0 && levels[top] == YAML_SEQ_STATE) {
                ValArray_append(stack[top]._arr_, DICT, cur_obj);
            }
            top += 1;
            levels[top] = YAML_MAP_STATE;
            stack[top] = cur_obj;
            key = true;
            break;
        case YAML_MAPPING_END_EVENT:
            stack[top] = EMPTYVAL;
            levels[top] = YAML_NO_STATE;
            top -= 1;
            break;
        case YAML_SEQUENCE_START_EVENT:
            cur_obj._arr_ = ValArray_new();
            if (top >= 0 && levels[top] == YAML_MAP_STATE) {
                fail =
                    Dict_set(stack[top]._dict_, cur_key.cstring, ARR, cur_obj);
                check(!fail, "Dict failure detected");
            } else if (top >= 0 && levels[top] == YAML_SEQ_STATE) {
                ValArray_append(stack[top]._arr_, ARR, cur_obj);
            }
            top += 1;
            levels[top] = YAML_SEQ_STATE;
            stack[top] = cur_obj;
            break;
        case YAML_SEQUENCE_END_EVENT:

            stack[top] = EMPTYVAL;
            levels[top] = YAML_NO_STATE;
            top -= 1;
            key = true;
            break;
        case YAML_SCALAR_EVENT:
            if (levels[top] == YAML_SEQ_STATE) {
                DynTypeVal type_value = Json_parse_value(&event);
                ValArray_append(stack[top]._arr_, type_value.type,
                                type_value.value);
            } else if (levels[top] == YAML_MAP_STATE && key) {

                cur_key = Lstring_set(cur_key, (char *)event.value);
                key = !key;
            } else {
                DynTypeVal type_value = Json_parse_value(&event);
                fail = Dict_set(stack[top]._dict_, cur_key.cstring,
                                type_value.type, type_value.value);
                check(!fail, "Dict failure detected");
                key = !key;
            }
            break;
        default:
            // debug("NO PARSABLE EVENT");
            break;
        }
        if (event.type == YAML_STREAM_END_EVENT)
            break;

        JsonEvent_delete(&event);
    }

error:
    UnloadFileText(parser.text);
    return out_obj;
}
