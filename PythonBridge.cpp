#include "PythonBridge.h"
#include <filesystem>
#include <iostream>
#include <cstdlib>
#include <stdexcept>

namespace fs = std::filesystem;

PythonBridge::PythonBridge() {
    pyCmd = detectPythonCommand();
}

std::string PythonBridge::getCmd() const {
    return pyCmd;
}

std::string PythonBridge::detectPythonCommand() {
    fs::path localPy = fs::current_path() / "python_embed" / "python.exe";
    if (fs::exists(localPy)) {
        return "\"" + localPy.string() + "\"";
    }
    return "python";
}

void PythonBridge::executarComando(const std::string& cmd, const std::string& descricao) {
    std::cout << "\n>> Executando: " + descricao + "...\n";

    // Envolve o comando em aspas extras para evitar erro com espaços no caminho (Windows)
    int ret = system(("\"" + cmd + "\"").c_str());
    
    if (ret != 0) {
        std::cerr << "\n[ERRO FATAL] Falha ao executar o comando: " << descricao << "\n";
        throw std::runtime_error("Falha na execucao: " + descricao + ". Codigo: " + std::to_string(ret));
    }
}

void PythonBridge::executarScript(const std::string& scriptName, const std::vector<std::string>& args, const std::string& descricao) {
    fs::path scriptPath = scriptName;
    if (!fs::exists(scriptPath)) {
        scriptPath = fs::current_path() / scriptName;
    }

    std::string fullCmd = pyCmd + " \"" + scriptPath.string() + "\"";
    for (const auto& arg : args) {
        fullCmd += " " + arg; // Argumentos ja devem estar tratados/aspas se necessario
    }
    
    executarComando(fullCmd, descricao);
}

void PythonBridge::verificarDependencias() {
    // Se estiver usando Python embarcado
    if (pyCmd.find("python_embed") != std::string::npos) {
        std::cout << "Ambiente Python Portatil detectado.\n";
        // Verifica torch >= 2.3.1
        int ret = system(("\"" + pyCmd + " -c \"import cv2, transformers, torch; exit(0 if torch.__version__ >= '2.3.1' else 1)\"" + "\" > nul 2>&1").c_str());
        if (ret == 0) {
            std::cout << "Todas as dependencias detectadas. Pulando verificacao completa (Modo Standalone).\n\n";
            return;
        }
        std::cout << "Dependencias novas faltando no ambiente portatil. Iniciando atualizacao...\n";
    } else {
        std::cout << "Verificando ambiente Python e dependencias (Sistema)...\n";
    }
    
    // 1. Verifica se Python está acessível
    if (system((pyCmd + " --version").c_str()) != 0) {
        std::cerr << "[ERRO] Python nao encontrado no PATH. Instale o Python 3.11 e marque 'Add to PATH'.\n";
        throw std::runtime_error("Python nao encontrado.");
    }

    // Atualiza edge-tts
    std::cout << "\n[INFO] Atualizando 'edge-tts'...\n";
    system((pyCmd + " -m pip install --upgrade edge-tts > nul 2>&1").c_str());

    // 2. Verifica bibliotecas
    int ret = system(("\"" + pyCmd + " -c \"import torch, torchvision, torchaudio, transformers, PIL, deep_translator, soundfile, demucs, g4f, edge_tts, whisper, numpy; exit(0 if int(numpy.__version__.split('.')[0]) < 2 else 1)\"" + "\"").c_str());
    
    if (ret != 0) {
        std::cout << "\n[AVISO] Dependencias Python ausentes ou incompletas.\n";
        std::cout << "Iniciando instalacao automatica...\n";

        std::string cmdTorch = pyCmd + " -m pip install --upgrade \"torch>=2.6.0\" torchvision torchaudio --index-url https://download.pytorch.org/whl/cpu";
        std::string cmdLibs = pyCmd + " -m pip install --upgrade transformers pillow opencv-python deep-translator soundfile scipy timm g4f edge-tts openai google-generativeai openai-whisper aiohttp curl_cffi brotli audio-separator \"numpy<2.0\" git+https://github.com/facebookresearch/demucs#egg=demucs";
        
        int installRet = system(("\"" + cmdTorch + " && " + cmdLibs + "\"").c_str());
        
        if (installRet == 0) {
            std::cout << "\n[SUCESSO] Todas as bibliotecas foram instaladas!\n\n";
        } else {
            throw std::runtime_error("Falha ao instalar dependencias automaticamente.");
        }
    } else {
        std::cout << "Dependencias Python: OK\n\n";
    }
}