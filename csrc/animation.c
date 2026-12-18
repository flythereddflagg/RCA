#include "animation.h"

error_int Animation_setup(Node node) {
    check(node, "Node is NULL");
    check(Lstring_equal(node->type, to_Lstring("Animation3")),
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
    animation->all_frames = ValArray_new();
    check(!Animation_load(node), "Animation Load Failure.");
    return 0;
error:
    return -1;
}

Node Animation_delete(Node node) {
    check(node, "node is NULL");
    Animation animation = (Animation)node->attr;
    if (animation->all_frames) {
        int len = animation->all_frames->length;
        for (int i = 0; i < len; i++) {
            ValArray_remove(animation->all_frames, -1);
        }
        animation->all_frames = ValArray_delete(animation->all_frames);
    }
    Dict_print(animation->animation);
    if (animation->animation) {
        Reel reel = NULL;
        for (int i = 0; i < DICTSIZE; i++) {
            reel = (Reel)animation->animation->vals[i]._obj_;
            if (reel) {
                free(reel);
            }
            animation->animation->keys[i] =
                Lstring_delete(animation->animation->keys[i]);
            animation->animation->vals[i] = EMPTYVAL;
            animation->animation->types[i] = NONE;
            animation->animation->next[i] = NO_NEXT;
        }
        Dict_print(animation->animation);
        animation->animation = Dict_delete(animation->animation);
    }
    if (animation->frame_counter) {
        animation->frame_counter = ObjList_delete(animation->frame_counter);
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
    Dict json_data = NULL;
    Image master_image = (Image){.data=NULL};
    check(node, "Node is NULL");
    Lstring filename = Dict_get(node->init, "datafile", EMPTYVAL)._str_;
    Lstring path_prefix = Dict_get(node->init, "path_prefix", EMPTYVAL)._str_;
    char filename_buffer[NAME_LEN] = {'\0'};
    char *path = &filename_buffer[0];
    sprintf(path, "%s%s", path_prefix.cstring, filename.cstring);
    json_data = Json_parse_file(path)._dict_;
    Dict meta = Dict_get(json_data, "meta", EMPTYVAL)._dict_;
    Dict frames = Dict_get(json_data, "frames", EMPTYVAL)._dict_;
    Lstring meta_image_filename = Dict_get(meta, "image", EMPTYVAL)._str_;
    sprintf(path, "%s%s", path_prefix.cstring, meta_image_filename.cstring);
    master_image = LoadImage(path);
    ValArray frame_tags = Dict_get(meta, "frameTags", EMPTYVAL)._arr_;
    Dict frame_tag = NULL;
    Lstring state = LSTRING_NULL;
    bool repeat = false;
    Animation animation = (Animation)node->attr;
    Reel reel = NULL;
    for (int i = 0; i < frame_tags->length; i++) {
        frame_tag = ValArray_get_at(frame_tags, i)._dict_;
        state = Dict_get(frame_tag, "name", EMPTYVAL)._str_;
        check(!Dict_key_in(animation->animation, state.cstring),
              "Duplicate key '%s'", state.cstring);
        repeat = Lstring_equal(
            Dict_get(frame_tag, "repeat", dynval(_str_, to_Lstring("1")))._str_,
            to_Lstring("1"));
        reel = (Reel)malloc(sizeof(struct ReelData));
        *reel = (struct ReelData){
            .name = state,
            .frames =
                {
                    Dict_get(frame_tag, "from", EMPTYVAL)._int_,
                    Dict_get(frame_tag, "to", EMPTYVAL)._int_,
                },
            .meta = frame_tag,
            .repeat = repeat};
        Dict_set(animation->animation, state.cstring, OBJ, dynval(_obj_, reel));
    }
    Frame current_frame = NULL;
    for (int i = 0; i < DICTSIZE; i++){
        current_frame = (Frame)malloc(sizeof(struct FrameData));
        *current_frame = (struct FrameData){
            .name = ;
            .image = ;
            .mask = ;
            .duration = ;
        };
    }


    UnloadImage(master_image);
    json_data = Dict_delete(json_data);
    return 0;
error:
    if (master_image.data)
        UnloadImage(master_image);
    if (json_data)
        json_data = Dict_delete(json_data);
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
    node->type = to_Lstring("Animation3");
    Dict yaml =
        YamlParse_process_yaml_file("assets/actor/fey_frog2.yaml")._dict_;
    node->init =
        ValArray_get_at(Dict_get(yaml, "children", EMPTYVAL)._arr_, 0)._dict_;
    Animation_setup(node);
    yaml = Dict_delete(yaml);
    node = node->delete (node);

    node = Node_new();
    node->type = to_Lstring("Animation3");
    yaml =
        YamlParse_process_yaml_file("assets/actor/meatball.yaml")._dict_;
    node->init =
        ValArray_get_at(Dict_get(yaml, "children", EMPTYVAL)._arr_, 0)._dict_;
    Animation_setup(node);
    node = node->delete (node);
    yaml = Dict_delete(yaml);
    return 0;
}
#endif
