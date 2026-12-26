#ifndef __SPRITE_H__
#define __SPRITE_H__
typedef struct SpriteData *Sprite;
#include "bitmask.h"
#include "dbg.h"
#include "node.h"
#include "raylib.h"
#include "raymath.h"
#include <stdlib.h>

struct SpriteData {
    Node parent;
    Texture2D image;
    BitMask mask;
    Vector2 position;
};
Sprite Sprite_delete(Sprite sprite);
Sprite Sprite_new(char *image_path, Vector2 position, Node parent);
Texture2D Sprite_set_image(Sprite sprite, Image img);
Texture2D Sprite_set_texture_image(Sprite sprite, Texture2D img);
BitMask Sprite_set_mask(Sprite sprite, BitMask mask);
bool Sprite_collide_any(Sprite sprite, NodeGroup group);

#endif
