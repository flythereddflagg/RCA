#ifndef __ANIMATION_H__
#define __ANIMATION_H__

#include "bitmask.h"
#include "dbg.h"
#include "dict.h"
#include "lstring.h"
#include "objlist.h"
#include "raylib.h"
#include <stdbool.h>
#include "node.h"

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
    ObjList frames; // Frame
    Dict meta;
    bool repeat;
};

struct AnimationData {
    Lstring state;
    size_t last_set_frame_time;
    bool active;
    ObjList frame_counter;
    size_t frame_index;
    size_t frame_time;
    Lstring path_prefix;
    ObjList sequence;
    Dict Animation;
};

error_int Animation_setup(Node node);
error_int Animation_update(Node node);
Node Animation_delete(Node node);

#endif
