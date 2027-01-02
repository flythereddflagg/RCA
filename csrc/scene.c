

#include "scene.h"

Scene Scene_new(Game game, char *yaml_path, Dict yaml_data, ValArray add_in) {
    Scene scene = (Scene)malloc(sizeof(struct SceneData));
    check_mem(scene);
    scene->game = game;
    scene->paused = false;
    scene->occupied = false;
    scene->id = Lstring_new(yaml_path);
    scene->init = yaml_data ? Dict_copy(yaml_data)
                            : YamlParse_process_yaml_file(yaml_path)._dict_;
    if (add_in) {
        ValArray node_list = Dict_get(scene->init, "nodes", EMPTYVAL)._arr_;
        check(node_list, "node list is NULL");
        ValArray_extend(node_list, add_in);
    }
    scene->draw_layers = Dict_get(scene->init, "layers", EMPTYVAL)._arr_;
    scene->groups = Dict_new();
    scene->all_nodes = NodeGroup_new();
    scene->active_nodes = NodeGroup_new();
    scene->bg_ref = NULL;
    return scene;
error:
    scene = Scene_delete(scene);
    return NULL;
}
Scene Scene_delete(Scene scene) {
    if (scene) {
        scene->active_nodes = NodeGroup_delete(scene->active_nodes);
        scene->all_nodes = NodeGroup_delete(scene->all_nodes);
        if (scene->groups) {
            NodeGroup current = NULL;
            size_t scene_groups_size = scene->groups->size;
            for (int i = 0; i < scene_groups_size; i++) {
                current = (NodeGroup)scene->groups->vals[i]._obj_;
                if (!current)
                    continue;
                NodeGroup_delete(current);
            }
        }
        scene->groups = Dict_delete(scene->groups);
        scene->init = Dict_delete(scene->init);
        scene->id = Lstring_delete(scene->id);
        free(scene);
    }
    return NULL;
}

error_int Scene_place_node(Scene scene, Node node, ValArray groups,
                           ValArray start, const bool active) {
    check(scene, "scene is NULL");
    check(node, "node is NULL");
    node->scene = scene;
    NodeGroup_add(scene->all_nodes, node);
    if (active)
        NodeGroup_add(scene->active_nodes, node);
    Vector2 startvec = start ? (Vector2){ValArray_get_at(start, 0)._int_,
                                         ValArray_get_at(start, 1)._int_}
                             : (Vector2){0.0, 0.0};
    Node child = NULL;
    for (int i = 0; i < node->children->length; i++) {
        child = (Node)ObjList_at(node->children, i);
        check(
            !Scene_place_node(
                scene, child, Dict_get(child->init, "groups", EMPTYVAL)._arr_,
                Dict_get(child->init, "start", EMPTYVAL)._arr_,
                Dict_get(child->init, "active", dynval(_bool_, active))._bool_),
            "placing child failed");
    }
    Node sprite_instance = Node_child_by_id(node, "sprite");
    // groups ONLY get applied to the sprite UNLESS there is no sprite
    if (!sprite_instance) {
        if (groups) {
            NodeGroup nd_grp = NULL;
            Lstring cur_grp = LSTRING_NULL;
            for (int i = 0; i < groups->length; i++) {
                // groups is a ValArray of strings
                if (!Dict_key_in(scene->groups,
                                 ValArray_get_at(groups, i)._str_.cstring)) {
                    cur_grp = ValArray_get_at(groups, i)._str_;
                    Dict_set(scene->groups, cur_grp.cstring, OBJ,
                             dynval(_obj_, NodeGroup_new()));
                }
                nd_grp = (NodeGroup)Dict_get(
                             scene->groups,
                             ValArray_get_at(groups, i)._str_.cstring, EMPTYVAL)
                             ._obj_;
                NodeGroup_add(nd_grp, node);
            }
        }
        return 0;
    }

    sprite_instance->scene = scene;

    if (active) {
        NodeGroup_add(scene->active_nodes, sprite_instance);
    }
    if (groups) {
        NodeGroup nd_grp = NULL;
        Lstring cur_grp = LSTRING_NULL;
        for (int i = 0; i < groups->length; i++) {
            // groups is a ValArray of strings
            if (!Dict_key_in(scene->groups,
                             ValArray_get_at(groups, i)._str_.cstring)) {
                cur_grp = ValArray_get_at(groups, i)._str_;
                Dict_set(scene->groups, cur_grp.cstring, OBJ,
                         dynval(_obj_, NodeGroup_new()));
            }
            nd_grp = (NodeGroup)Dict_get(
                         scene->groups,
                         ValArray_get_at(groups, i)._str_.cstring, EMPTYVAL)
                         ._obj_;
            NodeGroup_add(nd_grp, sprite_instance);
        }
    }
    if (start) {
        check(sprite_instance->sprite, "No sprite to set start vector");
        sprite_instance->sprite->position = startvec;
    }
    // should we check that sprite instance is in multiple draw layers?
    return 0;
error:
    return -1;
}
error_int Scene_update(Scene scene) {
    check(scene, "Scene is null");
    if (scene->paused) {
        NodeGroup pause_group =
            (NodeGroup)Dict_get(scene->groups, "paused", EMPTYVAL)._obj_;
        check(pause_group, "pause group is NULL");
        check(!NodeGroup_update(pause_group), "pause group update failed.");
    } else {
        check(scene->active_nodes, "pause group is NULL");
        check(!NodeGroup_update(scene->active_nodes),
              "active node update failed.");
    }
    return 0;
error:
    return -1;
}

error_int Scene_setup(Scene scene) {
    check(scene, "scene is NULL");
    char *group_name = NULL;
    // guarentee background exists
    check(scene->draw_layers, "scene->draw_layers is NULL");
    bool add_background_blank = false;
    if (!ValArray_has_string(scene->draw_layers, "background")) {
        add_background_blank = true;
        ValArray_insert(scene->draw_layers, 0, STR,
                        dynval(_str_, to_Lstring("background")));
    }
    if (!ValArray_has_string(scene->draw_layers, "hud")) {
        ValArray_append(scene->draw_layers, STR,
                        dynval(_str_, to_Lstring("hud")));
    }
    for (int i = 0; i < scene->draw_layers->length; i++) {
        group_name = ValArray_get_at(scene->draw_layers, i)._str_.cstring;
        Dict_set(scene->groups, group_name, OBJ,
                 dynval(_obj_, NodeGroup_new()));
    }
    if (add_background_blank) {
        ; // place node here
    }
    /*
    ``` python
    if add_background_blank:
        scene.place_node(Decal(scene, id = BG_REF), ["background"])
    scene.bg_ref = None

    for node_init in scene.init.get("nodes"):
        if not scene.bg_ref and len(scene.background.sprites()) > 0:
            scene.bg_ref = scene.background.sprites()[0]
    */
    ValArray nodes = (ValArray)Dict_get(scene->init, "nodes", EMPTYVAL)._obj_;
    check(nodes, "nodes is NULL");
    Dict node_init = NULL;
    Node node = NULL;
    for (int i = 0; i < nodes->length; i++) {
        node_init = ValArray_get_at(nodes, i)._dict_;
        check(node_init, "getting node_init from ValArray failed");
        // printf("BEFORE->");
        // Dict_debug_print(node_init);

        node = Node_from_dict(scene, node_init);
        check(node, "node from dict failed");
        // debug("placing node ID: %s", node->id.cstring);
        // printf("After->");
        // Dict_debug_print(node_init);
        check(!Scene_place_node(
                  scene, node, Dict_get(node_init, "groups", EMPTYVAL)._arr_,
                  Dict_get(node_init, "start", EMPTYVAL)._arr_,
                  Dict_get(node_init, "active", dynval(_bool_, true))._bool_),
              "Node placement failed for node %d", i);
    }
    return 0;
error:
    return -1;
}
error_int Scene_deconstruct(Scene scene) {
    check(scene, "Scene is NULL");
    check(scene->all_nodes, "scene->all_nodes is NULL");
    // if save_scene:
    //         scene.game.saved_scenes[scene.id] = scene.serialize()
    size_t length = scene->all_nodes->length;
    Node current = NULL;
    for (size_t i = 0; i < length; i++) {
        if (!scene->all_nodes->length) {
            break; // needed because sometimes delete removes more than 1 node
        }
        current =
            NodeGroup_remove(scene->all_nodes, scene->all_nodes->head->obj);
        check(current, "current is NULL");
        current->delete (current);
    }
    return 0;
error:
    return -1;
}
Node Scene_node_by_id(Scene scene, char *node_id) {
    Node node = NULL;
    Lstring id_str = LSTRING_NULL;
    check(scene, "scene is NULL");
    check(node_id, "node id is NULL");
    id_str = Lstring_new(node_id);
    for (int i = 0; i < scene->active_nodes->length; i++) {
        node = (Node)ObjList_at(scene->active_nodes, i);
        if (node && Lstring_equal(id_str, node->id))
            break;
        else
            node = NULL;
    }
error:
    id_str = Lstring_delete(id_str);
    return node;
}

Node Scene_get_player(Scene scene, int player_number) {
    Node player = NULL;
    check(scene, "Scene is NULL");
    check(!player_number, "invalid player number, got %d",
          player_number); // TEMP PLAYER MUST BE 0 for now
    NodeGroup playergroup = Dict_get(scene->groups, "player", EMPTYVAL)._obj_;
    player = ObjList_at(playergroup, player_number);
error:
    return player;
}

Node Scene_get_background(Scene scene) {
    Node background_ref = NULL;
    check(scene, "Scene is NULL");
    NodeGroup background_group =
        Dict_get(scene->groups, "background", EMPTYVAL)._obj_;
    background_ref = ObjList_at(background_group, 0);
error:
    return background_ref;
}

#ifdef __SCENE_TEST__
int main() {
    Scene scene = Scene_new(NULL, "./assets/scene/test_scene.yaml", NULL, NULL);
    Scene_setup(scene);
    // Dict_print(scene->init);
    check(!Scene_deconstruct(scene), "deconstruct failed");
    scene = Scene_delete(scene);
    return 0;
error:
    return 23;
}
#endif
