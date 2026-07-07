#include "PanelExtracao.h"
#include "VideoCutter.h"
#include "ThemeManager.h"
#include <wx/statbox.h>
#include <filesystem>

namespace fs = std::filesystem;

PanelExtracao::PanelExtracao(wxWindow* parent) : wxPanel(parent, wxID_ANY) {
    SetForegroundColour(ThemeManager::GetMainText());
    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);

    wxStaticBoxSizer* grpConfig = new wxStaticBoxSizer(wxVERTICAL, this, wxString::FromUTF8("Configuração da Extração"));
    wxFlexGridSizer* gridSizer = new wxFlexGridSizer(2, 10, 10);
    gridSizer->AddGrowableCol(1, 1);

    // Novo: Seletor de Tipo de Saida
    wxString tipos[] = { "Cortes de Video", "Fotos (Frames)" };
    radioTipoSaida = new wxRadioBox(this, wxID_ANY, wxString::FromUTF8("Tipo de Saída:"), wxDefaultPosition, wxDefaultSize, 2, tipos, 1, wxRA_SPECIFY_COLS);
    radioTipoSaida->Bind(wxEVT_RADIOBOX, &PanelExtracao::OnTipoSaidaChange, this);
    gridSizer->Add(radioTipoSaida, 0, wxBOTTOM, 10); gridSizer->AddStretchSpacer();

    gridSizer->Add(new wxStaticText(this, wxID_ANY, wxString::FromUTF8("Intervalo Mínimo (s):")), 0, wxALIGN_CENTER_VERTICAL);
    spinIntervaloFotos = new wxSpinCtrlDouble(this, wxID_ANY, "1.0", wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0.1, 60.0, 1.0, 0.1);
    gridSizer->Add(spinIntervaloFotos, 0);

    gridSizer->Add(new wxStaticText(this, wxID_ANY, "Vídeo Longo:"), 0, wxALIGN_CENTER_VERTICAL);
    pickerVideoLongo = new wxFilePickerCtrl(this, wxID_ANY, "", "Selecione o vídeo para analisar", "Video files (*.mp4;*.mkv;*.webm)|*.mp4;*.mkv;*.webm", wxDefaultPosition, wxDefaultSize, wxFLP_USE_TEXTCTRL | wxFLP_FILE_MUST_EXIST);
    gridSizer->Add(pickerVideoLongo, 1, wxEXPAND);

    gridSizer->Add(new wxStaticText(this, wxID_ANY, "Nome do Personagem:"), 0, wxALIGN_CENTER_VERTICAL);
    txtNomePersonagem = new wxTextCtrl(this, wxID_ANY, "personagem");
    gridSizer->Add(txtNomePersonagem, 1, wxEXPAND);

    gridSizer->Add(new wxStaticText(this, wxID_ANY, "Salvar Cortes em:"), 0, wxALIGN_CENTER_VERTICAL);
    pickerDestinoCortes = new wxDirPickerCtrl(this, wxID_ANY, "", "Selecione a pasta para salvar os cortes", wxDefaultPosition, wxDefaultSize, wxDIRP_USE_TEXTCTRL);
    gridSizer->Add(pickerDestinoCortes, 1, wxEXPAND);

    lblMinDuracao = new wxStaticText(this, wxID_ANY, wxString::FromUTF8("Duração Min. (s):"));
    gridSizer->Add(lblMinDuracao, 0, wxALIGN_CENTER_VERTICAL);
    spinMinDuracao = new wxSpinCtrlDouble(this, wxID_ANY, "2.0", wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 600, 2.0, 1.0);
    gridSizer->Add(spinMinDuracao, 0);

    lblMaxDuracao = new wxStaticText(this, wxID_ANY, wxString::FromUTF8("Duração Max. (s):"));
    gridSizer->Add(lblMaxDuracao, 0, wxALIGN_CENTER_VERTICAL);
    spinMaxDuracao = new wxSpinCtrlDouble(this, wxID_ANY, "60.0", wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 600, 60.0, 1.0);
    gridSizer->Add(spinMaxDuracao, 0);

    // Novo controle de Salto de Frames
    gridSizer->Add(new wxStaticText(this, wxID_ANY, wxString::FromUTF8("Salto de Frames (Velocidade):")), 0, wxALIGN_CENTER_VERTICAL);
    spinFrameSkip = new wxSpinCtrl(this, wxID_ANY);
    spinFrameSkip->SetRange(1, 300); spinFrameSkip->SetValue(10); // Padrao 10
    spinFrameSkip->SetToolTip("Define a cada quantos frames a IA busca o rosto. Maior = Mais rapido, porem menos preciso no tempo de corte.");
    gridSizer->Add(spinFrameSkip, 0);

    grpConfig->Add(gridSizer, 1, wxEXPAND | wxALL, 5);
    mainSizer->Add(grpConfig, 0, wxEXPAND | wxALL, 5);

    wxStaticBoxSizer* grpMetodo = new wxStaticBoxSizer(wxVERTICAL, this, wxString::FromUTF8("Método de Detecção"));
    wxString metodos[] = { "Por Rosto (Visao Computacional)", wxString::FromUTF8("Por Fala (Legenda)") };
    radioMetodo = new wxRadioBox(this, wxID_ANY, wxString::FromUTF8("Método:"), wxDefaultPosition, wxDefaultSize, 2, metodos, 1, wxRA_SPECIFY_COLS);
    radioMetodo->Bind(wxEVT_RADIOBOX, &PanelExtracao::OnMetodoChange, this);
    grpMetodo->Add(radioMetodo, 0, wxEXPAND | wxALL, 5);

    wxFlexGridSizer* gridMetodo = new wxFlexGridSizer(2, 5, 5);
    gridMetodo->AddGrowableCol(1, 1);

    lblRefRosto = new wxStaticText(this, wxID_ANY, "Foto do Rosto:");
    gridMetodo->Add(lblRefRosto, 0, wxALIGN_CENTER_VERTICAL);
    pickerRefRosto = new wxFilePickerCtrl(this, wxID_ANY, "", "Selecione a foto de referencia", "Image files (*.jpg;*.png)|*.jpg;*.png", wxDefaultPosition, wxDefaultSize, wxFLP_USE_TEXTCTRL | wxFLP_FILE_MUST_EXIST);
    gridMetodo->Add(pickerRefRosto, 1, wxEXPAND);

    lblNomeFala = new wxStaticText(this, wxID_ANY, "Nome na Legenda:");
    gridMetodo->Add(lblNomeFala, 0, wxALIGN_CENTER_VERTICAL);
    txtNomeFala = new wxTextCtrl(this, wxID_ANY, "");
    gridMetodo->Add(txtNomeFala, 1, wxEXPAND);

    grpMetodo->Add(gridMetodo, 1, wxEXPAND | wxALL, 5);
    mainSizer->Add(grpMetodo, 0, wxEXPAND | wxALL, 5);

    btnProcessar = new wxButton(this, wxID_ANY, "INICIAR EXTRACAO");
    btnProcessar->SetFont(wxFont(10, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    btnProcessar->Bind(wxEVT_BUTTON, &PanelExtracao::OnProcessar, this);
    mainSizer->Add(btnProcessar, 0, wxEXPAND | wxALL, 5);

    logCtrl = new wxTextCtrl(this, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY | wxTE_RICH2);
    logCtrl->SetBackgroundColour(wxColour(30, 30, 30)); // Mantem cor especifica para log
    logCtrl->SetForegroundColour(ThemeManager::GetMainText());
    mainSizer->Add(logCtrl, 1, wxEXPAND | wxALL, 5);

    SetSizer(mainSizer);
    UpdateDynamicControls();
}

void PanelExtracao::UpdateDynamicControls() {
    bool modoFoto = (radioTipoSaida->GetSelection() == 1);
    
    // Se for Foto, força metodo visual e desabilita escolha
    if (modoFoto) {
        radioMetodo->SetSelection(0); // Força Visao Computacional
        radioMetodo->Enable(false);
        
        // Oculta controles de tempo
        lblMinDuracao->Hide(); spinMinDuracao->Hide();
        lblMaxDuracao->Hide(); spinMaxDuracao->Hide();
    } else {
        radioMetodo->Enable(true);
        lblMinDuracao->Show(); spinMinDuracao->Show();
        lblMaxDuracao->Show(); spinMaxDuracao->Show();
    }

    bool porRosto = (radioMetodo->GetSelection() == 0) || modoFoto;
    lblRefRosto->Show(porRosto);
    pickerRefRosto->Show(porRosto);
    lblNomeFala->Show(!porRosto);
    txtNomeFala->Show(!porRosto);
    
    Layout();
}

void PanelExtracao::OnMetodoChange(wxCommandEvent& event) {
    UpdateDynamicControls();
}

void PanelExtracao::OnTipoSaidaChange(wxCommandEvent& event) {
    UpdateDynamicControls();
}

void PanelExtracao::OnProcessar(wxCommandEvent& event) {
    std::string videoPath = pickerVideoLongo->GetPath().ToStdString();
    std::string nomePersonagem = txtNomePersonagem->GetValue().ToStdString();
    std::string destinoPath = pickerDestinoCortes->GetPath().ToStdString();

    if (videoPath.empty() || nomePersonagem.empty() || destinoPath.empty()) {
        wxMessageBox("Preencha todos os campos: Video Longo, Nome do Personagem e Pasta de Destino.", "Erro", wxOK | wxICON_ERROR);
        return;
    }
    
    fs::path pastaFinal = fs::path(destinoPath) / ("cortes_" + nomePersonagem);
    try { fs::create_directories(pastaFinal); } catch (...) {
        wxMessageBox(wxString::Format("Nao foi possivel criar a pasta de destino:\n%s", pastaFinal.string()), "Erro de Permissao", wxOK | wxICON_ERROR);
        return;
    }

    btnProcessar->Disable();
    logCtrl->Clear();
    logCtrl->AppendText("Iniciando processo de extracao...\n(Isso pode levar varios minutos e parecer travado)\n\n");

    std::thread([this, videoPath, pastaFinal]() {
        try {
            auto pyBridge = std::make_unique<PythonBridge>();
            pyBridge->verificarDependencias();
            AppConfig dummyConfig;
            dummyConfig.caminhoDestino = pastaFinal.string();
            VideoCutter cutter(dummyConfig, *pyBridge);
            double maxDur = spinMaxDuracao->GetValue();
            double intervaloFotos = spinIntervaloFotos->GetValue();
            double minDur = spinMinDuracao->GetValue();
            int frameSkip = spinFrameSkip->GetValue();
            int clipesGerados = 0;

            if (radioTipoSaida->GetSelection() == 1) {
                // Modo FOTOS
                clipesGerados = cutter.extrairFotos(videoPath, pickerRefRosto->GetPath().ToStdString(), pastaFinal.string(), intervaloFotos);
            } 
            else if (radioMetodo->GetSelection() == 0) {
                clipesGerados = cutter.processarPorRosto(videoPath, pickerRefRosto->GetPath().ToStdString(), maxDur, minDur, frameSkip);
            } else {
                clipesGerados = cutter.processarPorFala(videoPath, txtNomeFala->GetValue().ToStdString(), maxDur, minDur);
            }
            
            wxTheApp->CallAfter([this, clipesGerados, pastaFinal]() {
                logCtrl->AppendText(wxString::Format("\nProcesso finalizado! %d clipes gerados em:\n%s\n", clipesGerados, pastaFinal.string()));
                btnProcessar->Enable();
                wxString msg = (radioTipoSaida->GetSelection() == 1) ? "fotos extraidas" : "clipes extraidos";
                wxMessageBox(wxString::Format("%d %s com sucesso!", clipesGerados, msg), "Sucesso", wxOK | wxICON_INFORMATION);
            });
        } catch (const std::exception& e) {
            wxTheApp->CallAfter([this, error_what = std::string(e.what())]() {
                logCtrl->AppendText(wxString::Format("\n[ERRO FATAL]\n%s\n", error_what));
                btnProcessar->Enable();
                wxMessageBox(wxString::Format("Ocorreu um erro:\n%s", error_what), "Erro", wxOK | wxICON_ERROR);
            });
        }
    }).detach();
}