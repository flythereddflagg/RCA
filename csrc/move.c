#include "move.h"
// TODO implement wall sliding for smooth movement

Move Move_new(Sprite sprite, Sprite hitmask_sprite) {
    Move move = (Move)malloc(sizeof(struct MoveData));
    check_mem(move);
    move->sprite = sprite;
    move->hitmask_sprite = hitmask_sprite;
    move->direction = Vector2One();
    return move;
error:
    return NULL;
}
Move Move_delete(Move move) {
    if (move) {
        free(move);
    }
    return NULL;
}
error_int Move_move(Move move, Vector2 direction, double distance, double speed,
                    bool reject_foreground, bool change_direction) {
    check(move, "move is NULL");
    direction = Vector2Normalize(direction);
    direction.y /= 2.0f; // for isometric movement
    if (change_direction && (direction.x || direction.y)) {
        move->direction = direction;
    }
    distance += speed * GetFrameTime();
    if (distance < 0) {
        direction = Vector2Scale(direction, -1.0f);
        distance *= -1.0f;
    }
    move->sprite->position =
        Vector2Add(move->sprite->position, Vector2Scale(direction, distance));
    if (move->hitmask_sprite) {
        move->hitmask_sprite->position = Vector2Add(
            move->sprite->position, Vector2Scale(direction, distance));
    }
    if (reject_foreground) {
        check(!Move_foreground_rejection(move, direction, distance),
              "Move_foreground_rejection failed");
    }
    return 0;
error:
    return -1;
}

error_int Move_foreground_rejection(Move move, Vector2 direction,
                                    double distance) {
    check((move && move->sprite && move->sprite->parent &&
           move->sprite->parent->scene->groups),
          "NULL encountered when checking foreground rejection");
    Dict scene_groups = move->sprite->parent->scene->groups;
    if (!Dict_key_in(scene_groups, "solid") || (!direction.x && !direction.y) ||
        (!distance)) {
        return 0;
    }
    Sprite hitmask_sprite =
        move->hitmask_sprite ? move->hitmask_sprite : move->sprite;
    NodeGroup solids =
        (NodeGroup)Dict_get(scene_groups, "solid", EMPTYVAL)._obj_;

    if (!Sprite_collide_any(hitmask_sprite, solids)) {
        return 0;
    }
    double step = distance / 2.0f;
    double tol = 0.005f;
    double mul = 1.0f;

    while (step / distance > tol) {
        mul = Sprite_collide_any(hitmask_sprite, solids) ? -1.0f : 1.0f;
        move->sprite->position = Vector2Add(
            move->sprite->position, Vector2Scale(direction, mul * step));
        if (move->hitmask_sprite) {
            move->hitmask_sprite->position = Vector2Add(
                move->sprite->position, Vector2Scale(direction, mul * step));
        }
        step /= 2.0f;
    }
    return 0;
error:
    return -1;
}
