#ifndef AST_H
#define AST_H

#include "../symbol_table/symbol_table.h"

/* Tipos de nós da AST */
typedef enum {
    /* Programa e Declarações */
    AST_PROGRAMA,
    AST_DECL_VAR,
    AST_DECL_FUNC,
    AST_PARAM,
    AST_BLOCO,

    /* Comandos */
    AST_CMD_VAZIO,
    AST_CMD_ATRIB,
    AST_CMD_SE,
    AST_CMD_SE_SENAO,
    AST_CMD_ENQUANTO,
    AST_CMD_RETORNE,
    AST_CMD_LEIA,
    AST_CMD_ESCREVA,
    AST_CMD_ESCREVA_STR,
    AST_CMD_NOVALINHA,
    AST_LISTA_CMD,

    /* Expressões */
    AST_EXPR_ID,
    AST_EXPR_INT,
    AST_EXPR_CHAR,
    AST_EXPR_CHAMADA,

    /* Operadores Binários */
    AST_OP_OU,
    AST_OP_E,
    AST_OP_EQ,
    AST_OP_NEQ,
    AST_OP_LT,
    AST_OP_GT,
    AST_OP_LEQ,
    AST_OP_GEQ,
    AST_OP_SOMA,
    AST_OP_SUB,
    AST_OP_MUL,
    AST_OP_DIV,

    /* Operadores Unários */
    AST_OP_NEG,
    AST_OP_NOT,

    /* Listas */
    AST_LISTA_DECL_VAR,
    AST_LISTA_DECL_FUNC,
    AST_LISTA_PARAM,
    AST_LISTA_ARG
} TipoNo;

/* Nó da AST */
typedef struct ASTNode {
    TipoNo tipo;
    int linha;
    int tipo_dado;      /* TYPE_INT ou TYPE_CHAR */
    char *lexema;       /* Para identificadores e constantes */
    int valor_int;      /* Para constantes inteiras */
    char valor_char;    /* Para constantes de caractere */

    struct ASTNode *filho1;
    struct ASTNode *filho2;
    struct ASTNode *filho3;  /* Para 'se-entao-senao' e declarações de funções */
    struct ASTNode *filho4;  /* Para declarações de funções (lista de parâmetros) */
    struct ASTNode *proximo; /* Para listas */
} ASTNode;

/* Funções para criar nós */
ASTNode* ast_criar_no(TipoNo tipo, int linha);
ASTNode* ast_criar_id(char *nome, int linha);
ASTNode* ast_criar_int(int valor, int linha);
ASTNode* ast_criar_char(char valor, int linha);
ASTNode* ast_criar_string(char *str, int linha);
ASTNode* ast_criar_binario(TipoNo op, ASTNode *esq, ASTNode *dir, int linha);
ASTNode* ast_criar_unario(TipoNo op, ASTNode *expr, int linha);
ASTNode* ast_criar_atribuicao(char *id, ASTNode *expr, int linha);
ASTNode* ast_criar_chamada(char *id, ASTNode *args, int linha);
ASTNode* ast_criar_se(ASTNode *cond, ASTNode *entao, ASTNode *senao, int linha);
ASTNode* ast_criar_enquanto(ASTNode *cond, ASTNode *corpo, int linha);
ASTNode* ast_criar_decl_var(int tipo, ASTNode *lista_ids, int linha);
ASTNode* ast_criar_decl_func(int tipo, char *nome, ASTNode *params, ASTNode *bloco, int linha);
ASTNode* ast_criar_param(int tipo, char *nome, int linha);
ASTNode* ast_criar_bloco(ASTNode *decl_vars, ASTNode *comandos, int linha);
ASTNode* ast_criar_programa(ASTNode *decl_func_var, ASTNode *bloco_principal, int linha);

/* Função para adicionar nó a uma lista */
ASTNode* ast_adicionar_lista(ASTNode *lista, ASTNode *novo);

/* Função para liberar a AST */
void ast_liberar(ASTNode *raiz);

/* Função para imprimir a AST (debug) */
void ast_imprimir(ASTNode *raiz, int nivel);

#endif /* AST_H */
