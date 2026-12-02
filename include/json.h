#ifndef JSON_H
#define JSON_H
#include "dict.h"
#include "raylib.h"
#include "valarray.h"
#include "yaml_parse.h"
#include <string.h>

DynValue Json_parse_file(char *filename);

#endif
