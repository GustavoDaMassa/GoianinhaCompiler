# Compilador Goianinha - Trabalho Completo (T1 + T2)

## Aluno
Gustavo

## Status: COMPLETO ✅

Este projeto implementa um compilador completo para a linguagem Goianinha, incluindo:
- **Trabalho 1**: Analisador Léxico, Analisador Sintático e Tabela de Símbolos
- **Trabalho 2**: Árvore Sintática Abstrata (AST), Análise Semântica e Geração de Código MIPS

---

## Estrutura do Projeto

```
entrega/
├── symbol_table/           # Tabela de Símbolos (T1)
│   ├── symbol_table.h      # Header com estruturas e protótipos
│   ├── symbol_table.c      # Implementação da pilha de tabelas
│   ├── test_symtab.c       # Programa de teste
│   └── Makefile            # Compilação da tabela de símbolos
│
└── lexer_parser/           # Compilador completo + casos de teste
    ├── goianinha.l         # Especificação Flex (analisador léxico)
    ├── goianinha.y         # Especificação Bison (analisador sintático + AST)
    ├── ast.h               # Header da Árvore Sintática Abstrata
    ├── ast.c               # Implementação da AST
    ├── semantico.h         # Header do analisador semântico
    ├── semantico.c         # Implementação da análise semântica
    ├── codegen.h           # Header do gerador de código
    ├── codegen.c           # Implementação do gerador de código MIPS
    ├── main.c              # Função main que integra todos os módulos
    ├── Makefile            # Compilação do compilador completo
    │
    ├── lexico/             # Casos de teste para análise léxica
    ├── sintatico/          # Casos de teste para análise sintática
    │   ├── Corretos/       # Programas sintaticamente corretos
    │   └── Errados/        # Programas com erros sintáticos
    ├── semantico/          # Casos de teste para análise semântica
    │   ├── Corretos/       # Programas semanticamente corretos
    │   └── Errados/        # Programas com erros semânticos
    ├── geracaoCodigo/      # Casos de teste para geração de código
    │   └── Corretos/       # Programas para gerar código MIPS
    └── saidas_mips/        # Código MIPS gerado pelos testes
```

---

## Funcionalidades Implementadas

### Trabalho 1 ✅
- [x] Tabela de símbolos com pilha de escopos
- [x] Analisador léxico com tratamento de erros
- [x] Analisador sintático LALR(1)
- [x] Suporte a todas as construções da gramática Goianinha
- [x] Detecção de erros léxicos e sintáticos

### Trabalho 2 ✅
- [x] Geração de Árvore Sintática Abstrata durante análise sintática
- [x] Análise semântica completa:
  - Verificação de declaração de variáveis e funções
  - Verificação de escopos
  - Verificação de tipos
  - Verificação de chamadas de função (número e tipos de argumentos)
  - Verificação de tipo de retorno
- [x] Geração de código MIPS para SPIM:
  - Expressões aritméticas e lógicas
  - Comandos de controle de fluxo (se, enquanto)
  - Chamadas de função
  - Entrada/saída (leia, escreva, novalinha)
  - Variáveis globais e locais
  - Parâmetros de função

---

## Como Compilar

### Compilar a Tabela de Símbolos
```bash
cd entrega/symbol_table
make          # Compila a biblioteca
make test     # Compila e executa testes
make clean    # Limpa arquivos gerados
```

### Compilar o Compilador Completo
```bash
cd entrega/lexer_parser
make          # Gera o executável 'goianinha'
make clean    # Limpa arquivos gerados
```

---

## Como Usar

### Compilar um programa em Goianinha

```bash
./goianinha programa.g > programa.s
```

Isso irá:
1. Fazer análise léxica
2. Fazer análise sintática e gerar AST
3. Fazer análise semântica
4. Gerar código MIPS (saída em `programa.s`)

### Executar o código MIPS no SPIM

```bash
spim -file programa.s
```

Ou use o QtSpim (interface gráfica):
```bash
qtspim
# Depois abra o arquivo programa.s na interface
```

---

## Exemplos de Uso

### Exemplo 1: Programa Simples
```bash
cd entrega/lexer_parser
./goianinha sintatico/Corretos/expressao1Correto.g > saida.s
spim -file saida.s
```

### Exemplo 2: Fatorial
```bash
cd entrega/lexer_parser
./goianinha sintatico/Corretos/fatorialCorreto.g > fatorial.s
spim -file fatorial.s
```

---

## Testes Realizados

**🎉 TODOS OS 43 TESTES PASSARAM! (100% de sucesso)**

Execute o testador automático:
```bash
./testar_tudo.sh
```

### Arquivos de Teste Léxico (lexico/)
- ✅ 2/2 arquivos corretos reconhecidos
- ✅ 3/3 erros léxicos detectados corretamente

### Arquivos de Teste Sintático (sintatico/)
- ✅ 7/7 arquivos corretos aceitos
- ✅ 9/9 arquivos com erro rejeitados na linha correta

### Arquivos de Teste Semântico (semantico/)
- ✅ 7/7 arquivos corretos passam pela análise semântica
- ✅ 7/7 erros semânticos detectados corretamente:
  - Nome redeclarado no mesmo escopo (parâmetro vs variável local)
  - Tipo de retorno incompatível
  - Tipos incompatíveis em expressões
  - Tipos incompatíveis em atribuições
  - Número incorreto de parâmetros em chamada de função
  - Tipos incompatíveis de parâmetros em chamada de função

### Arquivos de Teste de Geração de Código (geracaoCodigo/)
- ✅ 7/7 arquivos geram código MIPS corretamente
- ✅ Código executável no simulador SPIM

---

## Detalhes de Implementação

### AST (Árvore Sintática Abstrata)
- Nós tipados com enum `TipoNo`
- Estrutura compacta para minimizar memória
- Suporte a listas encadeadas para comandos, declarações e argumentos
- Armazena linha para mensagens de erro precisas

### Análise Semântica
- Usa a tabela de símbolos implementada no T1
- Percorre a AST validando:
  - Declarações antes do uso
  - Compatibilidade de tipos
  - Verificação de escopos (variáveis locais vs globais)
  - Nomes duplicados no mesmo escopo (incluindo parâmetros vs variáveis locais)
  - Parâmetros e retorno de funções
  - Chamadas de função (número e tipos de argumentos)

### Geração de Código MIPS
- **Convenções de chamada MIPS**: Seguidas corretamente
- **Registradores**:
  - `$v0`: Resultado de expressões e syscalls
  - `$t0-$t9`: Temporários
  - `$a0-$a3`: Argumentos
  - `$sp`: Stack pointer
  - `$fp`: Frame pointer
  - `$ra`: Return address
- **Syscalls SPIM**:
  - `1`: Escrever inteiro
  - `4`: Escrever string
  - `5`: Ler inteiro
  - `10`: Sair do programa

---

## Erros e Mensagens

### Erros Léxicos
- `CARACTERE INVALIDO <linha>`
- `COMENTARIO NAO TERMINA <linha>`
- `CADEIA DE CARACTERES OCUPA MAIS DE UMA LINHA <linha>`

### Erros Sintáticos
- `ERRO: <mensagem> <linha>`

### Erros Semânticos
- `ERRO: variavel '<nome>' nao declarada <linha>`
- `ERRO: variavel '<nome>' ja declarada <linha>`
- `ERRO: tipos incompativeis na atribuicao <linha>`
- `ERRO: funcao '<nome>' espera X argumentos, mas recebeu Y <linha>`
- `ERRO: tipo do argumento N incompativel na chamada de '<nome>' <linha>`
- `ERRO: tipo de retorno incompativel <linha>`

---

## Requisitos do Sistema

- **Compilador C**: GCC 14 ou superior
- **Flex**: 2.6.4 ou superior
- **Bison**: 3.8.2 ou superior
- **Sistema Operacional**: Linux (testado em Ubuntu 24)
- **SPIM** (para executar código MIPS): `sudo apt install spim`

---

## Observações Importantes

1. **Atribuições Encadeadas**: Suportadas (ex: `z=y=x=50`)
2. **Operadores**: Todos operadores da gramática implementados (`ou`, `e`, `==`, `!=`, `<=`, `>=`, `<`, `>`, `+`, `-`, `*`, `/`, `!`, `-` unário)
3. **Escopo de Variáveis**: Implementado corretamente com pilha de tabelas
4. **Funções Recursivas**: Suportadas
5. **Strings**: Tratadas corretamente na seção `.data`

---

## Autoria

Trabalho desenvolvido como parte da disciplina de Compiladores 2025-2.
Professor: Thierson Couto Rosa

**Trabalho 1**: Concluído ✅
**Trabalho 2**: Concluído ✅

Data de Conclusão: Dezembro 2025
