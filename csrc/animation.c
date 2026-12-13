#include "animation.h"

error_int Animation_setup(Node node) {
    check(node, "Node is NULL");
    check(Lstring_equal(node->type, to_Lstring("Animation")),
          "Node->type is '" LSTRING_FMT "', not Animation",
          Lstring_format(node->type));
    node->update = Animation_update;
    node->delete = Animation_delete;
    node->attr = (Animation)malloc(sizeof(struct AnimationData));
    check_mem(node->attr);
    Animation animation = (Animation)node->attr;
    animation->default_state =
        Dict_get(node->init, "default_state", EMPTYVAL)._str_;
    animation->state = animation->default_state;
    animation->last_set_frame_time = 0;
    animation->active = false;
    animation->frame_counter = ObjList_new();
    animation->frame_index = 0;
    animation->frame_time = 1;
    animation->path_prefix =
        Dict_get(node->init, "path_prefix", dynval(_str_, to_Lstring("./")))._str_;
    animation->sequence = NULL; // continue here!
    animation->animation = NULL;
    return 0;
error:
    return -1;
}
error_int Animation_update(Node node) { return 0; }
Node Animation_delete(Node node) { return NULL; }

error_int Animation_load(Node node);
error_int Animation_set_state(Node node, Lstring state, Vector2 direction);
error_int Animation_set_reel(Node node);
error_int Animation_set_frame(Node node);
error_int Animation_advance(Node node, void *end); // may not be needed

#ifdef __ANIMATION_TEST__
int main() { return 0; }
#endif
