#ifdef __MAIN__

#include "game.h"

#define INIT_PATH "./assets/init.yaml"

int main(int argc, char *argv[]) {
    Game game = Game_new(INIT_PATH);
    int error_state = Game_run(game);
    check(!error_state, "Game exited with error code %d", error_state);
error:
    game = Game_delete(game);
    return error_state;
}
#endif



#ifdef __DICT_MAIN__
#include "dict.h"
int test_dict() {
    log_info("compile successful");
    Dict dict = Dict_new();
    Dict dict2 = Dict_new();

    Dict_set(dict, "pickle", INT, dynval(_int_, 25));
    Dict_set(dict, "cheese", STR, dynval(_str_, Lstring_new("23")));
    Dict_set(dict, "crackers", STR,
             dynval(_str_, Lstring_new("holy guacamole")));
    Dict_set(dict, "crackers2", STR,
             dynval(_str_, Lstring_new("holy guacamole")));
    Dict_print(dict);
    Dict_delkey(dict, "pickle");
    Dict_print(dict);
    Dict_set(dict, "pickle", FLOAT, dynval(_float_, 26.2));
    Dict_print(dict);
    Dict_delkey(dict, "pickl");
    debug("getting value of pickle as %f",
          Dict_get(dict, "pickle", EMPTYVAL)._float_);
    Dict_set(dict, "cheese", OBJ, dynval(_obj_, dict));
    Dict_print(dict);
    Dict_delkey(dict, "pickle");
    Dict_delkey(dict, "cheese");
    Dict_delkey(dict, "crackers");
    Dict_print(dict);
    // dict 2
    Dict_set(dict2, "noob", INT, dynval(_int_, 25));
    Dict_set(dict2, "cheese", STR, dynval(_str_, Lstring_new("24")));
    Dict_set(dict2, "crackers", STR,
             dynval(_str_, Lstring_new("holy guacamolesdkajf")));

    Dict_print(dict);
    printf("\n\n");
    Dict_print(dict2);
    // Dict_sync_with(dict, dict2);
    log_info("new dict");
    printf("\n\n");
    Dict_print(dict);
    printf("\n\n");
    Dict_print(dict2);
    printf("\n\n");
    dict = Dict_delete(dict);

    dict2 = Dict_delete(dict2);
    return 0;
}

int main() {
    log_info("compile successful");
    test_dict();
    return 0;
}
#endif
#ifdef __ENGINE_MAIN__
#include "game.h"
int main() { return 0; }
#endif


#ifdef __SPRITE_MAIN__
#include "sprite.h"
int main() { return 0; }
#endif

#ifdef __NODE_MAIN__
#include "node.h"
#include "yaml_parse.h"
int test_node_from_dict() {
    DynValue out =
        YamlParse_process_yaml_file("./assets/scene/test_scene.yaml");
    Dict scene_init = out._dict_;
    Dict node_init =
        ValArray_get_at(Dict_get(scene_init, "nodes", EMPTYVAL)._arr_, 0)
            ._dict_;
    Node node = Node_from_dict(NULL, node_init);
    node = Node_delete(node);
    Dict_delete(scene_init);
    return 0;
}
int main() {
    NodeGroup group = NodeGroup_new();
    NodeGroup group2 = NodeGroup_new();

    Node node = Node_new();
    debug("deleting node");
    node = node->delete (node);
    debug("remaking node");
    node = Node_new();
    Node_add_child(node, Node_new());

    Node_add(node, group);
    NodeGroup_add(group2, node);
    NodeGroup_add(group, (Node)ObjList_at(node->children, 0));
    debug("group->length: %lu", group->length);
    debug("group2->length: %lu", group2->length);
    debug("killing node");
    node = Node_kill(node);
    debug("group->length: %lu", group->length);
    debug("group2->length: %lu", group2->length);
    group = NodeGroup_delete(group);
    group2 = NodeGroup_delete(group2);
    node->delete (node);
    test_node_from_dict();
    return 0;
}
#endif

