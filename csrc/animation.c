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
    animation->frame_index = 0;
    animation->frame_time = 0;
    animation->path_prefix =
        Dict_get(node->init, "path_prefix", dynval(_str_, to_Lstring("./")))
            ._str_;
    animation->sequence = Dict_get(node->init, "sequence", EMPTYVAL)._arr_;
    animation->animation = Dict_new();
    animation->all_frames = Dict_new();
    check(!Animation_load(node), "Animation Load Failure.");
    return 0;
error:
    return -1;
}

Node Animation_delete(Node node) {
    check(node, "node is NULL");
    Animation animation = (Animation)node->attr;
    if (animation->all_frames) {
        Frame current_frame = NULL;
        size_t all_frames_size = animation->all_frames->size;
        for (int i = 0; i < all_frames_size; i++) {
            current_frame = (Frame)animation->all_frames->vals[i]._obj_;
            if (current_frame) {
                UnloadTexture(current_frame->image);
                free(current_frame);
            }
        }
        animation->all_frames = Dict_delete(animation->all_frames);
    }
    if (animation->animation) {
        Reel reel = NULL;
        size_t animation_size = animation->animation->size;
        for (int i = 0; i < animation_size; i++) {
            reel = (Reel)animation->animation->vals[i]._obj_;
            if (reel) {
                free(reel);
            }
        }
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
    Dict json_data = NULL;
    Image master_image = (Image){.data = NULL};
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
        check(reel->frames[0] <= reel->frames[1],
              "invalid frame range {%d, %d}", reel->frames[0], reel->frames[1]);
        Dict_set(animation->animation, state.cstring, OBJ, dynval(_obj_, reel));
    }
    Frame current_frame = NULL;
    Rectangle sub_rect;
    Image sub_image;
    size_t frames_size = frames->size;
    for (int i = 0; i < frames_size; i++) {
        if (!frames->keys[i].cstring) {
            continue;
        }
        current_frame = (Frame)malloc(sizeof(struct FrameData));
        sub_rect = (Rectangle){
            .x = (float)Dict_get(
                     Dict_get(frames->vals[i]._dict_, "frame", EMPTYVAL)._dict_,
                     "x", EMPTYVAL)
                     ._int_,
            .y = (float)Dict_get(
                     Dict_get(frames->vals[i]._dict_, "frame", EMPTYVAL)._dict_,
                     "y", EMPTYVAL)
                     ._int_,
            .width =
                (float)Dict_get(
                    Dict_get(frames->vals[i]._dict_, "frame", EMPTYVAL)._dict_,
                    "w", EMPTYVAL)
                    ._int_,
            .height =
                (float)Dict_get(
                    Dict_get(frames->vals[i]._dict_, "frame", EMPTYVAL)._dict_,
                    "h", EMPTYVAL)
                    ._int_

        };
        sub_image = ImageFromImage(master_image, sub_rect);
        *current_frame = (struct FrameData){
            .image = LoadTextureFromImage(sub_image),
            .mask = NULL,
            .duration =
                Dict_get(frames->vals[i]._dict_, "duration", EMPTYVAL)._int_};

        Dict_set(animation->all_frames, frames->keys[i].cstring, OBJ,
                 dynval(_obj_, current_frame));
        UnloadImage(sub_image);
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
error_int Animation_update(Node node) {
    check(node, "node is NULL");
    Animation animation = (Animation)node->attr;
    check(animation, "animation is NULL");

    // if not enough time has passed, just return
    if ((GetTime() - animation->last_set_frame_time) < animation->frame_time) {
        return 0;
    }
    // otherwise, update the frame index, and the reel, if necessary
    Lstring state = animation->state;
    Reel current = (Reel)Dict_get_obj(animation->animation, state.cstring);
    check(current, "current reel retrieval failed");
    if (animation->frame_index < current->frames[1]) {
        animation->frame_index++;
    } else {
        if (current->repeat) {
            animation->frame_index = current->frames[0];
        } else {
            // if non-repeating reel is done, return to default reel
            animation->active = false;
            animation->state = animation->default_state;
            Animation_set_reel(node);
            return 0;
        }
    }
    // then update the frame
    check(!Animation_set_frame(node), "set frame failed");
    return 0;
error:
    return -1;
}

error_int Animation_set_state(Node node, char *state, Vector2 direction) {
    check(node, "node is NULL");
    Animation animation = (Animation)node->attr;
    check(animation, "animation is NULL");
    Reel current = (Reel)Dict_get_obj(animation->animation, state);
    check(current, "current retrieval failed");

    bool set_reel = false;

    // update if animation changed
    if (!Lstring_equal(to_Lstring(state), animation->state)) {
        set_reel = true;
        animation->state = Lstring_set(animation->state, state);
        animation->active = !current->repeat;
    }

    // update direction if it is has changed
    if ((direction.x || direction.y) &&
        (direction.x != animation->direction.x ||
         direction.y != animation->direction.y)) {
        set_reel = true;
    }

    if (set_reel) {
        Animation_set_reel(node);
    }

    return 0;
error:
    return -1;
}
error_int Animation_set_reel(Node node) {
    check(node, "node is NULL");
    Animation animation = (Animation)node->attr;
    check(animation, "animation is NULL");
    Lstring state = animation->state;
    Reel current = (Reel)Dict_get_obj(animation->animation, state.cstring);
    check(current, "current reel retrieval failed");
    animation->frame_index = current->frames[0];
    check(!Animation_set_frame(node), "set frame failed");
    return 0;
error:
    return -1;
}
error_int Animation_set_frame(Node node) {
    check(node, "node is NULL");
    Animation animation = (Animation)node->attr;
    check(animation, "animation is NULL");
    char *format_str = "%s %d.asprite";
    char name_data[ASPRITE_KEY_LEN] = {'\0'};
    char tmp_data[ASPRITE_KEY_LEN] = {'\0'};
    char *name = &name_data[0];
    char *tmp_nm = &tmp_data[0];
    char *example_key = NULL;
    int frame_index = 0;
    for (int i = 0; i < animation->all_frames->size; i++) {
        if (animation->all_frames->keys[i].cstring) {
            example_key = animation->all_frames->keys[i].cstring;
            break;
        }
    }
    check(example_key, "could not find a valid key");
    sscanf(example_key, format_str, tmp_nm, &frame_index);
    frame_index = animation->frame_index;
    snprintf(name, ASPRITE_KEY_LEN - strlen(format_str), format_str, tmp_nm,
             frame_index);
    Frame current = Dict_get_obj(animation->all_frames, name);
    check(current, "current frame retrieval failed");
    Texture2D image =
        Sprite_set_texture_image(node->parent->sprite, current->image);
    check(image.id, "image set failed");
    animation->frame_time = current->duration;
    animation->last_set_frame_time = GetTime();
    return 0;
error:
    return -1;
}

#ifdef __ANIMATION_TEST__
int main() {
    InitWindow(240, 240, "Test Animation");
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
    yaml = YamlParse_process_yaml_file("assets/actor/meatball.yaml")._dict_;
    node->init =
        ValArray_get_at(Dict_get(yaml, "children", EMPTYVAL)._arr_, 0)._dict_;
    Animation_setup(node);
    Dict_debug_print(((Animation)node->attr)->all_frames);
    Animation_set_state(node, "silent", Vector2Zero());
    node = node->delete (node);
    yaml = Dict_delete(yaml);
    CloseWindow();
    return 0;
}
#endif
