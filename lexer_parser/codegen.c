#include "codegen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Variáveis globais para geração de código */
static FILE *output;
static SymStack *symstack;
static int label_count = 0;
static int string_count = 0;
static int temp_count = 0;

/* Protótipos de funções auxiliares */
static void gerar_data_section(ASTNode *raiz);
static void gerar_text_section(ASTNode *raiz);
static void gerar_funcao(ASTNode *func);
static void gerar_bloco(ASTNode *bloco, int is_func);
static void gerar_comando(ASTNode *cmd);
static void gerar_expr(ASTNode *expr);
static int novo_label();
static int novo_string_label();
static void salvar_string(const char *str);

void codegen_init(SymStack *stack, FILE *out) {
    symstack = stack;
    output = out;
    label_count = 0;
    string_count = 0;
    temp_count = 0;
}

void codegen_destroy() {
    /* Nada a fazer por enquanto */
}

static int novo_label() {
    return label_count++;
}

static int novo_string_label() {
    return string_count++;
}

/* Processa strings e salva para a seção .data */
static void salvar_string(const char *str) {
    fprintf(output, "str_%d: .asciiz %s\n", novo_string_label(), str);
}

/* Coleta e gera strings da AST */
static void coletar_strings(ASTNode *no) {
    if (!no) return;

    if (no->tipo == AST_CMD_ESCREVA_STR && no->lexema) {
        fprintf(output, "str_%d: .asciiz %s\n", string_count, no->lexema);
        /* Salva o ID da string no nó para uso posterior */
        no->valor_int = string_count;
        string_count++;
    }

    coletar_strings(no->filho1);
    coletar_strings(no->filho2);
    coletar_strings(no->filho3);
    coletar_strings(no->filho4);
    coletar_strings(no->proximo);
}

/* Gera a seção .data */
static void gerar_data_section(ASTNode *raiz) {
    fprintf(output, ".data\n");
    fprintf(output, "newline: .asciiz \"\\n\"\n");

    /* Coleta e gera strings */
    string_count = 0;
    coletar_strings(raiz);

    fprintf(output, "\n");
}

/* Gera código para uma expressão e deixa resultado em $v0 */
static void gerar_expr(ASTNode *expr) {
    if (!expr) return;

    switch (expr->tipo) {
        case AST_EXPR_INT:
            fprintf(output, "    li $v0, %d\n", expr->valor_int);
            break;

        case AST_EXPR_CHAR:
            fprintf(output, "    li $v0, %d\n", (int)expr->valor_char);
            break;

        case AST_EXPR_ID: {
            /* Busca a variável na tabela de símbolos */
            SymEntry *entry = symstack_lookup(symstack, expr->lexema);
            if (entry && entry->kind == ENTRY_VAR) {
                /* Variável global */
                fprintf(output, "    lw $v0, var_%s\n", expr->lexema);
            } else if (entry && entry->kind == ENTRY_PARAM) {
                /* Parâmetro da função - está na pilha */
                int offset = (entry->position + 2) * 4; /* +2 para pular $ra e $fp */
                fprintf(output, "    lw $v0, %d($fp)\n", offset);
            }
            break;
        }

        case AST_OP_SOMA:
            gerar_expr(expr->filho1);
            fprintf(output, "    sw $v0, 0($sp)\n");
            fprintf(output, "    addiu $sp, $sp, -4\n");
            gerar_expr(expr->filho2);
            fprintf(output, "    addiu $sp, $sp, 4\n");
            fprintf(output, "    lw $t0, 0($sp)\n");
            fprintf(output, "    add $v0, $t0, $v0\n");
            break;

        case AST_OP_SUB:
            gerar_expr(expr->filho1);
            fprintf(output, "    sw $v0, 0($sp)\n");
            fprintf(output, "    addiu $sp, $sp, -4\n");
            gerar_expr(expr->filho2);
            fprintf(output, "    addiu $sp, $sp, 4\n");
            fprintf(output, "    lw $t0, 0($sp)\n");
            fprintf(output, "    sub $v0, $t0, $v0\n");
            break;

        case AST_OP_MUL:
            gerar_expr(expr->filho1);
            fprintf(output, "    sw $v0, 0($sp)\n");
            fprintf(output, "    addiu $sp, $sp, -4\n");
            gerar_expr(expr->filho2);
            fprintf(output, "    addiu $sp, $sp, 4\n");
            fprintf(output, "    lw $t0, 0($sp)\n");
            fprintf(output, "    mul $v0, $t0, $v0\n");
            break;

        case AST_OP_DIV:
            gerar_expr(expr->filho1);
            fprintf(output, "    sw $v0, 0($sp)\n");
            fprintf(output, "    addiu $sp, $sp, -4\n");
            gerar_expr(expr->filho2);
            fprintf(output, "    addiu $sp, $sp, 4\n");
            fprintf(output, "    lw $t0, 0($sp)\n");
            fprintf(output, "    div $t0, $v0\n");
            fprintf(output, "    mflo $v0\n");
            break;

        case AST_OP_NEG:
            gerar_expr(expr->filho1);
            fprintf(output, "    neg $v0, $v0\n");
            break;

        case AST_OP_NOT:
            gerar_expr(expr->filho1);
            fprintf(output, "    seq $v0, $v0, $zero\n");
            break;

        case AST_OP_EQ:
            gerar_expr(expr->filho1);
            fprintf(output, "    sw $v0, 0($sp)\n");
            fprintf(output, "    addiu $sp, $sp, -4\n");
            gerar_expr(expr->filho2);
            fprintf(output, "    addiu $sp, $sp, 4\n");
            fprintf(output, "    lw $t0, 0($sp)\n");
            fprintf(output, "    seq $v0, $t0, $v0\n");
            break;

        case AST_OP_NEQ:
            gerar_expr(expr->filho1);
            fprintf(output, "    sw $v0, 0($sp)\n");
            fprintf(output, "    addiu $sp, $sp, -4\n");
            gerar_expr(expr->filho2);
            fprintf(output, "    addiu $sp, $sp, 4\n");
            fprintf(output, "    lw $t0, 0($sp)\n");
            fprintf(output, "    sne $v0, $t0, $v0\n");
            break;

        case AST_OP_LT:
            gerar_expr(expr->filho1);
            fprintf(output, "    sw $v0, 0($sp)\n");
            fprintf(output, "    addiu $sp, $sp, -4\n");
            gerar_expr(expr->filho2);
            fprintf(output, "    addiu $sp, $sp, 4\n");
            fprintf(output, "    lw $t0, 0($sp)\n");
            fprintf(output, "    slt $v0, $t0, $v0\n");
            break;

        case AST_OP_GT:
            gerar_expr(expr->filho1);
            fprintf(output, "    sw $v0, 0($sp)\n");
            fprintf(output, "    addiu $sp, $sp, -4\n");
            gerar_expr(expr->filho2);
            fprintf(output, "    addiu $sp, $sp, 4\n");
            fprintf(output, "    lw $t0, 0($sp)\n");
            fprintf(output, "    sgt $v0, $t0, $v0\n");
            break;

        case AST_OP_LEQ:
            gerar_expr(expr->filho1);
            fprintf(output, "    sw $v0, 0($sp)\n");
            fprintf(output, "    addiu $sp, $sp, -4\n");
            gerar_expr(expr->filho2);
            fprintf(output, "    addiu $sp, $sp, 4\n");
            fprintf(output, "    lw $t0, 0($sp)\n");
            fprintf(output, "    sle $v0, $t0, $v0\n");
            break;

        case AST_OP_GEQ:
            gerar_expr(expr->filho1);
            fprintf(output, "    sw $v0, 0($sp)\n");
            fprintf(output, "    addiu $sp, $sp, -4\n");
            gerar_expr(expr->filho2);
            fprintf(output, "    addiu $sp, $sp, 4\n");
            fprintf(output, "    lw $t0, 0($sp)\n");
            fprintf(output, "    sge $v0, $t0, $v0\n");
            break;

        case AST_OP_E:
            gerar_expr(expr->filho1);
            fprintf(output, "    beq $v0, $zero, and_false_%d\n", temp_count);
            gerar_expr(expr->filho2);
            fprintf(output, "    beq $v0, $zero, and_false_%d\n", temp_count);
            fprintf(output, "    li $v0, 1\n");
            fprintf(output, "    j and_end_%d\n", temp_count);
            fprintf(output, "and_false_%d:\n", temp_count);
            fprintf(output, "    li $v0, 0\n");
            fprintf(output, "and_end_%d:\n", temp_count);
            temp_count++;
            break;

        case AST_OP_OU:
            gerar_expr(expr->filho1);
            fprintf(output, "    bne $v0, $zero, or_true_%d\n", temp_count);
            gerar_expr(expr->filho2);
            fprintf(output, "    bne $v0, $zero, or_true_%d\n", temp_count);
            fprintf(output, "    li $v0, 0\n");
            fprintf(output, "    j or_end_%d\n", temp_count);
            fprintf(output, "or_true_%d:\n", temp_count);
            fprintf(output, "    li $v0, 1\n");
            fprintf(output, "or_end_%d:\n", temp_count);
            temp_count++;
            break;

        case AST_EXPR_CHAMADA: {
            /* Gera argumentos (empilha da direita para esquerda) */
            int num_args = 0;
            ASTNode *arg = expr->filho1;
            while (arg) {
                num_args++;
                arg = arg->proximo;
            }

            /* Empilha argumentos */
            arg = expr->filho1;
            while (arg) {
                gerar_expr(arg);
                fprintf(output, "    sw $v0, 0($sp)\n");
                fprintf(output, "    addiu $sp, $sp, -4\n");
                arg = arg->proximo;
            }

            /* Chama função */
            fprintf(output, "    jal func_%s\n", expr->lexema);

            /* Limpa argumentos da pilha */
            if (num_args > 0) {
                fprintf(output, "    addiu $sp, $sp, %d\n", num_args * 4);
            }
            break;
        }

        default:
            break;
    }
}

/* Gera código para um comando */
static void gerar_comando(ASTNode *cmd) {
    if (!cmd) return;

    switch (cmd->tipo) {
        case AST_CMD_VAZIO:
            break;

        case AST_CMD_ATRIB: {
            gerar_expr(cmd->filho1);
            SymEntry *entry = symstack_lookup(symstack, cmd->lexema);
            if (entry && entry->kind == ENTRY_VAR) {
                fprintf(output, "    sw $v0, var_%s\n", cmd->lexema);
            } else if (entry && entry->kind == ENTRY_PARAM) {
                int offset = (entry->position + 2) * 4;
                fprintf(output, "    sw $v0, %d($fp)\n", offset);
            }
            break;
        }

        case AST_CMD_SE: {
            int label_end = novo_label();
            gerar_expr(cmd->filho1);
            fprintf(output, "    beq $v0, $zero, label_%d\n", label_end);
            gerar_comando(cmd->filho2);
            fprintf(output, "label_%d:\n", label_end);
            break;
        }

        case AST_CMD_SE_SENAO: {
            int label_senao = novo_label();
            int label_end = novo_label();
            gerar_expr(cmd->filho1);
            fprintf(output, "    beq $v0, $zero, label_%d\n", label_senao);
            gerar_comando(cmd->filho2);
            fprintf(output, "    j label_%d\n", label_end);
            fprintf(output, "label_%d:\n", label_senao);
            gerar_comando(cmd->filho3);
            fprintf(output, "label_%d:\n", label_end);
            break;
        }

        case AST_CMD_ENQUANTO: {
            int label_inicio = novo_label();
            int label_fim = novo_label();
            fprintf(output, "label_%d:\n", label_inicio);
            gerar_expr(cmd->filho1);
            fprintf(output, "    beq $v0, $zero, label_%d\n", label_fim);
            gerar_comando(cmd->filho2);
            fprintf(output, "    j label_%d\n", label_inicio);
            fprintf(output, "label_%d:\n", label_fim);
            break;
        }

        case AST_CMD_RETORNE:
            gerar_expr(cmd->filho1);
            fprintf(output, "    move $sp, $fp\n");
            fprintf(output, "    lw $fp, 0($sp)\n");
            fprintf(output, "    lw $ra, 4($sp)\n");
            fprintf(output, "    addiu $sp, $sp, 8\n");
            fprintf(output, "    jr $ra\n");
            break;

        case AST_CMD_LEIA: {
            fprintf(output, "    li $v0, 5\n");
            fprintf(output, "    syscall\n");
            SymEntry *entry = symstack_lookup(symstack, cmd->lexema);
            if (entry && entry->kind == ENTRY_VAR) {
                fprintf(output, "    sw $v0, var_%s\n", cmd->lexema);
            } else if (entry && entry->kind == ENTRY_PARAM) {
                int offset = (entry->position + 2) * 4;
                fprintf(output, "    sw $v0, %d($fp)\n", offset);
            }
            break;
        }

        case AST_CMD_ESCREVA:
            gerar_expr(cmd->filho1);
            fprintf(output, "    move $a0, $v0\n");
            fprintf(output, "    li $v0, 1\n");
            fprintf(output, "    syscall\n");
            break;

        case AST_CMD_ESCREVA_STR:
            fprintf(output, "    la $a0, str_%d\n", cmd->valor_int);
            fprintf(output, "    li $v0, 4\n");
            fprintf(output, "    syscall\n");
            break;

        case AST_CMD_NOVALINHA:
            fprintf(output, "    la $a0, newline\n");
            fprintf(output, "    li $v0, 4\n");
            fprintf(output, "    syscall\n");
            break;

        case AST_BLOCO:
            gerar_bloco(cmd, 0);
            break;

        default:
            /* Pode ser uma expressão */
            gerar_expr(cmd);
            break;
    }
}

/* Gera código para um bloco */
static void gerar_bloco(ASTNode *bloco, int is_func) {
    if (!bloco || bloco->tipo != AST_BLOCO) return;

    /* Gera código para os comandos */
    ASTNode *cmd = bloco->filho2;
    while (cmd) {
        gerar_comando(cmd);
        cmd = cmd->proximo;
    }
}

/* Gera código para uma função */
static void gerar_funcao(ASTNode *func) {
    fprintf(output, "func_%s:\n", func->lexema);

    /* Prólogo */
    fprintf(output, "    sw $ra, 0($sp)\n");
    fprintf(output, "    sw $fp, -4($sp)\n");
    fprintf(output, "    move $fp, $sp\n");
    fprintf(output, "    addiu $sp, $sp, -8\n");

    /* Corpo da função */
    gerar_bloco(func->filho2, 1);

    /* Epílogo (se não houver retorno explícito) */
    fprintf(output, "    move $sp, $fp\n");
    fprintf(output, "    lw $fp, 0($sp)\n");
    fprintf(output, "    lw $ra, 4($sp)\n");
    fprintf(output, "    addiu $sp, $sp, 8\n");
    fprintf(output, "    jr $ra\n");
    fprintf(output, "\n");
}

/* Gera variáveis globais na seção .data */
static void gerar_vars_globais(ASTNode *decl) {
    if (!decl) return;

    ASTNode *atual = decl;
    while (atual) {
        if (atual->tipo == AST_DECL_VAR) {
            ASTNode *id = atual->filho1;
            while (id) {
                fprintf(output, "var_%s: .word 0\n", id->lexema);
                id = id->proximo;
            }
        }
        atual = atual->proximo;
    }
}

/* Gera a seção .text */
static void gerar_text_section(ASTNode *raiz) {
    fprintf(output, ".text\n");
    fprintf(output, ".globl main\n\n");

    /* Gera funções */
    ASTNode *decl = raiz->filho1;
    while (decl) {
        if (decl->tipo == AST_DECL_FUNC) {
            gerar_funcao(decl);
        }
        decl = decl->proximo;
    }

    /* Gera main */
    fprintf(output, "main:\n");
    gerar_bloco(raiz->filho2, 0);

    /* Sair do programa */
    fprintf(output, "    li $v0, 10\n");
    fprintf(output, "    syscall\n");
}

/* Função principal de geração de código */
int codegen_gerar(ASTNode *raiz) {
    if (!raiz || raiz->tipo != AST_PROGRAMA) {
        fprintf(stderr, "ERRO: AST invalida\n");
        return 1;
    }

    /* Gera seção .data */
    gerar_data_section(raiz);
    gerar_vars_globais(raiz->filho1);

    /* Gera seção .text */
    gerar_text_section(raiz);

    return 0;
}
