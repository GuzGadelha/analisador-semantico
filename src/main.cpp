#include <iostream>
#include <cstdio>
#include "OntologyModel.hpp"
#include "ErrorHandler.hpp"
#include "SemanticAnalyzer.hpp"

extern int yyparse();
extern FILE* yyin;
extern void reset_lexer_coordinates();

int main(int argc, char** argv) {
    std::cout << "\n===============================================================================\n";
    std::cout << "          ANALISADOR SEMANTICO PARA A LINGUAGEM TONTO (OntoUML Textual)        \n";
    std::cout << "                 Compiladores - UFERSA / Prof. Patricio de Alencar Silva       \n";
    std::cout << "                 Equipe: Gustavo, Mariana e Eduarda                            \n";
    std::cout << "===============================================================================\n\n";

    FILE* file = nullptr;

    if (argc > 1) {
        file = fopen(argv[1], "r");
        if (!file) {
            std::cerr << "Erro fatal: Nao foi possivel abrir o arquivo \"" << argv[1] << "\".\n";
            return 1;
        }
        yyin = file;
        std::cout << "Processando ontologia a partir do arquivo: \"" << argv[1] << "\"" << std::endl;
    } else {
        yyin = stdin;
        std::cout << "Aviso: Nenhum arquivo fornecido. Lendo codigo da entrada padrao (Ctrl+D para encerrar):" << std::endl;
    }

    reset_lexer_coordinates();
    Tonto::g_ontology.clear();
    Tonto::g_errorHandler.clear();

    int parse_result = yyparse();

    if (parse_result != 0 || Tonto::g_errorHandler.has_errors()) {
        Tonto::g_errorHandler.print_error_report();
        std::cerr << "\n[Status]: Falha na analise sintatica. A analise semantica exige uma ontologia valida.\n";
        if (file) fclose(file);
        return 1;
    }

    auto results = Tonto::SemanticAnalyzer::analyze(Tonto::g_ontology);
    Tonto::SemanticAnalyzer::print_report(results);

    if (file) fclose(file);

    std::cout << "\n[Status]: Analise semantica concluida.\n\n";
    return 0;
}