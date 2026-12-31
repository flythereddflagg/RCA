

#include "node.h"
#include "nodelist.h"

NodeGroup NodeGroup_new() { return ObjList_new(); }
NodeGroup NodeGroup_delete(NodeGroup group) { return ObjList_delete(group); }

error_int NodeGroup_add(NodeGroup group, Node node) {
    check(group, "group is NULL");
    check(node, "node is NULL");
    check(!ObjList_push(group, node), "group add failed");
    check(!ObjList_push(node->groups, group), "node add group failed");
    return 0;
error:
    return -1;
}

Node NodeGroup_remove(NodeGroup group, Node node) {
    check(group, "group is NULL");
    check(node, "node is NULL");
    Node out = (Node)ObjList_remove(group, node);
    check(out, "group remove failed");
    check(ObjList_remove(node->groups, group), "node remove group failed.");
    return out;
error:
    return NULL;
}
bool NodeGroup_has(NodeGroup group, Node node) {
    return ObjList_has(group, node);
}
error_int NodeGroup_update(NodeGroup group) {
    check(group, "group is NULL");
    Lnode current = group->head;
    Node node = NULL;
    for (size_t i = 0; i < group->length; i++) {
        check(current, "current Lnode is NULL at postition %lu", i);
        node = (Node)current->obj;
        check(!node->update(node), "Node <" LSTRING_FMT "> failed to update",
              Lstring_format(node->id));
        current = current->next;
    }
    return 0;
error:
    return -1;
}
error_int NodeGroup_draw(NodeGroup group, Node surface) { return 0; }

#ifdef __NODEGROUP_TEST__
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
