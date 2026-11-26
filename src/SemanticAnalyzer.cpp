#include "SemanticAnalyzer.hpp"
#include <algorithm>
#include <unordered_set>
#include <iomanip>

namespace Tonto {

    namespace {

        // Junta todas as classes de todos os pacotes numa lista só.
        std::vector<const OntoClass*> all_classes(const Ontology& ont) {
            std::vector<const OntoClass*> out;
            for (const auto& pkg : ont.get_packages()) {
                for (const auto& cls : pkg.classes) {
                    out.push_back(&cls);
                }
            }
            return out;
        }

        std::vector<const GenSet*> all_gensets(const Ontology& ont) {
            std::vector<const GenSet*> out;
            for (const auto& pkg : ont.get_packages()) {
                for (const auto& gs : pkg.gensets) {
                    out.push_back(&gs);
                }
            }
            return out;
        }

        bool has_restriction(const GenSet& gs, const std::string& kw) {
            return std::find(gs.restrictions.begin(), gs.restrictions.end(), kw) != gs.restrictions.end();
        }

        // Procura um genset que generalize "general" e cujas filhas sejam "specifics".
        const GenSet* find_genset(const std::vector<const GenSet*>& gensets,
                                  const std::string& general,
                                  const std::vector<std::string>& specifics) {
            std::unordered_set<std::string> wanted(specifics.begin(), specifics.end());
            for (const GenSet* gs : gensets) {
                if (gs->general_class != general) continue;
                std::unordered_set<std::string> have(gs->specific_classes.begin(), gs->specific_classes.end());
                if (have.size() != wanted.size()) continue;
                bool same = true;
                for (const std::string& s : wanted) {
                    if (have.count(s) == 0) { same = false; break; }
                }
                if (same) return gs;
            }
            return nullptr;
        }

    } // namespace

    std::vector<PatternResult> SemanticAnalyzer::analyze(const Ontology& ont) {
        return {
            validate_subkind(ont),
            validate_phase(ont),
            validate_role(ont),
            validate_rolemixin(ont),
            validate_relator(ont),
            validate_mode(ont),
        };
    }

    // Subkind: uma kind com ao menos dois subkind specializings, num genset disjoint.
    // "complete" é opcional; "disjoint" é a regra que vale para subkinds.
    PatternResult SemanticAnalyzer::validate_subkind(const Ontology& ont) {
        PatternResult r;
        r.patternName = "Subkind";

        auto classes = all_classes(ont);
        auto gensets = all_gensets(ont);

        std::vector<std::string> specifics;
        std::string general;

        for (const OntoClass* cls : classes) {
            if (cls->stereotype == "subkind") {
                specifics.push_back(cls->name);
                if (general.empty()) general = cls->parent_class;
            }
        }

        if (specifics.size() < 2) {
            r.complete = false;
            r.missing = "sao necessarios ao menos dois subkind (encontrado " + std::to_string(specifics.size()) + ")";
            return r;
        }

        const GenSet* gs = find_genset(gensets, general, specifics);
        if (gs == nullptr) {
            r.complete = false;
            r.missing = "falta o genset que agrupe " + general + " com seus subkinds";
            return r;
        }

        if (!has_restriction(*gs, "disjoint")) {
            r.complete = false;
            r.missing = "o genset de subkinds deve ser disjoint";
            return r;
        }

        r.complete = true;
        return r;
    }

    // Phase: uma kind com ao menos dois phase specializings, num genset disjoint.
    // "disjoint" é obrigatorio para fases; "complete" é opcional.
    PatternResult SemanticAnalyzer::validate_phase(const Ontology& ont) {
        PatternResult r;
        r.patternName = "Phase";

        auto classes = all_classes(ont);
        auto gensets = all_gensets(ont);

        std::vector<std::string> specifics;
        std::string general;

        for (const OntoClass* cls : classes) {
            if (cls->stereotype == "phase") {
                specifics.push_back(cls->name);
                if (general.empty()) general = cls->parent_class;
            }
        }

        if (specifics.size() < 2) {
            r.complete = false;
            r.missing = "sao necessarias ao menos duas phases (encontrado " + std::to_string(specifics.size()) + ")";
            return r;
        }

        const GenSet* gs = find_genset(gensets, general, specifics);
        if (gs == nullptr) {
            r.complete = false;
            r.missing = "falta o genset que agrupe as phases sob " + general;
            return r;
        }

        if (!has_restriction(*gs, "disjoint")) {
            r.complete = false;
            r.missing = "o genset de phases deve ser disjoint (obrigatorio)";
            return r;
        }

        r.complete = true;
        return r;
    }

    PatternResult SemanticAnalyzer::validate_role(const Ontology&) {
        PatternResult r;
        r.patternName = "Role";
        r.complete = false;
        r.missing = "ainda nao implementado (parte da Pessoa 2)";
        return r;
    }

    PatternResult SemanticAnalyzer::validate_rolemixin(const Ontology&) {
        PatternResult r;
        r.patternName = "RoleMixin";
        r.complete = false;
        r.missing = "ainda nao implementado (parte da Pessoa 2)";
        return r;
    }

    PatternResult SemanticAnalyzer::validate_relator(const Ontology&) {
        PatternResult r;
        r.patternName = "Relator";
        r.complete = false;
        r.missing = "ainda nao implementado (parte da Pessoa 3)";
        return r;
    }

    PatternResult SemanticAnalyzer::validate_mode(const Ontology&) {
        PatternResult r;
        r.patternName = "Mode";
        r.complete = false;
        r.missing = "ainda nao implementado (parte da Pessoa 3)";
        return r;
    }

    void SemanticAnalyzer::print_report(const std::vector<PatternResult>& results, std::ostream& out) {
        out << "\n" << std::string(70, '=') << "\n";
        out << std::setw(52) << "RELATORIO DA ANALISE SEMANTICA (ODPs)" << "\n";
        out << std::string(70, '=') << "\n";

        for (const auto& r : results) {
            out << " Padrao " << r.patternName << ": ";
            if (r.complete) {
                out << "COMPLETO\n";
            } else {
                out << "INCOMPLETO";
                if (!r.missing.empty()) out << ": " << r.missing;
                out << "\n";
            }
        }

        out << std::string(70, '=') << "\n";
    }

} // namespace Tonto
