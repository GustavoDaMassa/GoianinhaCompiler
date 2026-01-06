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

/* Cores para output */
#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[31m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_MAGENTA "\033[35m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_BOLD    "\033[1m"

void print_header(const char *title, const char *color) {
    printf("\n%s%s", color, COLOR_BOLD);
    printf("═══════════════════════════════════════════════════════\n");
    printf("  %s\n", title);
    printf("═══════════════════════════════════════════════════════\n");
    printf("%s\n", COLOR_RESET);
}

void print_success(const char *msg) {
    printf("%s✓ %s%s\n", COLOR_GREEN, msg, COLOR_RESET);
}

void print_error(const char *msg) {
    printf("%s✗ %s%s\n", COLOR_RED, msg, COLOR_RESET);
}

void print_info(const char *msg) {
    printf("%s→ %s%s\n", COLOR_CYAN, msg, COLOR_RESET);
}

int main(int argc, char **argv) {
    int verbose = 0;
    char *input_file = NULL;

    // Parse argumentos
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            verbose = 1;
        } else if (argv[i][0] != '-') {
            input_file = argv[i];
        }
    }

    if (!input_file) {
        fprintf(stderr, "Uso: %s <arquivo.g> [-v|--verbose]\n", argv[0]);
        fprintf(stderr, "  -v, --verbose : Modo detalhado (mostra todas as etapas)\n");
        return 1;
    }

    if (verbose) {
        printf("\n%s%s", COLOR_BOLD, COLOR_CYAN);
        printf("╔═══════════════════════════════════════════════════════╗\n");
        printf("║     COMPILADOR GOIANINHA - MODO VERBOSE               ║\n");
        printf("╚═══════════════════════════════════════════════════════╝\n");
        printf("%s\n", COLOR_RESET);
        printf("Arquivo de entrada: %s\n", input_file);
    }

    yyin = fopen(input_file, "r");
    if (!yyin) {
        fprintf(stderr, "Erro ao abrir arquivo: %s\n", input_file);
        return 1;
    }

    /* ========================================
       ETAPA 1: ANÁLISE LÉXICA E SINTÁTICA
       ======================================== */
    if (verbose) {
        print_header("ETAPA 1: ANÁLISE LÉXICA E SINTÁTICA", COLOR_BLUE);
        print_info("Lendo arquivo e identificando tokens...");
        print_info("Construindo árvore sintática abstrata (AST)...");
    }

    int result = yyparse();
    fclose(yyin);

    if (result != 0) {
        if (verbose) {
            print_error("Falha na análise sintática!");
        }
        return 1;
    }

    if (!raiz_ast) {
        if (verbose) {
            print_error("AST não foi gerada!");
        } else {
            fprintf(stderr, "ERRO: AST nao foi gerada\n");
        }
        return 1;
    }

    if (verbose) {
        print_success("Análise sintática concluída!");
        printf("\n%sÁrvore Sintática Abstrata (AST):%s\n", COLOR_YELLOW, COLOR_RESET);
        printf("─────────────────────────────────────────────────────\n");
        ast_imprimir(raiz_ast, 0);
        printf("─────────────────────────────────────────────────────\n");
    }

    /* ========================================
       ETAPA 2: ANÁLISE SEMÂNTICA
       ======================================== */
    if (verbose) {
        print_header("ETAPA 2: ANÁLISE SEMÂNTICA", COLOR_YELLOW);
        print_info("Inicializando tabela de símbolos...");
        print_info("Verificando tipos e escopos...");
    }

    semantico_init();
    result = semantico_analisar(raiz_ast);

    if (result != 0) {
        if (verbose) {
            print_error("Falha na análise semântica!");
        }
        semantico_destroy();
        ast_liberar(raiz_ast);
        return 1;
    }

    if (verbose) {
        print_success("Análise semântica concluída!");
        printf("\n%sVerificações realizadas:%s\n", COLOR_CYAN, COLOR_RESET);
        printf("  ✓ Declaração de variáveis\n");
        printf("  ✓ Compatibilidade de tipos\n");
        printf("  ✓ Escopo de identificadores\n");
        printf("  ✓ Chamadas de função\n");
        printf("  ✓ Expressões válidas\n");
    }

    /* ========================================
       ETAPA 3: GERAÇÃO DE CÓDIGO
       ======================================== */
    if (verbose) {
        print_header("ETAPA 3: GERAÇÃO DE CÓDIGO MIPS", COLOR_GREEN);
        print_info("Gerando código assembly MIPS...");
    }

    FILE *output = stdout;
    codegen_init(semantico_get_symstack(), output);
    result = codegen_gerar(raiz_ast);

    if (verbose && result == 0) {
        print_success("Código MIPS gerado com sucesso!");
        printf("\n%sCódigo gerado:%s\n", COLOR_MAGENTA, COLOR_RESET);
        printf("─────────────────────────────────────────────────────\n");
    }

    /* Limpeza */
    codegen_destroy();
    semantico_destroy();
    ast_liberar(raiz_ast);

    if (verbose && result == 0) {
        printf("\n%s%s", COLOR_BOLD, COLOR_GREEN);
        printf("╔═══════════════════════════════════════════════════════╗\n");
        printf("║           COMPILAÇÃO CONCLUÍDA COM SUCESSO!           ║\n");
        printf("╚═══════════════════════════════════════════════════════╝\n");
        printf("%s\n", COLOR_RESET);
    }

    return result;
}
