%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

extern int yylineno;
extern char* yytext;
extern int yylex();
extern FILE* yyin;

void yyerror(const char *s);

/* Variável global para armazenar a raiz da AST */
ASTNode *raiz_ast = NULL;

/* Variável global para o tipo atual nas declarações */
int tipo_atual = 0;

%}

/* União para os valores semânticos */
%union {
    int ival;
    char cval;
    char *sval;
    struct ASTNode *node;
}

/* Tokens com valores */
%token <sval> ID
%token <ival> INTCONST
%token <cval> CARCONST
%token <sval> CADEIA

/* Palavras reservadas */
%token PROGRAMA INT CAR RETORNE LEIA ESCREVA NOVALINHA
%token SE ENTAO SENAO ENQUANTO EXECUTE
%token OU E

/* Operadores relacionais de dois caracteres */
%token LEQ GEQ EQ NEQ

/* Tipos dos não-terminais */
%type <node> Programa DeclFuncVar DeclProg
%type <node> DeclVar
%type <node> DeclFunc ListaParametros ListaParametrosCont
%type <node> Bloco ListaDeclVar ListaComando Comando
%type <node> Expr OrExpr AndExpr EqExpr DesigExpr AddExpr MulExpr UnExpr PrimExpr
%type <node> ListExpr
%type <ival> Tipo

/* Precedência e associatividade (menor para maior precedência) */
%right '='
%left OU
%left E
%left EQ NEQ
%left '<' '>' LEQ GEQ
%left '+' '-'
%left '*' '/'
%right UMINUS '!'

/* Símbolo inicial */
%start Programa

%%

/* Programa → DeclFuncVar DeclProg */
Programa:
    DeclFuncVar DeclProg {
        $$ = ast_criar_programa($1, $2, yylineno);
        raiz_ast = $$;
    }
    ;

/* DeclFuncVar → Tipo id DeclVar ; DeclFuncVar
              | Tipo id DeclFunc DeclFuncVar
              | ε */
DeclFuncVar:
    /* vazio */ {
        $$ = NULL;
    }
    | Tipo ID DeclVar ';' DeclFuncVar {
        /* Cria nó de declaração de variável */
        ASTNode *id_node = ast_criar_id($2, yylineno);
        ASTNode *lista_ids = ast_adicionar_lista(id_node, $3);
        ASTNode *decl = ast_criar_decl_var($1, lista_ids, yylineno);
        $$ = ast_adicionar_lista(decl, $5);
        free($2);
    }
    | Tipo ID DeclFunc DeclFuncVar {
        /* Cria nó de declaração de função */
        ASTNode *decl = ast_criar_decl_func($1, $2, $3->filho1, $3->filho2, yylineno);
        $$ = ast_adicionar_lista(decl, $4);
        free($2);
        free($3); /* Libera o nó temporário */
    }
    ;

/* DeclProg → programa Bloco */
DeclProg:
    PROGRAMA Bloco {
        $$ = $2;
    }
    ;

/* DeclVar → , id DeclVar | ε */
DeclVar:
    /* vazio */ {
        $$ = NULL;
    }
    | ',' ID DeclVar {
        ASTNode *id_node = ast_criar_id($2, yylineno);
        $$ = ast_adicionar_lista(id_node, $3);
        free($2);
    }
    ;

/* DeclFunc → ( ListaParametros ) Bloco */
DeclFunc:
    '(' ListaParametros ')' Bloco {
        /* Cria nó temporário para retornar parâmetros e bloco */
        $$ = ast_criar_no(AST_DECL_FUNC, yylineno);
        $$->filho1 = $2;  /* parâmetros */
        $$->filho2 = $4;  /* bloco */
    }
    ;

/* ListaParametros → ε | ListaParametrosCont */
ListaParametros:
    /* vazio */ {
        $$ = NULL;
    }
    | ListaParametrosCont {
        $$ = $1;
    }
    ;

/* ListaParametrosCont → Tipo id | Tipo id , ListaParametrosCont */
ListaParametrosCont:
    Tipo ID {
        $$ = ast_criar_param($1, $2, yylineno);
        free($2);
    }
    | Tipo ID ',' ListaParametrosCont {
        ASTNode *param = ast_criar_param($1, $2, yylineno);
        $$ = ast_adicionar_lista(param, $4);
        free($2);
    }
    ;

/* Bloco → { ListaDeclVar ListaComando } */
Bloco:
    '{' ListaDeclVar ListaComando '}' {
        $$ = ast_criar_bloco($2, $3, yylineno);
    }
    ;

/* ListaDeclVar → ε | Tipo id DeclVar ; ListaDeclVar */
ListaDeclVar:
    /* vazio */ {
        $$ = NULL;
    }
    | Tipo ID DeclVar ';' ListaDeclVar {
        ASTNode *id_node = ast_criar_id($2, yylineno);
        ASTNode *lista_ids = ast_adicionar_lista(id_node, $3);
        ASTNode *decl = ast_criar_decl_var($1, lista_ids, yylineno);
        $$ = ast_adicionar_lista(decl, $5);
        free($2);
    }
    ;

/* Tipo → int | car */
Tipo:
    INT { $$ = TYPE_INT; }
    | CAR { $$ = TYPE_CHAR; }
    ;

/* ListaComando → Comando | Comando ListaComando */
ListaComando:
    /* vazio */ {
        $$ = NULL;
    }
    | Comando ListaComando {
        $$ = ast_adicionar_lista($1, $2);
    }
    ;

/* Comando → ; | Expr ; | retorne Expr ; | leia id ; | escreva Expr ;
           | escreva "cadeiaCaracteres" ; | novalinha ;
           | se ( Expr ) entao Comando | se ( Expr ) entao Comando senao Comando
           | enquanto ( Expr ) execute Comando | Bloco */
Comando:
    ';' {
        $$ = ast_criar_no(AST_CMD_VAZIO, yylineno);
    }
    | Expr ';' {
        $$ = $1;
    }
    | RETORNE Expr ';' {
        $$ = ast_criar_no(AST_CMD_RETORNE, yylineno);
        $$->filho1 = $2;
    }
    | LEIA ID ';' {
        $$ = ast_criar_no(AST_CMD_LEIA, yylineno);
        $$->lexema = strdup($2);
        free($2);
    }
    | ESCREVA Expr ';' {
        $$ = ast_criar_no(AST_CMD_ESCREVA, yylineno);
        $$->filho1 = $2;
    }
    | ESCREVA CADEIA ';' {
        $$ = ast_criar_string($2, yylineno);
        free($2);
    }
    | NOVALINHA ';' {
        $$ = ast_criar_no(AST_CMD_NOVALINHA, yylineno);
    }
    | SE '(' Expr ')' ENTAO Comando %prec SENAO {
        $$ = ast_criar_se($3, $6, NULL, yylineno);
    }
    | SE '(' Expr ')' ENTAO Comando SENAO Comando {
        $$ = ast_criar_se($3, $6, $8, yylineno);
    }
    | ENQUANTO '(' Expr ')' EXECUTE Comando {
        $$ = ast_criar_enquanto($3, $6, yylineno);
    }
    | Bloco {
        $$ = $1;
    }
    ;

/* Expr → OrExpr | id = Expr */
Expr:
    OrExpr {
        $$ = $1;
    }
    | ID '=' Expr {
        $$ = ast_criar_atribuicao($1, $3, yylineno);
        free($1);
    }
    ;

/* OrExpr → OrExpr ou AndExpr | AndExpr */
OrExpr:
    OrExpr OU AndExpr {
        $$ = ast_criar_binario(AST_OP_OU, $1, $3, yylineno);
    }
    | AndExpr {
        $$ = $1;
    }
    ;

/* AndExpr → AndExpr e EqExpr | EqExpr */
AndExpr:
    AndExpr E EqExpr {
        $$ = ast_criar_binario(AST_OP_E, $1, $3, yylineno);
    }
    | EqExpr {
        $$ = $1;
    }
    ;

/* EqExpr → EqExpr == DesigExpr | EqExpr != DesigExpr | DesigExpr */
EqExpr:
    EqExpr EQ DesigExpr {
        $$ = ast_criar_binario(AST_OP_EQ, $1, $3, yylineno);
    }
    | EqExpr NEQ DesigExpr {
        $$ = ast_criar_binario(AST_OP_NEQ, $1, $3, yylineno);
    }
    | DesigExpr {
        $$ = $1;
    }
    ;

/* DesigExpr → DesigExpr < AddExpr | DesigExpr > AddExpr
             | DesigExpr >= AddExpr | DesigExpr <= AddExpr | AddExpr */
DesigExpr:
    DesigExpr '<' AddExpr {
        $$ = ast_criar_binario(AST_OP_LT, $1, $3, yylineno);
    }
    | DesigExpr '>' AddExpr {
        $$ = ast_criar_binario(AST_OP_GT, $1, $3, yylineno);
    }
    | DesigExpr GEQ AddExpr {
        $$ = ast_criar_binario(AST_OP_GEQ, $1, $3, yylineno);
    }
    | DesigExpr LEQ AddExpr {
        $$ = ast_criar_binario(AST_OP_LEQ, $1, $3, yylineno);
    }
    | AddExpr {
        $$ = $1;
    }
    ;

/* AddExpr → AddExpr + MulExpr | AddExpr - MulExpr | MulExpr */
AddExpr:
    AddExpr '+' MulExpr {
        $$ = ast_criar_binario(AST_OP_SOMA, $1, $3, yylineno);
    }
    | AddExpr '-' MulExpr {
        $$ = ast_criar_binario(AST_OP_SUB, $1, $3, yylineno);
    }
    | MulExpr {
        $$ = $1;
    }
    ;

/* MulExpr → MulExpr * UnExpr | MulExpr / UnExpr | UnExpr */
MulExpr:
    MulExpr '*' UnExpr {
        $$ = ast_criar_binario(AST_OP_MUL, $1, $3, yylineno);
    }
    | MulExpr '/' UnExpr {
        $$ = ast_criar_binario(AST_OP_DIV, $1, $3, yylineno);
    }
    | UnExpr {
        $$ = $1;
    }
    ;

/* UnExpr → - PrimExpr | ! PrimExpr | PrimExpr */
UnExpr:
    '-' PrimExpr %prec UMINUS {
        $$ = ast_criar_unario(AST_OP_NEG, $2, yylineno);
    }
    | '!' PrimExpr {
        $$ = ast_criar_unario(AST_OP_NOT, $2, yylineno);
    }
    | PrimExpr {
        $$ = $1;
    }
    ;

/* PrimExpr → id ( ListExpr ) | id ( ) | id | carconst | intconst | ( Expr ) */
PrimExpr:
    ID '(' ListExpr ')' {
        $$ = ast_criar_chamada($1, $3, yylineno);
        free($1);
    }
    | ID '(' ')' {
        $$ = ast_criar_chamada($1, NULL, yylineno);
        free($1);
    }
    | ID {
        $$ = ast_criar_id($1, yylineno);
        free($1);
    }
    | CARCONST {
        $$ = ast_criar_char($1, yylineno);
    }
    | INTCONST {
        $$ = ast_criar_int($1, yylineno);
    }
    | '(' Expr ')' {
        $$ = $2;
    }
    ;

/* ListExpr → Expr | ListExpr , Expr */
ListExpr:
    Expr {
        $$ = $1;
    }
    | ListExpr ',' Expr {
        $$ = ast_adicionar_lista($1, $3);
    }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "ERRO: %s %d\n", s, yylineno);
}
