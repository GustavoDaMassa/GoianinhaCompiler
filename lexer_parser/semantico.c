#include "semantico.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Variáveis globais para análise semântica */
static SymStack symstack;
static int erro_encontrado = 0;
static int tipo_func_atual = 0; /* Tipo de retorno da função sendo analisada */
static char *nome_func_atual = NULL; /* Nome da função sendo analisada */

/* Protótipos de funções auxiliares */
static int analisar_no(ASTNode *no);
static int analisar_expr(ASTNode *expr);
static int analisar_comando(ASTNode *cmd);
static int analisar_lista(ASTNode *lista, int (*func)(ASTNode*));
static void reportar_erro(const char *msg, int linha);

void semantico_init() {
    symstack_init(&symstack);
    erro_encontrado = 0;
    tipo_func_atual = 0;
    nome_func_atual = NULL;
}

SymStack* semantico_get_symstack() {
    return &symstack;
}

void semantico_destroy() {
    symstack_destroy(&symstack);
    if (nome_func_atual) {
        free(nome_func_atual);
        nome_func_atual = NULL;
    }
}

static void reportar_erro(const char *msg, int linha) {
    fprintf(stderr, "ERRO: %s %d\n", msg, linha);
    erro_encontrado = 1;
}

/* Analisa declarações de variáveis/funções globais */
static int analisar_decl_func_var(ASTNode *no) {
    if (!no) return 0;

    /* Processa lista de declarações */
    ASTNode *atual = no;
    while (atual) {
        if (atual->tipo == AST_DECL_VAR) {
            /* Declaração de variável(is) */
            int tipo = atual->tipo_dado;
            ASTNode *id_list = atual->filho1;
            int pos = 0;

            /* Insere cada variável na tabela */
            ASTNode *id = id_list;
            while (id) {
                if (symstack_lookup_current_scope(&symstack, id->lexema)) {
                    char msg[256];
                    snprintf(msg, sizeof(msg), "variavel '%s' ja declarada", id->lexema);
                    reportar_erro(msg, id->linha);
                } else {
                    symstack_insert_var(&symstack, id->lexema, tipo, pos++);
                }
                id = id->proximo;
            }
        } else if (atual->tipo == AST_DECL_FUNC) {
            /* Declaração de função */
            int tipo_ret = atual->tipo_dado;
            char *nome = atual->lexema;
            ASTNode *params = atual->filho1;
            ASTNode *bloco = atual->filho2;

            /* Verifica se já existe */
            if (symstack_lookup_current_scope(&symstack, nome)) {
                char msg[256];
                snprintf(msg, sizeof(msg), "funcao '%s' ja declarada", nome);
                reportar_erro(msg, atual->linha);
            } else {
                /* Conta parâmetros e cria lista */
                int num_args = 0;
                Param *param_list = NULL;
                Param *ultimo_param = NULL;

                ASTNode *p = params;
                int param_pos = 0;
                while (p) {
                    Param *novo_param = param_create(p->lexema, p->tipo_dado, param_pos++);
                    if (!param_list) {
                        param_list = novo_param;
                    } else {
                        ultimo_param->next = novo_param;
                    }
                    ultimo_param = novo_param;
                    num_args++;
                    p = p->proximo;
                }

                /* Insere função na tabela */
                symstack_insert_func(&symstack, nome, num_args, tipo_ret, param_list);

                /* Cria novo escopo para o corpo da função */
                symstack_push(&symstack);

                /* Insere parâmetros no escopo da função */
                p = params;
                param_pos = 0;
                while (p) {
                    if (symstack_lookup_current_scope(&symstack, p->lexema)) {
                        char msg[256];
                        snprintf(msg, sizeof(msg), "parametro '%s' ja declarado", p->lexema);
                        reportar_erro(msg, p->linha);
                    } else {
                        symstack_insert_param(&symstack, p->lexema, p->tipo_dado, param_pos++);
                    }
                    p = p->proximo;
                }

                /* Analisa o bloco da função (declarações de variáveis e comandos) */
                tipo_func_atual = tipo_ret;
                nome_func_atual = strdup(nome);

                /* Analisa declarações de variáveis locais do bloco */
                if (bloco && bloco->tipo == AST_BLOCO) {
                    ASTNode *decl_vars = bloco->filho1;
                    ASTNode *atual_var = decl_vars;
                    while (atual_var) {
                        if (atual_var->tipo == AST_DECL_VAR) {
                            int tipo = atual_var->tipo_dado;
                            ASTNode *id_list = atual_var->filho1;
                            int pos = 0;

                            ASTNode *id = id_list;
                            while (id) {
                                if (symstack_lookup_current_scope(&symstack, id->lexema)) {
                                    char msg[256];
                                    snprintf(msg, sizeof(msg), "variavel '%s' ja declarada neste escopo", id->lexema);
                                    reportar_erro(msg, id->linha);
                                } else {
                                    symstack_insert_var(&symstack, id->lexema, tipo, pos++);
                                }
                                id = id->proximo;
                            }
                        }
                        atual_var = atual_var->proximo;
                    }

                    /* Analisa comandos do bloco */
                    ASTNode *comandos = bloco->filho2;
                    ASTNode *atual_cmd = comandos;
                    while (atual_cmd) {
                        analisar_no(atual_cmd);
                        atual_cmd = atual_cmd->proximo;
                    }
                }

                free(nome_func_atual);
                nome_func_atual = NULL;

                /* Remove escopo da função */
                symstack_pop(&symstack);
            }
        }
        atual = atual->proximo;
    }

    return 0;
}

/* Analisa um bloco */
static int analisar_bloco(ASTNode *bloco) {
    if (!bloco || bloco->tipo != AST_BLOCO) return 0;

    /* Cria novo escopo */
    symstack_push(&symstack);

    /* Analisa declarações de variáveis locais */
    ASTNode *decl_vars = bloco->filho1;
    ASTNode *atual = decl_vars;
    while (atual) {
        if (atual->tipo == AST_DECL_VAR) {
            int tipo = atual->tipo_dado;
            ASTNode *id_list = atual->filho1;
            int pos = 0;

            ASTNode *id = id_list;
            while (id) {
                if (symstack_lookup_current_scope(&symstack, id->lexema)) {
                    char msg[256];
                    snprintf(msg, sizeof(msg), "variavel '%s' ja declarada neste escopo", id->lexema);
                    reportar_erro(msg, id->linha);
                } else {
                    symstack_insert_var(&symstack, id->lexema, tipo, pos++);
                }
                id = id->proximo;
            }
        }
        atual = atual->proximo;
    }

    /* Analisa comandos */
    ASTNode *comandos = bloco->filho2;
    atual = comandos;
    while (atual) {
        analisar_no(atual);
        atual = atual->proximo;
    }

    /* Remove escopo */
    symstack_pop(&symstack);

    return 0;
}

/* Analisa uma expressão e retorna seu tipo */
static int analisar_expr(ASTNode *expr) {
    if (!expr) return 0;

    switch (expr->tipo) {
        case AST_EXPR_ID: {
            /* Verifica se a variável foi declarada */
            SymEntry *entry = symstack_lookup(&symstack, expr->lexema);
            if (!entry) {
                char msg[256];
                snprintf(msg, sizeof(msg), "variavel '%s' nao declarada", expr->lexema);
                reportar_erro(msg, expr->linha);
                expr->tipo_dado = TYPE_INT; /* Assume int para continuar */
            } else if (entry->kind == ENTRY_FUNC) {
                char msg[256];
                snprintf(msg, sizeof(msg), "'%s' e uma funcao, nao uma variavel", expr->lexema);
                reportar_erro(msg, expr->linha);
                expr->tipo_dado = entry->type;
            } else {
                expr->tipo_dado = entry->type;
            }
            return expr->tipo_dado;
        }

        case AST_EXPR_INT:
            expr->tipo_dado = TYPE_INT;
            return TYPE_INT;

        case AST_EXPR_CHAR:
            expr->tipo_dado = TYPE_CHAR;
            return TYPE_CHAR;

        case AST_EXPR_CHAMADA: {
            /* Verifica se a função foi declarada */
            SymEntry *entry = symstack_lookup(&symstack, expr->lexema);
            if (!entry) {
                char msg[256];
                snprintf(msg, sizeof(msg), "funcao '%s' nao declarada", expr->lexema);
                reportar_erro(msg, expr->linha);
                expr->tipo_dado = TYPE_INT;
                return TYPE_INT;
            }

            if (entry->kind != ENTRY_FUNC) {
                char msg[256];
                snprintf(msg, sizeof(msg), "'%s' nao e uma funcao", expr->lexema);
                reportar_erro(msg, expr->linha);
                expr->tipo_dado = entry->type;
                return entry->type;
            }

            /* Verifica número de argumentos */
            int num_args = 0;
            ASTNode *arg = expr->filho1;
            while (arg) {
                num_args++;
                arg = arg->proximo;
            }

            if (num_args != entry->numArgs) {
                char msg[256];
                snprintf(msg, sizeof(msg), "funcao '%s' espera %d argumentos, mas recebeu %d",
                        expr->lexema, entry->numArgs, num_args);
                reportar_erro(msg, expr->linha);
            } else {
                /* Verifica tipos dos argumentos */
                arg = expr->filho1;
                Param *param = entry->params;
                int arg_num = 1;

                while (arg && param) {
                    int tipo_arg = analisar_expr(arg);
                    if (tipo_arg != param->type) {
                        char msg[256];
                        snprintf(msg, sizeof(msg),
                                "tipo do argumento %d incompativel na chamada de '%s'",
                                arg_num, expr->lexema);
                        reportar_erro(msg, arg->linha);
                    }
                    arg = arg->proximo;
                    param = param->next;
                    arg_num++;
                }
            }

            expr->tipo_dado = entry->type;
            return entry->type;
        }

        case AST_OP_OU:
        case AST_OP_E:
        case AST_OP_EQ:
        case AST_OP_NEQ:
        case AST_OP_LT:
        case AST_OP_GT:
        case AST_OP_LEQ:
        case AST_OP_GEQ: {
            int tipo_esq = analisar_expr(expr->filho1);
            int tipo_dir = analisar_expr(expr->filho2);

            /* Operadores relacionais e lógicos retornam int */
            if (tipo_esq != tipo_dir) {
                reportar_erro("tipos incompativeis em operacao relacional/logica", expr->linha);
            }
            expr->tipo_dado = TYPE_INT;
            return TYPE_INT;
        }

        case AST_OP_SOMA:
        case AST_OP_SUB:
        case AST_OP_MUL:
        case AST_OP_DIV: {
            int tipo_esq = analisar_expr(expr->filho1);
            int tipo_dir = analisar_expr(expr->filho2);

            if (tipo_esq != TYPE_INT || tipo_dir != TYPE_INT) {
                reportar_erro("operadores aritmeticos requerem operandos do tipo int", expr->linha);
            }
            expr->tipo_dado = TYPE_INT;
            return TYPE_INT;
        }

        case AST_OP_NEG:
            analisar_expr(expr->filho1);
            if (expr->filho1->tipo_dado != TYPE_INT) {
                reportar_erro("operador unario '-' requer operando do tipo int", expr->linha);
            }
            expr->tipo_dado = TYPE_INT;
            return TYPE_INT;

        case AST_OP_NOT:
            analisar_expr(expr->filho1);
            expr->tipo_dado = TYPE_INT;
            return TYPE_INT;

        case AST_CMD_ATRIB: {
            /* Atribuição pode aparecer como expressão (atribuição encadeada) */
            return analisar_comando(expr);
        }

        default:
            return 0;
    }
}

/* Analisa um comando */
static int analisar_comando(ASTNode *cmd) {
    if (!cmd) return 0;

    switch (cmd->tipo) {
        case AST_CMD_VAZIO:
            break;

        case AST_CMD_ATRIB: {
            /* Verifica se a variável existe */
            SymEntry *entry = symstack_lookup(&symstack, cmd->lexema);
            if (!entry) {
                char msg[256];
                snprintf(msg, sizeof(msg), "variavel '%s' nao declarada", cmd->lexema);
                reportar_erro(msg, cmd->linha);
                cmd->tipo_dado = TYPE_INT; /* Assume int para continuar */
            } else if (entry->kind == ENTRY_FUNC) {
                char msg[256];
                snprintf(msg, sizeof(msg), "nao e possivel atribuir a funcao '%s'", cmd->lexema);
                reportar_erro(msg, cmd->linha);
                cmd->tipo_dado = entry->type;
            } else {
                int tipo_expr = analisar_expr(cmd->filho1);
                if (entry->type != tipo_expr && tipo_expr != 0) {
                    reportar_erro("tipos incompativeis na atribuicao", cmd->linha);
                }
                cmd->tipo_dado = entry->type; /* Atribuição retorna o tipo da variável */
            }
            return cmd->tipo_dado;
        }

        case AST_CMD_SE:
        case AST_CMD_SE_SENAO:
            analisar_expr(cmd->filho1); /* condição */
            analisar_no(cmd->filho2);   /* então */
            if (cmd->filho3) {
                analisar_no(cmd->filho3); /* senão */
            }
            break;

        case AST_CMD_ENQUANTO:
            analisar_expr(cmd->filho1); /* condição */
            analisar_no(cmd->filho2);   /* corpo */
            break;

        case AST_CMD_RETORNE: {
            int tipo_expr = analisar_expr(cmd->filho1);
            if (tipo_func_atual != tipo_expr) {
                reportar_erro("tipo de retorno incompativel", cmd->linha);
            }
            break;
        }

        case AST_CMD_LEIA: {
            SymEntry *entry = symstack_lookup(&symstack, cmd->lexema);
            if (!entry) {
                char msg[256];
                snprintf(msg, sizeof(msg), "variavel '%s' nao declarada", cmd->lexema);
                reportar_erro(msg, cmd->linha);
            } else if (entry->kind == ENTRY_FUNC) {
                char msg[256];
                snprintf(msg, sizeof(msg), "'%s' e uma funcao, nao pode ser usada com leia", cmd->lexema);
                reportar_erro(msg, cmd->linha);
            }
            break;
        }

        case AST_CMD_ESCREVA:
            analisar_expr(cmd->filho1);
            break;

        case AST_CMD_ESCREVA_STR:
        case AST_CMD_NOVALINHA:
            break;

        case AST_BLOCO:
            analisar_bloco(cmd);
            break;

        default:
            /* Pode ser uma expressão */
            analisar_expr(cmd);
            break;
    }

    return 0;
}

/* Analisa um nó genérico */
static int analisar_no(ASTNode *no) {
    if (!no) return 0;

    switch (no->tipo) {
        case AST_BLOCO:
            return analisar_bloco(no);

        case AST_CMD_VAZIO:
        case AST_CMD_ATRIB:
        case AST_CMD_SE:
        case AST_CMD_SE_SENAO:
        case AST_CMD_ENQUANTO:
        case AST_CMD_RETORNE:
        case AST_CMD_LEIA:
        case AST_CMD_ESCREVA:
        case AST_CMD_ESCREVA_STR:
        case AST_CMD_NOVALINHA:
            return analisar_comando(no);

        default:
            return analisar_expr(no);
    }
}

/* Função principal de análise semântica */
int semantico_analisar(ASTNode *raiz) {
    if (!raiz || raiz->tipo != AST_PROGRAMA) {
        fprintf(stderr, "ERRO: AST invalida\n");
        return 1;
    }

    erro_encontrado = 0;

    /* Cria escopo global */
    symstack_push(&symstack);

    /* Analisa declarações globais e funções */
    analisar_decl_func_var(raiz->filho1);

    /* Analisa programa principal */
    if (raiz->filho2) {
        analisar_no(raiz->filho2);
    }

    return erro_encontrado;
}
