#ifndef REPLACEMENT_POLICY_HPP
#define REPLACEMENT_POLICY_HPP

#include <string>

/**
 * Contrato das políticas de substituição de páginas.
 *
 * O gerenciador de memória avisa a política quando um quadro é carregado,
 * acessado ou liberado; a política apenas decide qual quadro deve ser
 * substituído quando não há quadros livres.
 */
class ReplacementPolicy {
public:
    virtual ~ReplacementPolicy() = default;

    virtual void onLoad(int frame) = 0;
    virtual void onAccess(int frame) = 0;
    virtual void onFree(int frame) = 0;
    virtual int pickVictim() = 0;
    virtual void reset() = 0;
    virtual std::string name() const = 0;

    static ReplacementPolicy* create(const std::string& name);
};

#endif // REPLACEMENT_POLICY_HPP
