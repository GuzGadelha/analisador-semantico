# Analisador Semantico para a Linguagem TONTO

Projeto da disciplina Compiladores (UFERSA / Prof. Patricio de Alencar Silva).

O analisador valida padroes de projeto de ontologias (ODPs) em codigo Tonto.
Ele reutiliza a AST construida pelo analisador sintatico e aplica regras
semanticas sobre ela para detectar a presenca (completa ou incompleta) de
seis padroes: Subkind, Role, Phase, Relator, Mode e RoleMixin.

## Compilar

Requisitos: compilador C++17, Flex e Bison.

Via Make (GNU/Linux, WSL ou MSYS2/MinGW):

```sh
make
```

Via CMake:

```sh
cmake -S . -B build
cmake --build build
```

## Executar

```sh
./tontoSemantic testes/01_subkind_completo.tonto
```

A saida lista cada um dos seis padroes, marcando COMPLETO ou INCOMPLETO e, no
segundo caso, o que faltou.

## Estrutura

```
include/
  OntologyModel.hpp      AST da ontologia (reutilizada do sintatico)
  ErrorHandler.hpp       erros e sugestoes
  SemanticAnalyzer.hpp   declaracao do analisador semantico
src/
  OntologyModel.cpp
  ErrorHandler.cpp
  SemanticAnalyzer.cpp   implementacao dos validadores de ODP
  main.cpp               orquestra parse + analise + relatorio
grammar/
  lexerTonto.l           analisador lexico (Flex)
  parserTonto.y          analisador sintatico (Bison)
testes/                  arquivos .tonto de entrada
```

## Padroes implementados

| Padrao    | Regra                                                          |
|-----------|---------------------------------------------------------------|
| Subkind   | kind + ao menos dois subkind, num genset `disjoint`            |
| Phase     | kind + ao menos duas phase, num genset `disjoint` (obrigatorio)|
| Role      | (parte 2)                                                      |
| RoleMixin | (parte 2)                                                      |
| Relator   | (parte 3)                                                      |
| Mode      | (parte 3)                                                      |
