#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Cria um nó genérico */
ASTNode* ast_criar_no(TipoNo tipo, int linha) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    if (!node) {
        fprintf(stderr, "Erro: falha ao alocar memória para nó da AST\n");
        exit(1);
    }

    node->tipo = tipo;
    node->linha = linha;
    node->tipo_dado = 0;
    node->lexema = NULL;
    node->valor_int = 0;
    node->valor_char = '\0';
    node->filho1 = NULL;
    node->filho2 = NULL;
    node->filho3 = NULL;
    node->filho4 = NULL;
    node->proximo = NULL;

    return node;
}

/* Cria um nó para identificador */
ASTNode* ast_criar_id(char *nome, int linha) {
    ASTNode *node = ast_criar_no(AST_EXPR_ID, linha);
    node->lexema = strdup(nome);
    return node;
}

/* Cria um nó para constante inteira */
ASTNode* ast_criar_int(int valor, int linha) {
    ASTNode *node = ast_criar_no(AST_EXPR_INT, linha);
    node->valor_int = valor;
    node->tipo_dado = TYPE_INT;
    return node;
}

/* Cria um nó para constante de caractere */
ASTNode* ast_criar_char(char valor, int linha) {
    ASTNode *node = ast_criar_no(AST_EXPR_CHAR, linha);
    node->valor_char = valor;
    node->tipo_dado = TYPE_CHAR;
    return node;
}

/* Cria um nó para string (usado em escreva) */
ASTNode* ast_criar_string(char *str, int linha) {
    ASTNode *node = ast_criar_no(AST_CMD_ESCREVA_STR, linha);
    node->lexema = strdup(str);
    return node;
}

/* Cria um nó para operador binário */
ASTNode* ast_criar_binario(TipoNo op, ASTNode *esq, ASTNode *dir, int linha) {
    ASTNode *node = ast_criar_no(op, linha);
    node->filho1 = esq;
    node->filho2 = dir;
    return node;
}

/* Cria um nó para operador unário */
ASTNode* ast_criar_unario(TipoNo op, ASTNode *expr, int linha) {
    ASTNode *node = ast_criar_no(op, linha);
    node->filho1 = expr;
    return node;
}

/* Cria um nó para atribuição */
ASTNode* ast_criar_atribuicao(char *id, ASTNode *expr, int linha) {
    ASTNode *node = ast_criar_no(AST_CMD_ATRIB, linha);
    node->lexema = strdup(id);
    node->filho1 = expr;
    return node;
}

/* Cria um nó para chamada de função */
ASTNode* ast_criar_chamada(char *id, ASTNode *args, int linha) {
    ASTNode *node = ast_criar_no(AST_EXPR_CHAMADA, linha);
    node->lexema = strdup(id);
    node->filho1 = args;
    return node;
}

/* Cria um nó para comando se */
ASTNode* ast_criar_se(ASTNode *cond, ASTNode *entao, ASTNode *senao, int linha) {
    TipoNo tipo = senao ? AST_CMD_SE_SENAO : AST_CMD_SE;
    ASTNode *node = ast_criar_no(tipo, linha);
    node->filho1 = cond;
    node->filho2 = entao;
    node->filho3 = senao;
    return node;
}

/* Cria um nó para comando enquanto */
ASTNode* ast_criar_enquanto(ASTNode *cond, ASTNode *corpo, int linha) {
    ASTNode *node = ast_criar_no(AST_CMD_ENQUANTO, linha);
    node->filho1 = cond;
    node->filho2 = corpo;
    return node;
}

/* Cria um nó para declaração de variável */
ASTNode* ast_criar_decl_var(int tipo, ASTNode *lista_ids, int linha) {
    ASTNode *node = ast_criar_no(AST_DECL_VAR, linha);
    node->tipo_dado = tipo;
    node->filho1 = lista_ids;
    return node;
}

/* Cria um nó para declaração de função */
ASTNode* ast_criar_decl_func(int tipo, char *nome, ASTNode *params, ASTNode *bloco, int linha) {
    ASTNode *node = ast_criar_no(AST_DECL_FUNC, linha);
    node->tipo_dado = tipo;
    node->lexema = strdup(nome);
    node->filho1 = params;  /* Lista de parâmetros */
    node->filho2 = bloco;   /* Corpo da função */
    return node;
}

/* Cria um nó para parâmetro */
ASTNode* ast_criar_param(int tipo, char *nome, int linha) {
    ASTNode *node = ast_criar_no(AST_PARAM, linha);
    node->tipo_dado = tipo;
    node->lexema = strdup(nome);
    return node;
}

/* Cria um nó para bloco */
ASTNode* ast_criar_bloco(ASTNode *decl_vars, ASTNode *comandos, int linha) {
    ASTNode *node = ast_criar_no(AST_BLOCO, linha);
    node->filho1 = decl_vars;
    node->filho2 = comandos;
    return node;
}

/* Cria um nó para o programa */
ASTNode* ast_criar_programa(ASTNode *decl_func_var, ASTNode *bloco_principal, int linha) {
    ASTNode *node = ast_criar_no(AST_PROGRAMA, linha);
    node->filho1 = decl_func_var;
    node->filho2 = bloco_principal;
    return node;
}

/* Adiciona um nó a uma lista */
ASTNode* ast_adicionar_lista(ASTNode *lista, ASTNode *novo) {
    if (!novo) return lista;
    if (!lista) return novo;

    /* Encontra o último nó da lista */
    ASTNode *ultimo = lista;
    while (ultimo->proximo) {
        ultimo = ultimo->proximo;
    }
    ultimo->proximo = novo;
    return lista;
}

/* Libera a memória da AST recursivamente */
void ast_liberar(ASTNode *raiz) {
    if (!raiz) return;

    /* Libera filhos */
    ast_liberar(raiz->filho1);
    ast_liberar(raiz->filho2);
    ast_liberar(raiz->filho3);
    ast_liberar(raiz->filho4);
    ast_liberar(raiz->proximo);

    /* Libera lexema se existir */
    if (raiz->lexema) {
        free(raiz->lexema);
    }

    /* Libera o próprio nó */
    free(raiz);
}

/* Obtém o nome do tipo de nó (para debug) */
static const char* ast_tipo_nome(TipoNo tipo) {
    switch (tipo) {
        case AST_PROGRAMA: return "PROGRAMA";
        case AST_DECL_VAR: return "DECL_VAR";
        case AST_DECL_FUNC: return "DECL_FUNC";
        case AST_PARAM: return "PARAM";
        case AST_BLOCO: return "BLOCO";
        case AST_CMD_VAZIO: return "CMD_VAZIO";
        case AST_CMD_ATRIB: return "CMD_ATRIB";
        case AST_CMD_SE: return "CMD_SE";
        case AST_CMD_SE_SENAO: return "CMD_SE_SENAO";
        case AST_CMD_ENQUANTO: return "CMD_ENQUANTO";
        case AST_CMD_RETORNE: return "CMD_RETORNE";
        case AST_CMD_LEIA: return "CMD_LEIA";
        case AST_CMD_ESCREVA: return "CMD_ESCREVA";
        case AST_CMD_ESCREVA_STR: return "CMD_ESCREVA_STR";
        case AST_CMD_NOVALINHA: return "CMD_NOVALINHA";
        case AST_LISTA_CMD: return "LISTA_CMD";
        case AST_EXPR_ID: return "EXPR_ID";
        case AST_EXPR_INT: return "EXPR_INT";
        case AST_EXPR_CHAR: return "EXPR_CHAR";
        case AST_EXPR_CHAMADA: return "EXPR_CHAMADA";
        case AST_OP_OU: return "OP_OU";
        case AST_OP_E: return "OP_E";
        case AST_OP_EQ: return "OP_EQ";
        case AST_OP_NEQ: return "OP_NEQ";
        case AST_OP_LT: return "OP_LT";
        case AST_OP_GT: return "OP_GT";
        case AST_OP_LEQ: return "OP_LEQ";
        case AST_OP_GEQ: return "OP_GEQ";
        case AST_OP_SOMA: return "OP_SOMA";
        case AST_OP_SUB: return "OP_SUB";
        case AST_OP_MUL: return "OP_MUL";
        case AST_OP_DIV: return "OP_DIV";
        case AST_OP_NEG: return "OP_NEG";
        case AST_OP_NOT: return "OP_NOT";
        case AST_LISTA_DECL_VAR: return "LISTA_DECL_VAR";
        case AST_LISTA_DECL_FUNC: return "LISTA_DECL_FUNC";
        case AST_LISTA_PARAM: return "LISTA_PARAM";
        case AST_LISTA_ARG: return "LISTA_ARG";
        default: return "DESCONHECIDO";
    }
}

/* Imprime a AST ( */
void ast_imprimir(ASTNode *raiz, int nivel) {
    if (!raiz) return;

    /* Imprime indentação */
    for (int i = 0; i < nivel; i++) {
        printf("  ");
    }

    /* Imprime informações do nó */
    printf("%s", ast_tipo_nome(raiz->tipo));
    if (raiz->lexema) {
        printf(" (%s)", raiz->lexema);
    }
    if (raiz->tipo == AST_EXPR_INT) {
        printf(" (%d)", raiz->valor_int);
    }
    if (raiz->tipo == AST_EXPR_CHAR) {
        printf(" ('%c')", raiz->valor_char);
    }
    printf(" [linha %d]\n", raiz->linha);

    /* Imprime filhos */
    ast_imprimir(raiz->filho1, nivel + 1);
    ast_imprimir(raiz->filho2, nivel + 1);
    ast_imprimir(raiz->filho3, nivel + 1);
    ast_imprimir(raiz->filho4, nivel + 1);

    /* Imprime próximo da lista */
    ast_imprimir(raiz->proximo, nivel);
}
