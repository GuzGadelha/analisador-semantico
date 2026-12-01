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

        std::vector<const Relation*> all_external_relations(const Ontology& ont) {
            std::vector<const Relation*> out;
            for (const auto& pkg : ont.get_packages()) {
                for (const auto& rel : pkg.external_relations) {
                    out.push_back(&rel);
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

    // Relator: uma classe relator com relacoes @mediation para ao menos duas
    // roles (internas ao relator) e uma relacao @material externa ligando essas roles.
    PatternResult SemanticAnalyzer::validate_relator(const Ontology& ont) {
        PatternResult r;
        r.patternName = "Relator";

        auto classes = all_classes(ont);
        auto externals = all_external_relations(ont);

        const OntoClass* relator = nullptr;
        for (const OntoClass* cls : classes) {
            if (cls->stereotype == "relator") {
                relator = cls;
                break;
            }
        }

        if (relator == nullptr) {
            r.complete = false;
            r.missing = "nenhuma classe relator encontrada";
            return r;
        }

        // Mediations sao relacoes internas do relator apontando para roles.
        std::vector<std::string> mediatedRoles;
        for (const Relation& rel : relator->internal_relations) {
            if (rel.stereotype == "mediation") {
                mediatedRoles.push_back(rel.target_class);
            }
        }

        if (mediatedRoles.size() < 2) {
            r.complete = false;
            r.missing = "o relator deve mediar ao menos duas roles (encontrado " + std::to_string(mediatedRoles.size()) + ")";
            return r;
        }

        // A relacao material externa deve ligar duas classes que estao entre as roles mediadas.
        bool hasMaterial = false;
        for (const Relation* rel : externals) {
            if (rel->stereotype != "material") continue;
            bool srcIsRole = std::find(mediatedRoles.begin(), mediatedRoles.end(), rel->source_class) != mediatedRoles.end();
            bool dstIsRole = std::find(mediatedRoles.begin(), mediatedRoles.end(), rel->target_class) != mediatedRoles.end();
            if (srcIsRole && dstIsRole) {
                hasMaterial = true;
                break;
            }
        }

        if (!hasMaterial) {
            r.complete = false;
            r.missing = "falta a relacao material (externa) entre as roles mediadas";
            return r;
        }

        r.complete = true;
        return r;
    }

    // Mode: uma classe mode com @characterization e @externalDependence internas.
    PatternResult SemanticAnalyzer::validate_mode(const Ontology& ont) {
        PatternResult r;
        r.patternName = "Mode";

        auto classes = all_classes(ont);

        const OntoClass* mode = nullptr;
        for (const OntoClass* cls : classes) {
            if (cls->stereotype == "mode") {
                mode = cls;
                break;
            }
        }

        if (mode == nullptr) {
            r.complete = false;
            r.missing = "nenhuma classe mode encontrada";
            return r;
        }

        bool hasCharacterization = false;
        bool hasExternalDependence = false;
        for (const Relation& rel : mode->internal_relations) {
            if (rel.stereotype == "characterization") hasCharacterization = true;
            if (rel.stereotype == "externalDependence") hasExternalDependence = true;
        }

        if (!hasCharacterization || !hasExternalDependence) {
            r.complete = false;
            std::string faltou;
            if (!hasCharacterization) faltou += "@characterization";
            if (!hasCharacterization && !hasExternalDependence) faltou += " e ";
            if (!hasExternalDependence) faltou += "@externalDependence";
            r.missing = "a mode deve ter " + faltou;
            return r;
        }

        r.complete = true;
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