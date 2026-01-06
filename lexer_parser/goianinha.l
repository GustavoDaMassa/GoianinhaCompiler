%{
#include "goianinha.tab.h"
#include <string.h>
#include <stdlib.h>

int lin_ini_com;   /* Linha onde o comentário iniciou */
int lin_ini_str;   /* Linha onde a string iniciou */
%}

%option yylineno
%option noyywrap

%x COMMENT
%x STRING_STATE

DIGIT       [0-9]
LETTER      [A-Za-z]
ID          ({LETTER}|_){LETTER}({LETTER}|{DIGIT}|_)*

%%

    /* ========== COMENTÁRIOS ========== */
"/*"                    { 
                            BEGIN(COMMENT); 
                            lin_ini_com = yylineno; 
                        }
<COMMENT>"*/"           { BEGIN(INITIAL); }
<COMMENT>\n             { /* conta linhas */ }
<COMMENT>.              { /* ignora conteúdo do comentário */ }
<COMMENT><<EOF>>        { 
                            fprintf(stderr, "ERRO: COMENTARIO NAO TERMINA %d\n", lin_ini_com); 
                            return -1; 
                        }

    /* ========== STRINGS ========== */
\"                      {
                            BEGIN(STRING_STATE);
                            lin_ini_str = yylineno;
                            yylval.sval = strdup("\"");
                        }
<STRING_STATE>[^\"\n]*  {
                            /* Concatena conteúdo da string */
                            char *temp = malloc(strlen(yylval.sval) + strlen(yytext) + 1);
                            strcpy(temp, yylval.sval);
                            strcat(temp, yytext);
                            free(yylval.sval);
                            yylval.sval = temp;
                        }
<STRING_STATE>\"        {
                            /* Fecha a string */
                            char *temp = malloc(strlen(yylval.sval) + 2);
                            strcpy(temp, yylval.sval);
                            strcat(temp, "\"");
                            free(yylval.sval);
                            yylval.sval = temp;
                            BEGIN(INITIAL);
                            return CADEIA;
                        }
<STRING_STATE>\n        {
                            fprintf(stderr, "ERRO: CADEIA DE CARACTERES OCUPA MAIS DE UMA LINHA %d\n", lin_ini_str);
                            free(yylval.sval);
                            return -1;
                        }
<STRING_STATE><<EOF>>   {
                            fprintf(stderr, "ERRO: CADEIA DE CARACTERES NAO TERMINA %d\n", lin_ini_str);
                            free(yylval.sval);
                            return -1;
                        }

    /* ========== PALAVRAS RESERVADAS ========== */
"programa"              { return PROGRAMA; }
"int"                   { return INT; }
"car"                   { return CAR; }
"retorne"               { return RETORNE; }
"leia"                  { return LEIA; }
"escreva"               { return ESCREVA; }
"novalinha"             { return NOVALINHA; }
"se"                    { return SE; }
"entao"                 { return ENTAO; }
"senao"                 { return SENAO; }
"enquanto"              { return ENQUANTO; }
"execute"               { return EXECUTE; }
"ou"                    { return OU; }
"e"                     { return E; }

    /* ========== IDENTIFICADORES ========== */
{LETTER}({LETTER}|{DIGIT}|_)*  { 
                            yylval.sval = strdup(yytext); 
                            return ID; 
                        }
_({LETTER}|_)({LETTER}|{DIGIT}|_)*  { 
                            yylval.sval = strdup(yytext); 
                            return ID; 
                        }

    /* ========== CONSTANTES ========== */
{DIGIT}+                { 
                            yylval.ival = atoi(yytext); 
                            return INTCONST; 
                        }

    /* Constante de caractere: 'x' */
\'[^\'\n]\'             { 
                            yylval.cval = yytext[1]; 
                            return CARCONST; 
                        }

    /* ========== OPERADORES DE DOIS CARACTERES ========== */
"<="                    { return LEQ; }
">="                    { return GEQ; }
"=="                    { return EQ; }
"!="                    { return NEQ; }

    /* ========== OPERADORES E PONTUAÇÃO DE UM CARACTERE ========== */
"+"                     { return '+'; }
"-"                     { return '-'; }
"*"                     { return '*'; }
"/"                     { return '/'; }
"<"                     { return '<'; }
">"                     { return '>'; }
"="                     { return '='; }
"!"                     { return '!'; }
";"                     { return ';'; }
","                     { return ','; }
"("                     { return '('; }
")"                     { return ')'; }
"{"                     { return '{'; }
"}"                     { return '}'; }

    /* ========== ESPAÇOS EM BRANCO ========== */
[ \t\r]+                { /* ignora espaços */ }
\n                      { /* ignora newlines - yylineno já conta */ }

    /* ========== CARACTERE INVÁLIDO ========== */
.                       { 
                            fprintf(stderr, "ERRO: CARACTERE INVALIDO %d\n", yylineno); 
                            return -1; 
                        }

%%
