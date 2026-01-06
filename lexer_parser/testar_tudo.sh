#!/bin/bash


echo "   TESTADOR AUTOMÁTICO - COMPILADOR GOIANINHA"


# Cores para output
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Detectar de onde o script está sendo executado
CURRENT_DIR="$(pwd)"

# Se estamos em lexer_parser, usar caminhos relativos ao diretório atual
# Se não, assumir que estamos na raiz do projeto
if [[ "$CURRENT_DIR" == *"lexer_parser"* ]]; then
    # Executando de dentro de lexer_parser
    COMPILADOR="./goianinha"
    BASE_DIR="."
else
    # Executando da raiz do projeto
    COMPILADOR="./entrega/lexer_parser/goianinha"
    BASE_DIR="entrega/lexer_parser"
fi

TOTAL_TESTES=0
TESTES_PASSOU=0
TESTES_FALHOU=0

# Função para testar arquivo correto
testar_correto() {
    local arquivo=$1
    local nome=$(basename "$arquivo")

    TOTAL_TESTES=$((TOTAL_TESTES + 1))

    $COMPILADOR "$arquivo" > /dev/null 2>&1

    if [ $? -eq 0 ]; then
        echo -e "${GREEN}✅ PASSOU${NC}: $nome"
        TESTES_PASSOU=$((TESTES_PASSOU + 1))
        return 0
    else
        echo -e "${RED}❌ FALHOU${NC}: $nome"
        TESTES_FALHOU=$((TESTES_FALHOU + 1))
        return 1
    fi
}

# Função para testar arquivo com erro
testar_erro() {
    local arquivo=$1
    local nome=$(basename "$arquivo")

    TOTAL_TESTES=$((TOTAL_TESTES + 1))

    $COMPILADOR "$arquivo" > /dev/null 2>&1

    if [ $? -ne 0 ]; then
        echo -e "${GREEN}✅ PASSOU${NC}: $nome (erro detectado corretamente)"
        TESTES_PASSOU=$((TESTES_PASSOU + 1))
        return 0
    else
        echo -e "${RED}❌ FALHOU${NC}: $nome (deveria ter dado erro)"
        TESTES_FALHOU=$((TESTES_FALHOU + 1))
        return 1
    fi
}

# Verificar se o compilador existe
if [ ! -f "$COMPILADOR" ]; then
    echo -e "${RED}ERRO: Compilador não encontrado em $COMPILADOR${NC}"
    echo "Execute primeiro: cd entrega/lexer_parser && make"
    exit 1
fi

# 1. TESTES LÉXICOS

echo "1. TESTANDO ANÁLISE LÉXICA"


if [ -d "$BASE_DIR/lexico" ]; then
    echo ""
    echo "Arquivos Corretos:"
    for file in $BASE_DIR/lexico/*Correto*.txt; do
        [ -f "$file" ] && testar_correto "$file"
    done

    echo ""
    echo "Arquivos com Erros:"
    for file in $BASE_DIR/lexico/*Erro*.txt; do
        [ -f "$file" ] && testar_erro "$file"
    done
else
    echo -e "${YELLOW}⚠️  Diretório $BASE_DIR/lexico/ não encontrado${NC}"
fi

# 2. TESTES SINTÁTICOS

echo "2. TESTANDO ANÁLISE SINTÁTICA"


if [ -d "$BASE_DIR/sintatico/Corretos" ]; then
    echo ""
    echo "Arquivos Corretos:"
    for file in $BASE_DIR/sintatico/Corretos/*.g; do
        [ -f "$file" ] && testar_correto "$file"
    done
else
    echo -e "${YELLOW}⚠️  Diretório $BASE_DIR/sintatico/Corretos/ não encontrado${NC}"
fi

if [ -d "$BASE_DIR/sintatico/Errados" ]; then
    echo ""
    echo "Arquivos com Erros:"
    for file in $BASE_DIR/sintatico/Errados/*.g; do
        [ -f "$file" ] && testar_erro "$file"
    done
else
    echo -e "${YELLOW}⚠️  Diretório $BASE_DIR/sintatico/Errados/ não encontrado${NC}"
fi

# 3. TESTES SEMÂNTICOS

echo "3. TESTANDO ANÁLISE SEMÂNTICA"


if [ -d "$BASE_DIR/semantico/Corretos" ]; then
    echo ""
    echo "Arquivos Corretos:"
    for file in $BASE_DIR/semantico/Corretos/*.g; do
        [ -f "$file" ] && testar_correto "$file"
    done
else
    echo -e "${YELLOW}⚠️  Diretório $BASE_DIR/semantico/Corretos/ não encontrado${NC}"
fi

if [ -d "$BASE_DIR/semantico/Errados" ]; then
    echo ""
    echo "Arquivos com Erros:"
    for file in $BASE_DIR/semantico/Errados/*.g; do
        [ -f "$file" ] && testar_erro "$file"
    done
else
    echo -e "${YELLOW}⚠️  Diretório $BASE_DIR/semantico/Errados/ não encontrado${NC}"
fi

# 4. TESTES DE GERAÇÃO DE CÓDIGO

echo "4. TESTANDO GERAÇÃO DE CÓDIGO"


if [ -d "$BASE_DIR/geracaoCodigo/Corretos" ]; then
    echo ""
    echo "Gerando código MIPS:"
    mkdir -p $BASE_DIR/saidas_mips

    for file in $BASE_DIR/geracaoCodigo/Corretos/*.g; do
        if [ -f "$file" ]; then
            nome=$(basename "$file" .g)
            TOTAL_TESTES=$((TOTAL_TESTES + 1))

            $COMPILADOR "$file" > "$BASE_DIR/saidas_mips/${nome}.s" 2>&1

            if [ $? -eq 0 ]; then
                echo -e "${GREEN}✅ GERADO${NC}: $nome.s"
                TESTES_PASSOU=$((TESTES_PASSOU + 1))
            else
                echo -e "${RED}❌ FALHOU${NC}: $nome"
                TESTES_FALHOU=$((TESTES_FALHOU + 1))
            fi
        fi
    done

    echo ""
    echo "Arquivos MIPS salvos em: $BASE_DIR/saidas_mips/"
    echo "Execute com: spim -file $BASE_DIR/saidas_mips/<arquivo>.s"
else
    echo -e "${YELLOW}⚠️  Diretório $BASE_DIR/geracaoCodigo/Corretos/ não encontrado${NC}"
fi

# RESUMO FINAL

echo "         RESUMO DOS TESTES"

echo -e "Total de testes: ${YELLOW}$TOTAL_TESTES${NC}"
echo -e "Passou: ${GREEN}$TESTES_PASSOU${NC}"
echo -e "Falhou: ${RED}$TESTES_FALHOU${NC}"

if [ $TESTES_FALHOU -eq 0 ]; then
    echo ""
    echo -e "${GREEN}🎉 TODOS OS TESTES PASSARAM! 🎉${NC}"
    exit 0
else
    echo ""
    echo -e "${RED}⚠️  Alguns testes falharam${NC}"
    exit 1
fi
