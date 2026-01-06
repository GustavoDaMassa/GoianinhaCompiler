#ifndef SEMANTICO_H
#define SEMANTICO_H

#include "ast.h"
#include "../symbol_table/symbol_table.h"

/* Inicializa o analisador semântico */
void semantico_init();

/* Realiza a análise semântica na AST */
int semantico_analisar(ASTNode *raiz);

/* Obtém a tabela de símbolos (para uso no gerador de código) */
SymStack* semantico_get_symstack();

/* Libera recursos do analisador semântico */
void semantico_destroy();

#endif /* SEMANTICO_H */
