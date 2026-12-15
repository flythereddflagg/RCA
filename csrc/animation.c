#include "animation.h"

#define NAME_LEN 512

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
        Dict_get(node->init, "path_prefix", dynval(_str_, to_Lstring("./")))
            ._str_;
    animation->sequence = Dict_get(node->init, "sequence", EMPTYVAL)._arr_;
    animation->animation = Dict_new();
    check(!Animation_load(node), "Animation Load Failure.");
    return 0;
error:
    return -1;
}

Node Animation_delete(Node node) {
    check(node, "node is NULL");
    Animation animation = (Animation)node->attr;
    if (animation->animation) {
        animation->animation = Dict_delete(animation->animation);
    }
    if (node->attr) {
        free(node->attr);
        node->attr = NULL;
    }
    node = Node_delete(node);
error:
    return NULL;
}

error_int Animation_load(Node node) {
    check(node, "Node is NULL");
    Lstring filename = Dict_get(node->init, "datafile", EMPTYVAL)._str_;
    Lstring path_prefix = Dict_get(node->init, "path_prefix", EMPTYVAL)._str_;
    char filename_buffer[NAME_LEN] = {'\0'};
    char *path = &filename_buffer[0];
    sprintf(path, "%s%s", path_prefix.cstring, filename.cstring);
    Dict json_data = Json_parse_file(path)._dict_;
    json_data = Dict_delete(json_data);
    return 0;
error:
    return -1;
}
error_int Animation_update(Node node) { return 0; }

error_int Animation_set_state(Node node, Lstring state, Vector2 direction);
error_int Animation_set_reel(Node node);
error_int Animation_set_frame(Node node);
error_int Animation_advance(Node node, void *end); // may not be needed

#ifdef __ANIMATION_TEST__
int main() {
    Node node = Node_new();
    node->type = to_Lstring("Animation");
    node->init = ValArray_get_at(Dict_get(YamlParse_process_yaml_file("assets/actor/player.yaml")._dict_, "children", EMPTYVAL)._arr_, 0)._dict_;
    Animation_setup(node);
    node = node->delete (node);
    return 0;
}
#endif
