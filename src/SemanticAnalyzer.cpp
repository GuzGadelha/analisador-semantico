#include "SemanticAnalyzer.hpp"
#include <algorithm>
#include <unordered_set>
#include <iomanip>

namespace Tonto {

    namespace {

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

        bool genset_contains_specifics(const GenSet& gs, const std::vector<std::string>& specifics) {
            for (const std::string& s : specifics) {
                bool found = std::find(gs.specific_classes.begin(), gs.specific_classes.end(), s) != gs.specific_classes.end();
                if (!found) return false;
            }
            return true;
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

    // Role: uma kind com ao menos duas roles specializings, num genset complete.
    // "complete" é opcional no texto; "disjoint" nao se aplica a roles.
    PatternResult SemanticAnalyzer::validate_role(const Ontology& ont) {
        PatternResult r;
        r.patternName = "Role";

        auto classes = all_classes(ont);
        auto gensets = all_gensets(ont);

        std::vector<std::string> roles;
        std::string general;

        for (const OntoClass* cls : classes) {
            if (cls->stereotype == "role") {
                roles.push_back(cls->name);
                if (general.empty()) general = cls->parent_class;
            }
        }

        if (roles.size() < 2) {
            r.complete = false;
            r.missing = "sao necessarias ao menos duas roles (encontrado " + std::to_string(roles.size()) + ")";
            return r;
        }

        const GenSet* gs = find_genset(gensets, general, roles);
        if (gs == nullptr) {
            r.complete = false;
            r.missing = "falta o genset que agrupe as roles sob " + general;
            return r;
        }

        if (has_restriction(*gs, "disjoint")) {
            r.complete = false;
            r.missing = "disjoint nao se aplica a roles";
            return r;
        }

        r.complete = true;
        return r;
    }

    // RoleMixin: um roleMixin como general de um genset disjoint complete,
    // com as roles nas specifics. As roles mantem seu specializes no kind original.
    PatternResult SemanticAnalyzer::validate_rolemixin(const Ontology& ont) {
        PatternResult r;
        r.patternName = "RoleMixin";

        auto classes = all_classes(ont);
        auto gensets = all_gensets(ont);

        std::string mixin;
        for (const OntoClass* cls : classes) {
            if (cls->stereotype == "roleMixin") {
                mixin = cls->name;
                break;
            }
        }

        if (mixin.empty()) {
            r.complete = false;
            r.missing = "nenhum roleMixin encontrado";
            return r;
        }

        std::vector<std::string> roles;
        for (const OntoClass* cls : classes) {
            if (cls->stereotype == "role") roles.push_back(cls->name);
        }

        const GenSet* gs = nullptr;
        for (const GenSet* g : gensets) {
            if (g->general_class == mixin) {
                gs = g;
                break;
            }
        }

        if (gs == nullptr) {
            r.complete = false;
            r.missing = "falta o genset cujo general seja " + mixin;
            return r;
        }

        if (!genset_contains_specifics(*gs, roles) || gs->specific_classes.size() < 2) {
            r.complete = false;
            r.missing = "o genset deve ter ao menos duas roles como specifics";
            return r;
        }

        if (!has_restriction(*gs, "disjoint") || !has_restriction(*gs, "complete")) {
            r.complete = false;
            r.missing = "o genset do roleMixin deve ser disjoint e complete";
            return r;
        }

        r.complete = true;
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
