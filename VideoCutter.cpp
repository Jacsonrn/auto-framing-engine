#include "VideoCutter.h"
#include "Utils.h"
#include "SubtitleManager.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <sstream>
#include <cmath>
#include <algorithm>

namespace fs = std::filesystem;

VideoCutter::VideoCutter(const AppConfig& config, PythonBridge& pyBridge)
    : appConfig(config), pythonBridge(pyBridge) {}

int VideoCutter::processarPorRosto(const std::string& videoInput, const std::string& imgReferencia, double maxDuracao, double minDuracao, int frameSkip) {
    std::cout << "\n=== PROCESSAMENTO DE VIDEO LONGO (VISAO COMPUTACIONAL) ===\n";
    
    if (!fs::exists(videoInput) || !fs::exists(imgReferencia)) {
        std::cerr << "[ERRO] Video ou Imagem de referencia nao encontrados.\n";
        return 0;
    }

    std::string arquivoSegmentos = (fs::path(appConfig.caminhoDestino) / "segmentos_detectados.txt").string();
    
    // Prepara argumentos para o script Python
    std::vector<std::string> args;
    args.push_back("\"" + videoInput + "\"");
    args.push_back("\"" + imgReferencia + "\"");
    args.push_back("\"" + arquivoSegmentos + "\"");
    // Intervalo de frames (pula frames para performance, ex: a cada 10 frames)
    args.push_back(std::to_string(frameSkip)); 

    try {
        pythonBridge.executarScript("detect_faces.py", args, "Deteccao Facial em Video");
        
        std::vector<VideoSegment> segmentos = lerSegmentosDoArquivo(arquivoSegmentos);
        if (segmentos.empty()) {
            std::cout << "[AVISO] Nenhum trecho com o personagem foi encontrado.\n";
            return 0;
        }

        cortarSegmentos(videoInput, segmentos, maxDuracao, minDuracao, appConfig.caminhoDestino);
        return segmentos.size();

    } catch (const std::exception& e) {
        std::cerr << "[ERRO] Falha na deteccao facial: " << e.what() << "\n";
        return 0;
    }
}

int VideoCutter::processarPorFala(const std::string& videoInput, const std::string& nomePersonagem, double maxDuracao, double minDuracao) {
    std::cout << "\n=== PROCESSAMENTO DE VIDEO LONGO (ANALISE DE FALA) ===\n";

    // 1. Gera legenda (Whisper) se não existir
    std::string nomeLegenda = "legenda_temp_analise.srt";
    fs::path pathLegenda = fs::path(appConfig.caminhoDestino) / nomeLegenda;
    
    // Reutiliza script de transcrição existente
    std::vector<std::string> argsWhisper;
    argsWhisper.push_back("\"" + videoInput + "\"");
    argsWhisper.push_back("\"" + pathLegenda.string() + "\"");
    argsWhisper.push_back("srt"); // Formato
    // ... (outros args de cor/estilo ignorados para analise puramente textual)
    // Passamos args dummy para preencher os requisitos do script transcrever_audio.py se necessario
    // Mas idealmente teriamos um script mais simples so para gerar SRT. 
    // Vamos assumir que o transcrever_audio.py funciona.
    
    // Simplificação: Chamada direta para gerar SRT via Whisper (usando comando similar ao ContentEnhancer)
    // Se já tivermos uma função para isso, melhor. Aqui vou simular a chamada.
    // Nota: Isso depende do seu script transcrever_audio.py aceitar os argumentos corretos.
    // Se for complexo, melhor criar um script python simples 'gerar_srt_simples.py'.
    
    // Vamos usar o 'transcrever_audio.py' existente passando parametros padrao
    argsWhisper.push_back("FFFF00"); argsWhisper.push_back("000000"); argsWhisper.push_back("n");
    argsWhisper.push_back("pt"); argsWhisper.push_back("Arial"); argsWhisper.push_back("20");
    argsWhisper.push_back("1"); argsWhisper.push_back("1"); argsWhisper.push_back("0,0");
    argsWhisper.push_back("1920"); argsWhisper.push_back("1080");

    pythonBridge.executarScript("transcrever_audio.py", argsWhisper, "Geracao de Legenda para Analise");

    // 2. Analisa legenda em busca do nome
    std::vector<LegendaItem> legendas = SubtitleManager::lerParaMemoria(pathLegenda.string());
    std::vector<VideoSegment> segmentos;
    
    std::string termoBusca = strToLower(nomePersonagem);
    
    VideoSegment segAtual = {-1.0, -1.0};
    double gapMaximo = 2.0; // Se falar de novo em menos de 2s, considera mesmo trecho

    for (const auto& item : legendas) {
        std::string texto = "";
        for (const auto& l : item.linhasTexto) texto += l + " ";
        texto = strToLower(texto);

        if (texto.find(termoBusca) != std::string::npos) {
            double inicio = item.startMs / 1000.0;
            double fim = item.endMs / 1000.0;

            // Adiciona margem de segurança (padding)
            inicio = std::max(0.0, inicio - 1.0);
            fim += 1.0;

            if (segAtual.start < 0) {
                segAtual = {inicio, fim};
            } else {
                // Tenta fundir com o anterior
                if (inicio <= (segAtual.end + gapMaximo)) {
                    segAtual.end = std::max(segAtual.end, fim);
                } else {
                    segmentos.push_back(segAtual);
                    segAtual = {inicio, fim};
                }
            }
        }
    }
    if (segAtual.start >= 0) segmentos.push_back(segAtual);

    if (segmentos.empty()) {
        std::cout << "[AVISO] Personagem '" << nomePersonagem << "' nao encontrado nas falas.\n";
        return 0;
    }

    cortarSegmentos(videoInput, segmentos, maxDuracao, minDuracao, appConfig.caminhoDestino);
    return segmentos.size();
}

int VideoCutter::extrairFotos(const std::string& videoInput, const std::string& imgReferencia, const std::string& pastaDestino, double intervaloMinimo) {
    std::cout << "\n=== EXTRACAO DE FOTOS (VISAO COMPUTACIONAL) ===\n";
    
    if (!fs::exists(videoInput) || !fs::exists(imgReferencia)) {
        std::cerr << "[ERRO] Video ou Imagem de referencia nao encontrados.\n";
        return 0;
    }

    std::vector<std::string> args;
    args.push_back("\"" + videoInput + "\"");
    args.push_back("\"" + imgReferencia + "\"");
    args.push_back("\"" + pastaDestino + "\"");
    args.push_back(std::to_string(intervaloMinimo));

    try {
        pythonBridge.executarScript("extract_frames.py", args, "Extracao de Frames");
        // O script Python retorna o numero de fotos via stdout ou podemos contar arquivos, 
        // mas aqui retornamos 1 para indicar sucesso generico se nao houve excecao
        return 1; 
    } catch (const std::exception& e) {
        std::cerr << "[ERRO] Falha na extracao de fotos: " << e.what() << "\n";
        return 0;
    }
}

std::vector<VideoSegment> VideoCutter::lerSegmentosDoArquivo(const std::string& pathArquivo) {
    std::vector<VideoSegment> segs;
    std::ifstream in(pathArquivo);
    std::string linha;
    while (std::getline(in, linha)) {
        std::stringstream ss(linha);
        std::string sStart, sEnd;
        if (std::getline(ss, sStart, '|') && std::getline(ss, sEnd)) {
            try {
                segs.push_back({std::stod(sStart), std::stod(sEnd)});
            } catch (...) {}
        }
    }
    return segs;
}

void VideoCutter::cortarSegmentos(const std::string& videoInput, const std::vector<VideoSegment>& segmentos, double maxDuracao, double minDuracao, const std::string& pastaDestino) {
    std::cout << "Cortando " << segmentos.size() << " trechos detectados...\n";
    
    fs::create_directories(pastaDestino);

    int count = 0;
    for (const auto& seg : segmentos) {
        double start = seg.start;
        double end = seg.end;
        double duracao = end - start;

        // Aplica limite MINIMO (Expande o clipe se for muito curto)
        if (minDuracao > 0 && duracao < minDuracao) {
            double diff = minDuracao - duracao;
            start -= (diff / 2.0);
            end += (diff / 2.0);
            if (start < 0) { // Garante que nao comece antes do inicio do video
                end += (0.0 - start); // Adiciona o que faltou na esquerda para a direita
                start = 0.0;
            }
            duracao = end - start;
        }
        
        // Lógica de limite de tempo (Comercial)
        // Se for maior que o permitido, pega o melhor pedaço (ex: inicio) ou divide
        // Aqui vamos pegar o inicio até o maximo permitido para simplificar
        double duracaoFinal = duracao;
        if (maxDuracao > 0 && duracao > maxDuracao) {
            duracaoFinal = maxDuracao;
            std::cout << "   -> Corte " << count << " limitado a " << maxDuracao << "s (Original: " << duracao << "s)\n";
        }

        std::string nomeSaida = "corte_" + std::to_string(count++) + ".mp4";
        fs::path pathSaida = fs::path(pastaDestino) / nomeSaida;

        // Comando FFmpeg para corte preciso (re-encoding necessario para precisao de frame)
        std::stringstream cmd;
        cmd << "ffmpeg -y -ss " << start << " -t " << duracaoFinal 
            << " -i \"" << videoInput << "\""
            << " -c:v libx264 -preset fast -crf 18 -c:a aac -b:a 192k"
            << " \"" << pathSaida.string() << "\" > nul 2>&1";

        if (system(cmd.str().c_str()) == 0) {
            std::cout << "   [OK] Salvo: " << nomeSaida << "\n";
        } else {
            std::cerr << "   [FALHA] Erro ao cortar: " << nomeSaida << "\n";
        }
    }
    std::cout << "Todos os cortes salvos em: " << pastaDestino << "\n";
}