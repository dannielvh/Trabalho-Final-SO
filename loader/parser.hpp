#ifndef PARSER_HPP
#define PARSER_HPP

#include "clock_types.hpp"
#include <string>
#include <vector>

/**
 * JobParser - Leitura de instrucoes, dados e metadados dos jobs.
 */
class JobParser {
public:
    // Le .priority e .burst, instrucoes hexadecimais e a secao .data.
    static bool carregarArquivo(const std::string& caminho, JobData& outJob);

    // Simula a leitura sequencial em disco com penalidade de 50 clocks por setor percorrido
    static int lerDisco(uint16_t dadoBuscado, const std::vector<uint16_t>& disco);
};

#endif // PARSER_HPP
