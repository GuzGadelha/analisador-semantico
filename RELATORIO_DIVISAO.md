# Relatorio de Divisao do Trabalho — Analisador Semantico TONTO
Disciplina: Compiladores — UFERSA / Prof. Patricio de Alencar Silva

## 1. Equipe
- Gustavo (Pessoa 1)
- Mariana (Pessoa 2)
- Eduarda (Pessoa 3)

## 2. Divisao

Cada integrante fica responsavel por dois padroes mais uma responsabilidade
transversal, mantendo o trabalho proporcional.

| Integrante | Padroes | Transversal |
|-----------|---------|-------------|
| Gustavo   | Subkind, Phase | infraestrutura de build + leitura da AST |
| Mariana   | Role, RoleMixin | — |
| Eduarda   | Relator, Mode | relatorio de saida + tratamento por coercao |

## 3. Detalhamento

### Gustavo (Pessoa 1)
- `CMakeLists.txt`, `Makefile`, `.gitignore` — pipeline de build Flex/Bison.
- Reuso de `OntologyModel` (AST) e `ErrorHandler` do sintatico.
- `SemanticAnalyzer.hpp/.cpp` — esqueleto dos seis validadores.
- `validate_subkind` e `validate_phase` — implementacao completa.
- `src/main.cpp` — orquestracao de parse, analise e relatorio.

### Mariana (Pessoa 2)
- `validate_role` — kind com roles num genset `complete` (disjoint nao se aplica).
- `validate_rolemixin` — roleMixin como general de genset `disjoint complete`.

### Eduarda (Pessoa 3)
- `validate_relator` — relator com `@mediation` para as roles e `@material` entre elas.
- `validate_mode` — mode com `@characterization` e `@externalDependence`.
- Relatorio de saida (completos/incompletos) e tratamento de erros por coercao.

## 4. Video explicativo (5 min)

| Tempo | Integrante | Conteudo |
|-------|-----------|----------|
| 00:00-01:30 | Gustavo | arquitetura, reuso da AST, Subkind e Phase |
| 01:30-03:15 | Mariana | Role e RoleMixin |
| 03:15-05:00 | Eduarda | Relator, Mode, relatorio e coercao |
