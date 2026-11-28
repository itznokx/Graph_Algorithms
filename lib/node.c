#include "node.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static char *dup_label(const char *src) {
    if (src == nullptr) {
        return nullptr;
    }
    size_t len = strlen(src) + 1;
    char *copy = malloc(len);
    if (copy == nullptr) {
        return nullptr;
    }
    memcpy(copy, src, len);
    return copy;
}

node* new_node(TYPE_VAL _val, char* _label) {
    node* aux = malloc(sizeof(node));
    if (aux == nullptr) {
        return nullptr;
    }
    aux->val = (TYPE_VAL)_val;
    aux->label = dup_label(_label);
    if (_label != nullptr && aux->label == nullptr) {
        free(aux);
        return nullptr;
    }
    aux->adj = nullptr;
    return aux;
}

listnode* get_adj(node* node_ptr) {
    if (node_ptr == nullptr) {
        return nullptr;
    }
    return node_ptr->adj;
}

void print_node_adj(node* n) {
    if (n == nullptr || n->adj == nullptr) {
        printf("Empty neighborhood.\n");
        return;
    }
    listnode* current = n->adj;
    while (current != nullptr) {
        if (current->actual != nullptr) {
            size_t type = sizeof(TYPE_VAL);
            switch (type) {
                case sizeof(int):
                    printf("Node: (%d, %s)\n", (int)current->actual->val,
                           current->actual->label ? current->actual->label : "(null)");
                    break;
                case sizeof(char):
                    printf("Node: (%c, %s)\n", (char)current->actual->val,
                           current->actual->label ? current->actual->label : "(null)");
                    break;
                default:
                    printf("Invalid node value type.\n");
                    return;
            }
        }
        current = current->next;
    }
    printf("\n");
}

char* get_label(node* n) {
    if (n == nullptr) {
        return nullptr;
    }
    return n->label;
}

TYPE_VAL get_value(node* n) {
    if (n == nullptr) {
        return (TYPE_VAL)0;
    }
    return n->val;
}

void print_node_label(node* n) {
    if (n == nullptr) {
        return;
    }
    printf("Label:%s\n", n->label != nullptr ? n->label : "(null)");
}

void print_node_value(node* n) {
    if (n == nullptr) {
        return;
    }
    size_t type = sizeof(TYPE_VAL);
    printf("size_t = %zu\n", type);
    switch (type) {
        case sizeof(int):
            printf("Node: (%d, %s)\n", (int)n->val,
                   n->label != nullptr ? n->label : "(null)");
            break;
        case sizeof(char):
            printf("Node: (%c, %s)\n", (char)n->val,
                   n->label != nullptr ? n->label : "(null)");
            break;
        default:
            printf("Invalid node value type.\n");
            return;
    }
}

node* get_neighbour_by_value(node* n, TYPE_VAL val) {
    if (n == nullptr || n->adj == nullptr) {
        return nullptr;
    }
    listnode* current = n->adj;
    while (current != nullptr) {
        if (current->actual != nullptr && current->actual->val == val) {
            return current->actual;
        }
        current = current->next;
    }
    return nullptr;
}

node* get_neighbour_by_label(node* n, char* label) {
    if (n == nullptr || n->adj == nullptr || label == nullptr) {
        return nullptr;
    }
    listnode* current = n->adj;
    while (current != nullptr) {
        if (current->actual != nullptr && current->actual->label != nullptr &&
            strcmp(current->actual->label, label) == 0) {
            return current->actual;
        }
        current = current->next;
    }
    return nullptr;
}

int insert_neighbour(node* n, node* k) {
    if (n == nullptr || k == nullptr) {
        printf("Fail to insert node.\n");
        return 1;
    }
    if (get_neighbour_by_value(n, k->val) == nullptr) {
        listnode* novo = malloc(sizeof(listnode));
        if (novo == nullptr) {
            printf("Fail to insert node.\n");
            return 1;
        }
        novo->actual = k;
        novo->next = nullptr;

        if (n->adj == nullptr) {
            n->adj = novo;
        } else {
            listnode* current = n->adj;
            while (current->next != nullptr) {
                current = current->next;
            }
            current->next = novo;
        }
        printf("Inserted node (%s) in neighbourhood of (%s)\n",
               k->label ? k->label : "(null)",
               n->label ? n->label : "(null)");
        return 0;
    }
    printf("Fail to insert node.\n");
    return 1;
}

int remove_neighbour_by_value(node* n, TYPE_VAL k) {
    if (n == nullptr || n->adj == nullptr) {
        return 1;
    }
    if (n->adj->actual != nullptr && n->adj->actual->val == k) {
        listnode* aux = n->adj;
        n->adj = n->adj->next;
        free(aux);
        return 0;
    }
    listnode* current = n->adj;
    while (current->next != nullptr) {
        if (current->next->actual != nullptr && current->next->actual->val == k) {
            listnode* aux = current->next;
            current->next = current->next->next;
            free(aux);
            return 0;
        }
        current = current->next;
    }
    return 1;
}

int remove_neighbour_by_label(node* n, char* l) {
    if (n == nullptr || n->adj == nullptr || l == nullptr) {
        return 1;
    }
    if (n->adj->actual != nullptr && n->adj->actual->label != nullptr &&
        strcmp(n->adj->actual->label, l) == 0) {
        listnode* aux = n->adj;
        n->adj = n->adj->next;
        free(aux);
        return 0;
    }
    listnode* current = n->adj;
    while (current->next != nullptr) {
        if (current->next->actual != nullptr && current->next->actual->label != nullptr &&
            strcmp(current->next->actual->label, l) == 0) {
            listnode* aux = current->next;
            current->next = current->next->next;
            free(aux);
            return 0;
        }
        current = current->next;
    }
    return 1;
}

void change_index(node* n, TYPE_VAL v) {
    if (n == nullptr) {
        return;
    }
    n->val = v;
}

void change_label(node* n, char* l) {
    if (n == nullptr) {
        return;
    }
    char* nova = dup_label(l);
    if (l != nullptr && nova == nullptr) {
        return;
    }
    free(n->label);
    n->label = nova;
}

int free_adj(node* n) {
    if (n == nullptr || n->adj == nullptr) {
        return 1;
    }
    listnode* current = n->adj;
    while (current != nullptr) {
        listnode* next = current->next;
        free(current);
        current = next;
    }
    n->adj = nullptr;
    return 0;
}