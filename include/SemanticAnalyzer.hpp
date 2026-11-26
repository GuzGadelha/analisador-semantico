#ifndef SEMANTIC_ANALYZER_HPP
#define SEMANTIC_ANALYZER_HPP

#include "OntologyModel.hpp"
#include <string>
#include <vector>
#include <iostream>

namespace Tonto {

    // Um padrão identificado pela análise. Guarda o nome do padrão, o estado
    // (completo ou incompleto) e, quando incompleto, o que faltou.
    struct PatternResult {
        std::string patternName;
        bool complete = false;
        std::string missing;
    };

    class SemanticAnalyzer {
    public:
        // Executa todos os padrões e devolve a lista de resultados.
        static std::vector<PatternResult> analyze(const Ontology& ont);

        // Validadores individuais, um por padrão.
        static PatternResult validate_subkind(const Ontology& ont);
        static PatternResult validate_phase(const Ontology& ont);
        static PatternResult validate_role(const Ontology& ont);
        static PatternResult validate_rolemixin(const Ontology& ont);
        static PatternResult validate_relator(const Ontology& ont);
        static PatternResult validate_mode(const Ontology& ont);

        // Imprime o relatório final na saída.
        static void print_report(const std::vector<PatternResult>& results, std::ostream& out = std::cout);
    };

} // namespace Tonto

#endif // SEMANTIC_ANALYZER_HPP
