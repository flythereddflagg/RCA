#ifndef __ANIMATION_H__
#define __ANIMATION_H__

#include "bitmask.h"
#include "dbg.h"
#include "dict.h"
#include "json.h"
#include "lstring.h"
#include "node.h"
#include "objlist.h"
#include "raylib.h"
#include <stdbool.h>

#define NAME_LEN 512
#define PAIR 2

typedef struct FrameData *Frame;
typedef struct ReelData *Reel;
typedef struct AnimationData *Animation;

struct FrameData {
    Lstring name;
    Texture2D image;
    BitMask mask;
    Dict frame;
    bool rotated;
    bool trimmed;
    Dict spriteSourceSize;
    Dict sourceSize;
    size_t duration;
};

struct ReelData {
    Lstring name;
    int frames[PAIR]; // {from, to}
    Dict meta;
    bool repeat;
};

struct AnimationData {
    Lstring state;
    Lstring default_state;
    size_t last_set_frame_time;
    bool active;
    ObjList frame_counter;
    size_t frame_index;
    size_t frame_time;
    Lstring path_prefix;
    ValArray sequence;
    Dict animation;
    ValArray all_frames;
};

error_int Animation_setup(Node node);
error_int Animation_update(Node node);
Node Animation_delete(Node node);
error_int Animation_load(Node node);
error_int Animation_set_state(Node node, Lstring state, Vector2 direction);
error_int Animation_set_reel(Node node);
error_int Animation_set_frame(Node node);
error_int Animation_advance(Node node, void *end); // may not be needed

#endif
