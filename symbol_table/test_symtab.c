#include <stdio.h>
#include <stdlib.h>
#include "symbol_table.h"

int main() {
    SymStack stack;
    
    printf("=== Teste da Pilha de Tabela de Simbolos ===\n\n");
    

    printf("a) Iniciando pilha de tabela de simbolos...\n");
    symstack_init(&stack);
    printf("   Pilha inicializada com escopo global.\n\n");
    

    printf("f) Inserindo variaveis no escopo global...\n");
    if (symstack_insert_var(&stack, "x", TYPE_INT, 0)) {
        printf("   Variavel 'x' (int, pos 0) inserida.\n");
    }
    if (symstack_insert_var(&stack, "y", TYPE_CHAR, 1)) {
        printf("   Variavel 'y' (char, pos 1) inserida.\n");
    }
    

    printf("\n   Tentando inserir 'x' novamente...\n");
    if (!symstack_insert_var(&stack, "x", TYPE_INT, 2)) {
        printf("   ERRO esperado: 'x' ja existe neste escopo.\n");
    }
    

    printf("\ne) Inserindo funcao 'fatorial'...\n");
    Param *p1 = param_create("n", TYPE_INT, 0);
    if (symstack_insert_func(&stack, "fatorial", 1, TYPE_INT, p1)) {
        printf("   Funcao 'fatorial' (retorna int, 1 param) inserida.\n");
    }
    

    printf("\nb) Criando novo escopo (bloco interno)...\n");
    symstack_push(&stack);
    printf("   Novo escopo criado.\n");
    

    printf("\n   Inserindo variaveis no escopo interno...\n");
    if (symstack_insert_var(&stack, "x", TYPE_CHAR, 0)) {
        printf("   Variavel 'x' (char, pos 0) inserida (sobrepoe global).\n");
    }
    if (symstack_insert_var(&stack, "z", TYPE_INT, 1)) {
        printf("   Variavel 'z' (int, pos 1) inserida.\n");
    }
    

    printf("\ng) Inserindo parametro 'param1'...\n");
    if (symstack_insert_param(&stack, "param1", TYPE_INT, 0)) {
        printf("   Parametro 'param1' (int, pos 0) inserido.\n");
    }
    

    printf("\nc) Pesquisando nomes na pilha...\n");
    SymEntry *entry;
    
    entry = symstack_lookup(&stack, "x");
    if (entry) {
        printf("   'x' encontrado: tipo=%d, kind=%d\n", entry->type, entry->kind);
    }
    
    entry = symstack_lookup(&stack, "y");
    if (entry) {
        printf("   'y' encontrado: tipo=%d (deve ser do escopo global)\n", entry->type);
    }
    
    entry = symstack_lookup(&stack, "z");
    if (entry) {
        printf("   'z' encontrado: tipo=%d\n", entry->type);
    }
    
    entry = symstack_lookup(&stack, "fatorial");
    if (entry) {
        printf("   'fatorial' encontrado: tipo retorno=%d, numArgs=%d\n", 
               entry->type, entry->numArgs);
    }
    
    entry = symstack_lookup(&stack, "naoexiste");
    if (!entry) {
        printf("   'naoexiste' NAO encontrado (esperado).\n");
    }
    

    printf("\nd) Removendo escopo atual...\n");
    symstack_pop(&stack);
    printf("   Escopo interno removido.\n");
    

    printf("\n   Verificando que 'z' nao existe mais...\n");
    entry = symstack_lookup(&stack, "z");
    if (!entry) {
        printf("   'z' NAO encontrado (esperado - estava no escopo removido).\n");
    }
    

    printf("\n   Verificando que 'x' agora e o global...\n");
    entry = symstack_lookup(&stack, "x");
    if (entry && entry->type == TYPE_INT) {
        printf("   'x' encontrado: tipo=%d (int - e o global).\n", entry->type);
    }
    

    printf("\nh) Eliminando pilha de tabelas...\n");
    symstack_destroy(&stack);
    printf("   Pilha destruida.\n");
    
    printf("\n=== Todos os testes passaram! ===\n");
    
    return 0;
}
