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

DynValue Json_parse_file(char *filename) {
    DynValue out_obj = EMPTYVAL;
    // char val_buffer[BUFFER_SIZE] = {'\0'};
    DynValue stack[MAX_NEST_DEPTH] = {EMPTYVAL};
    size_t depth = 0;
    char *text = LoadFileText(filename);
    check(text, "text is NULL");
    size_t text_len = strlen(text);

    for (size_t i = 0; i < text_len; i++) {

        switch (text[i]) {
        case '{':
            printf("\n");
            for (size_t j = 0; j < depth; j++) {
                printf("  ");
            }
            printf("{ ");
            depth++;
            break;
        case '}':
            depth --;
            printf("}\n");
            for (size_t j = 0; j < depth; j++) {
                printf("  ");
            }
            break;
        case '[':
            printf("[");
            break;
        case ']':
            printf("]\n");
            break;
        case ',':
            printf(", ");
            break;
        case ':':
            printf(" : ");
            break;
        case '"':
            printf("\"");
            break;
        case ' ':
        case '\r':
        case '\t':
        case '\n':
            break;
        default:
            printf("%c", text[i]);
            break;
        }
    }

error:
    UnloadFileText(text);
    return out_obj;
}
