#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include <stdbool.h>

#define HASH_SIZE 211


typedef enum { TYPE_INT = 1, TYPE_CHAR = 2 } VarType;


typedef enum { ENTRY_VAR, ENTRY_PARAM, ENTRY_FUNC } EntryKind;

// Estrutura para parâmetros de função
typedef struct Param {
    char *name;
    int type;
    int position;
    struct Param *next;
} Param;

// Entrada na tabela de símbolos
typedef struct SymEntry {
    char *name;
    EntryKind kind;
    int type;           // Tipo da variável/parâmetro ou tipo de retorno da função
    int position;       // Posição na lista de declaração
    int numArgs;        // Número de argumentos (para funções)
    Param *params;      // Lista de parâmetros (para funções)
    struct SymEntry *next;
} SymEntry;

// Escopo, uma tabela hash
typedef struct Scope {
    SymEntry *table[HASH_SIZE];
    struct Scope *next;  // Ponteiro para o escopo anterior (pai)
} Scope;

// Pilha de escopos
typedef struct SymStack {
    Scope *top;
} SymStack;

// Funções da pilha de tabela de símbolos
void symstack_init(SymStack *s);
void symstack_push(SymStack *s);
void symstack_pop(SymStack *s);
void symstack_destroy(SymStack *s);

// Funções de busca
SymEntry* symstack_lookup(SymStack *s, const char *name);
SymEntry* symstack_lookup_current_scope(SymStack *s, const char *name);

// Funções de inserção
bool symstack_insert_var(SymStack *s, const char *name, int type, int position);
bool symstack_insert_param(SymStack *s, const char *name, int type, int position);
bool symstack_insert_func(SymStack *s, const char *name, int numArgs, int returnType, Param *params);

// Funções auxiliares para parâmetros
Param* param_create(const char *name, int type, int position);
void param_list_free(Param *params);

#endif // SYMBOL_TABLE_H
