

#include <stdlib.h>
#include <stdio.h>

#include "lex/token.h"
#include "lex/token_types.h"
#include "lex/queue.h"
#include "util/util.h"

Node* create_node(Token* value) {
    Node* node = (Node*) malloc(sizeof(Node));

    if (node == NULL) {
        return NULL;
    }

    node->value = value;
    node->prev = NULL;

    return node;
}

Queue* create_queue() {
    Queue* queue = (Queue*) malloc(sizeof(Queue));

    if (queue == NULL) {
        return NULL;
    }

    queue->first = NULL;

    return queue;
}

void push(Queue* queue, Token* value) {
    if (queue->first == NULL) {
        queue->first = create_node(value);
        return;
    }

    Node* current_node = queue->first;

    while (current_node->prev != NULL) {
        current_node = current_node->prev;
    }

    current_node->prev = create_node(value);
}

Node* pop(Queue* queue) {
    if(queue->first == NULL) return NULL;

    Node* node = queue->first;
    queue->first = queue->first->prev;
    return node;
}

int size(Queue* queue) {
    int cont = 0;

    Node* current = queue->first;

    while(current != NULL) {
        cont++;
        current = current->prev;
    }

    return cont;
}

void forEach(Queue* queue, void (*func)(Node* node)) {
    if(DEBUG_ON == 0) return;
    Node* current = queue->first;

    while(current != NULL) {
        func(current);
        current = current->prev;
    }
}

void printTokens(Node* node) {
    if(DEBUG_ON == 0) return;
    printf("\n{ value: '%s' | type: %s }\n", node->value->value, getTypeName(node->value->type));
}