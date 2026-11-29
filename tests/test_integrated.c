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

#ifdef __SCENE_MAIN__
#include "scene.h"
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

#ifdef __YAML_PARSE_MAIN__
#include "yaml_parse.h"
#include <yaml.h>
int test_dict() {
    Dict out =
        YamlParse_process_yaml_file("./assets/scene/startup.yaml")._dict_;
    out = Dict_delete(out);
    return 0;
}

int test_init() {
    DynValue out = YamlParse_process_yaml_file("./assets/init.yaml");
    Dict dict = out._dict_;
    log_info("FINAL DICT");
    Dict_print(out._dict_);
    printf("\n");
    ValArray aspect_ratio_parts =
        Dict_get(dict, "ASPECT_RATIO", EMPTYVAL)._arr_;
    check(aspect_ratio_parts, "ValArray Failed to load.");
    ValArray_print(aspect_ratio_parts);
    printf("\n");
    Dict_delete(out._dict_);
    return 0;

error:
    Dict_delete(out._dict_);
    return -1;
}
int main() {
    test_dict();
    test_init();
    return 0;
}
#endif