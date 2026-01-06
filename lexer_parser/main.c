#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "semantico.h"
#include "codegen.h"

/* Variáveis globais definidas pelo Flex/Bison */
extern FILE *yyin;
extern int yylineno;
extern char *yytext;
extern int yyparse();
extern ASTNode *raiz_ast;

int main(int argc, char **argv) {
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Uso: %s <arquivo.g> [-o arquivo.s]\n", argv[0]);
        return 1;
    }

    yyin = fopen(argv[1], "r");
    if (!yyin) {
        fprintf(stderr, "Erro ao abrir arquivo: %s\n", argv[1]);
        return 1;
    }

    /* Análise sintática e construção da AST */
    int result = yyparse();
    fclose(yyin);

    if (result != 0) {
        return 1;
    }

    if (!raiz_ast) {
        fprintf(stderr, "ERRO: AST nao foi gerada\n");
        return 1;
    }

    /* Análise semântica */
    semantico_init();
    result = semantico_analisar(raiz_ast);

    if (result != 0) {
        semantico_destroy();
        ast_liberar(raiz_ast);
        return 1;
    }

    /* Geração de código MIPS */
    FILE *output = stdout;
    if (argc == 3 && strcmp(argv[2], "-o") == 0) {
        output = stdout;
    }

    codegen_init(semantico_get_symstack(), output);
    result = codegen_gerar(raiz_ast);

    /* Limpeza */
    codegen_destroy();
    semantico_destroy();
    ast_liberar(raiz_ast);

    if (result == 0 && output == stdout) {
                // em caso de sucesso não escreve nada
    }

    return result;
}
