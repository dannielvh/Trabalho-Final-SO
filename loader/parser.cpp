#include "parser.hpp"
#include "clock_core.hpp"
#include "metrics.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace {

std::string trim(std::string value) {
    const auto first = std::find_if_not(value.begin(), value.end(),
        [](unsigned char ch) { return std::isspace(ch) != 0; });
    value.erase(value.begin(), first);
    const auto last = std::find_if_not(value.rbegin(), value.rend(),
        [](unsigned char ch) { return std::isspace(ch) != 0; }).base();
    value.erase(last, value.end());
    return value;
}

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return value;
}

uint16_t parseHexWord(const std::string& token) {
    size_t consumed = 0;
    const unsigned long value = std::stoul(token, &consumed, 16);
    if (consumed != token.size() || value > std::numeric_limits<uint16_t>::max()) {
        throw std::out_of_range("valor fora do intervalo de 16 bits");
    }
    return static_cast<uint16_t>(value);
}

} // namespace

bool JobParser::carregarArquivo(const std::string& caminho, JobData& outJob) {
    std::ifstream arquivo(caminho);
    if (!arquivo.is_open()) {
        std::cerr << "Erro: Nao foi possivel abrir o arquivo " << caminho << std::endl;
        return false;
    }

    outJob = JobData{};
    outJob.nomeArquivo = caminho;
    bool inDataSection = false;
    bool burstDeclarado = false;
    bool prioridadeDeclarada = false;
    size_t numeroLinha = 0;
    std::string linha;

    while (std::getline(arquivo, linha)) {
        ++numeroLinha;
        const size_t comentarioCpp = linha.find("//");
        const size_t comentarioShell = linha.find('#');
        size_t comentario = std::string::npos;
        if (comentarioCpp != std::string::npos) comentario = comentarioCpp;
        if (comentarioShell != std::string::npos &&
            (comentario == std::string::npos || comentarioShell < comentario)) {
            comentario = comentarioShell;
        }
        if (comentario != std::string::npos) linha.erase(comentario);
        linha = trim(linha);
        if (linha.empty()) continue;

        std::istringstream tokens(linha);
        std::string primeiro;
        tokens >> primeiro;
        const std::string diretiva = lowercase(primeiro);

        if (diretiva == ".data") {
            inDataSection = true;
            continue;
        }
        if (diretiva == ".text") {
            inDataSection = false;
            continue;
        }

        if (diretiva == ".priority" || diretiva == ".burst") {
            std::string valor;
            std::string extra;
            if (!(tokens >> valor) || (tokens >> extra)) {
                std::cerr << "[JobParser] Diretiva invalida na linha " << numeroLinha
                          << " de " << caminho << ": " << linha << std::endl;
                return false;
            }
            try {
                size_t consumed = 0;
                if (diretiva == ".priority") {
                    if (prioridadeDeclarada) throw std::invalid_argument("diretiva duplicada");
                    const long parsed = std::stol(valor, &consumed, 10);
                    if (consumed != valor.size() || parsed < std::numeric_limits<int>::min() ||
                        parsed > std::numeric_limits<int>::max()) {
                        throw std::out_of_range("prioridade fora do intervalo de int");
                    }
                    outJob.prioridade = static_cast<int>(parsed);
                    prioridadeDeclarada = true;
                } else {
                    if (burstDeclarado) throw std::invalid_argument("diretiva duplicada");
                    const unsigned long parsed = std::stoul(valor, &consumed, 10);
                    if (consumed != valor.size() || parsed == 0 ||
                        parsed > std::numeric_limits<uint32_t>::max()) {
                        throw std::out_of_range("burst deve ser positivo e caber em uint32_t");
                    }
                    outJob.burst = static_cast<uint32_t>(parsed);
                    burstDeclarado = true;
                }
            } catch (const std::exception& e) {
                std::cerr << "[JobParser] Metadado invalido na linha " << numeroLinha
                          << " de " << caminho << ": " << e.what() << std::endl;
                return false;
            }
            continue;
        }

        try {
            if (!inDataSection) {
                if (outJob.instrucoes.size() >= 256) {
                    throw std::out_of_range("o programa excede o limite de 256 palavras");
                }
                outJob.instrucoes.push_back(parseHexWord(primeiro));
                std::string extra;
                if (tokens >> extra) throw std::invalid_argument("conteudo extra apos instrucao");
            } else {
                std::string segundo;
                std::string extra;
                if (!(tokens >> segundo)) {
                    const uint16_t valor = parseHexWord(primeiro);
                    const size_t endereco = outJob.instrucoes.size() + outJob.variaveis.size();
                    if (endereco >= 256) throw std::out_of_range("dados excedem o espaco logico");
                    outJob.variaveis.push_back({static_cast<uint16_t>(endereco), valor});
                } else {
                    const uint16_t endereco = parseHexWord(primeiro);
                    const uint16_t valor = parseHexWord(segundo);
                    if (endereco >= 256) throw std::out_of_range("endereco de dado fora de 0x00..0xFF");
                    outJob.variaveis.push_back({endereco, valor});
                    if (tokens >> extra) throw std::invalid_argument("conteudo extra apos dado");
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "[JobParser] Erro na linha " << numeroLinha << " de " << caminho
                      << ": " << e.what() << " (" << linha << ")" << std::endl;
            return false;
        }
    }

    if (outJob.instrucoes.empty()) {
        std::cerr << "[JobParser] Job sem instrucoes: " << caminho << std::endl;
        return false;
    }
    if (!burstDeclarado) {
        outJob.burst = static_cast<uint32_t>(outJob.instrucoes.size());
    }
    return true;
}

int JobParser::lerDisco(uint16_t dadoBuscado, const std::vector<uint16_t>& disco) {
    int setoresPercorridos = 0;
    for (uint16_t dado : disco) {
        ++setoresPercorridos;
        if (dado == dadoBuscado) break;
    }
    ClockCore::tickDisco(setoresPercorridos);
    MetricsTracker::registrarAcessoDisco();
    return setoresPercorridos * 50;
}
