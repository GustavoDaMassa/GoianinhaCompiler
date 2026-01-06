#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>
#include "ast.h"
#include "../symbol_table/symbol_table.h"

/* Inicializa o gerador de código */
void codegen_init(SymStack *symstack, FILE *output);

/* Gera código MIPS para a AST */
int codegen_gerar(ASTNode *raiz);

/* Libera recursos do gerador de código */
void codegen_destroy();

#endif /* CODEGEN_H */
