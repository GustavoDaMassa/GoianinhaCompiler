#include "symbol_table.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Função hash djb2
static unsigned hash(const char *s) {
    unsigned long hash = 5381;
    int c;
    while ((c = *s++))
        hash = ((hash << 5) + hash) + c;
    return hash % HASH_SIZE;
}

// Inicializa a pilha de escopos
void symstack_init(SymStack *s) {
    s->top = NULL;
    symstack_push(s);  // Cria escopo global
}

// Empilha um novo escopo
void symstack_push(SymStack *s) {
    Scope *new_scope = (Scope*)malloc(sizeof(Scope));
    if (!new_scope) {
        perror("malloc");
        exit(1);
    }
    for (int i = 0; i < HASH_SIZE; i++) {
        new_scope->table[i] = NULL;
    }
    new_scope->next = s->top;
    s->top = new_scope;
}

// Desempilha o escopo do topo
void symstack_pop(SymStack *s) {
    if (!s->top) return;

    Scope *scope_to_pop = s->top;
    s->top = scope_to_pop->next;

    /* Libera todas as entradas do escopo */
    for (int i = 0; i < HASH_SIZE; i++) {
        SymEntry *entry = scope_to_pop->table[i];
        while (entry) {
            SymEntry *next_entry = entry->next;
            free(entry->name);
            if (entry->kind == ENTRY_FUNC) {
                param_list_free(entry->params);
            }
            free(entry);
            entry = next_entry;
        }
    }
    free(scope_to_pop);
}

// Destrói toda a pilha de escopos
void symstack_destroy(SymStack *s) {
    while (s->top) {
        symstack_pop(s);
    }
}

// Busca um nome em toda a pilha de escopos
SymEntry* symstack_lookup(SymStack *s, const char *name) {
    Scope *current_scope = s->top;
    unsigned key = hash(name);
    
    while (current_scope) {
        SymEntry *entry = current_scope->table[key];
        while (entry) {
            if (strcmp(entry->name, name) == 0) {
                return entry;
            }
            entry = entry->next;
        }
        current_scope = current_scope->next;
    }
    return NULL;
}

// Busca um nome apenas no escopo atual
SymEntry* symstack_lookup_current_scope(SymStack *s, const char *name) {
    if (!s->top) return NULL;
    
    unsigned key = hash(name);
    SymEntry *entry = s->top->table[key];
    
    while (entry) {
        if (strcmp(entry->name, name) == 0) {
            return entry;
        }
        entry = entry->next;
    }
    return NULL;
}

// Função auxiliar para inserir entrada
static bool symstack_insert(SymStack *s, SymEntry* new_entry) {
    if (!s->top) return false;

    unsigned key = hash(new_entry->name);
    
    // Verifica se já existe no escopo atual
    SymEntry *entry = s->top->table[key];
    while (entry) {
        if (strcmp(entry->name, new_entry->name) == 0) {
            return false;  // Nome já existe neste escopo
        }
        entry = entry->next;
    }

    // Insere no início da lista
    new_entry->next = s->top->table[key];
    s->top->table[key] = new_entry;
    return true;
}

// Insere uma variável
bool symstack_insert_var(SymStack *s, const char *name, int type, int position) {
    SymEntry *new_entry = (SymEntry*)malloc(sizeof(SymEntry));
    if (!new_entry) {
        perror("malloc");
        exit(1);
    }
    new_entry->name = strdup(name);
    new_entry->kind = ENTRY_VAR;
    new_entry->type = type;
    new_entry->position = position;
    new_entry->numArgs = 0;
    new_entry->params = NULL;
    new_entry->next = NULL;
    
    if (!symstack_insert(s, new_entry)) {
        free(new_entry->name);
        free(new_entry);
        return false;
    }
    return true;
}

// Insere um parâmetro
bool symstack_insert_param(SymStack *s, const char *name, int type, int position) {
    SymEntry *new_entry = (SymEntry*)malloc(sizeof(SymEntry));
    if (!new_entry) {
        perror("malloc");
        exit(1);
    }
    new_entry->name = strdup(name);
    new_entry->kind = ENTRY_PARAM;
    new_entry->type = type;
    new_entry->position = position;
    new_entry->numArgs = 0;
    new_entry->params = NULL;
    new_entry->next = NULL;

    if (!symstack_insert(s, new_entry)) {
        free(new_entry->name);
        free(new_entry);
        return false;
    }
    return true;
}

// Insere uma função
bool symstack_insert_func(SymStack *s, const char *name, int numArgs, int returnType, Param *params) {
    SymEntry *new_entry = (SymEntry*)malloc(sizeof(SymEntry));
    if (!new_entry) {
        perror("malloc");
        exit(1);
    }
    new_entry->name = strdup(name);
    new_entry->kind = ENTRY_FUNC;
    new_entry->type = returnType;
    new_entry->position = -1;
    new_entry->numArgs = numArgs;
    new_entry->params = params;
    new_entry->next = NULL;

    if (!symstack_insert(s, new_entry)) {
        free(new_entry->name);
        free(new_entry);
        return false;
    }
    return true;
}

// Cria um parâmetro
Param* param_create(const char *name, int type, int position) {
    Param *p = (Param*)malloc(sizeof(Param));
    if (!p) {
        perror("malloc");
        exit(1);
    }
    p->name = strdup(name);
    p->type = type;
    p->position = position;
    p->next = NULL;
    return p;
}

// Libera lista de parâmetros
void param_list_free(Param *params) {
    while (params) {
        Param *next = params->next;
        free(params->name);
        free(params);
        params = next;
    }
}
