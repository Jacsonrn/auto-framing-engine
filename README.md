<div align="center">
  <h1>📸 Rastreamento e Reconhecimento Facial em Vídeos: Uma Análise Comparativa entre Deep Learning e Visão Clássica</h1>
  <p><strong>Trabalho da Unidade III - Disciplina: Visão Computacional 2026.1</strong></p>
  <p><strong>Professor:</strong> Helton Maia</p>
  <p><strong>Autor:</strong> Jacson Arruda Ribeiro</p>
</div>

<hr>

## 📝 Resumo
Este trabalho apresenta um sistema automatizado para a identificação e rastreamento de sujeitos específicos em sequências de vídeo. O objetivo é desenvolver uma aplicação capaz de localizar um alvo em meio a diversos quadros dinâmicos, extraindo os *timestamps* exatos de aparição. Para solucionar o problema, foi implementada uma arquitetura híbrida de Visão Computacional que contrapõe uma abordagem moderna de *Deep Learning* (utilizando os modelos YuNet e SFace) a uma técnica de Visão Clássica (Haar Cascades e Correlação de Histogramas HSV). Os resultados demonstram as vantagens e as limitações (precisão versus custo computacional) de cada metodologia na análise de vídeos de alta resolução do mundo real.

---

## 1. Introdução
A análise automatizada de vídeos é um dos grandes desafios contemporâneos da Visão Computacional. O processo de encontrar manualmente uma pessoa específica em horas de gravações é custoso e falho. Sistemas de segurança, indexação de mídia e edição de vídeo necessitam de algoritmos capazes de rastrear rostos sob diversas condições de iluminação, pose e oclusão.

### 1.1 Contextualização do Problema no Mundo Real
Este trabalho de Visão Computacional não atua como um *script* isolado, mas sim como o motor analítico central de um ecossistema de software muito maior denominado **Seletor**. O Seletor é uma aplicação *desktop* robusta desenvolvida em C++ para automação de edição de vídeo voltada para redes sociais (TikTok, Shorts, Reels). Ele lida com renderização multithread, isolamento de áudio por IA e geração de mídias dinâmicas.

Dentro dessa enorme infraestrutura, surgiu uma necessidade crítica do mundo real: como assistir horas de material bruto e extrair apenas os momentos em que um personagem de interesse aparece, sem intervenção humana? É para resolver esse gargalo que o módulo de Visão Computacional deste trabalho foi desenvolvido.

Historicamente, algoritmos como o Viola-Jones (Haar Cascades) dominaram a área de detecção, mas apresentam limitações expressivas em ambientes complexos. Recentemente, Redes Neurais Convolucionais (CNNs) tornaram-se o padrão-ouro. Este projeto aplica os conceitos da disciplina para construir o módulo de extração inteligente do Seletor, comparando a robustez de técnicas de *Deep Learning* com métodos tradicionais na tarefa de detecção e reconhecimento espacial contínuo em vídeos.

---

## 2. Desenvolvimento e Técnicas Utilizadas

O sistema foi arquitetado em um *pipeline* de processamento direto sobre vídeos decodificados quadro a quadro, projetado com uma lógica primária baseada em CNNs e um sistema de *fallback* (reserva) em Visão Clássica.

### 2.1 Abordagem Primária: *Deep Learning* (OpenCV DNN)
Para obter alta precisão na detecção e reconhecimento sob rotação de pose, implementamos a arquitetura do OpenCV Zoo, dividida em dois modelos:

1. **YuNet (Detecção):** Uma CNN quantizada de alta eficiência capaz de detectar rostos em múltiplas escalas e sob oclusão severa. Ela retorna as caixas delimitadoras (*bounding boxes*) e pontos fiduciais no quadro atual.
2. **SFace (Reconhecimento):** Uma rede neural focada na extração de vetores de características (*features*). A imagem de referência do rosto procurado é alinhada e transformada num vetor latente compacto.

Para realizar o *match* (verificação de identidade), o algoritmo calcula a Similaridade do Cosseno (*Cosine Similarity*) entre o vetor de referência ($v_1$) e o vetor extraído do vídeo ($v_2$):

$$ \text{Sim}(v_1, v_2) = \frac{v_1 \cdot v_2}{||v_1|| \times ||v_2||} $$

Quando o escore de similaridade atinge um limiar empírico de $0.363$, o sistema confirma a identidade matemática do sujeito.

### 2.2 Abordagem de *Fallback*: Visão Clássica
Caso o processador do dispositivo falhe na execução de inferência das redes convolucionais profundas (DNN), o sistema altera dinamicamente para técnicas heurísticas de Visão Clássica:

1. **Detecção via Haar Cascade:** Algoritmo clássico de aprendizado de máquina que rastreia os *features* de Viola-Jones baseados no contraste de tons na imagem em tons de cinza.
2. **Verificação via Histograma de Cor (HSV):** Como o Haar Cascade não diferencia identidades, extraímos a Região de Interesse (ROI) e calculamos o seu histograma no espaço de cor HSV.

A verificação é então feita comparando o histograma do alvo e do frame atual através da correlação estatística:

$$ d(H_1, H_2) = \frac{\sum_I (H_1(I) - \bar{H_1})(H_2(I) - \bar{H_2})}{\sqrt{\sum_I (H_1(I) - \bar{H_1})^2 \sum_I (H_2(I) - \bar{H_2})^2}} $$

Se $d(H_1, H_2) > 0.5$, o *match* é assumido como verdadeiro.

---

## 3. Resultados

### 3.1 Comparativo de Desempenho
Os testes foram realizados sobre vídeos nativos com os parâmetros do *scanner* ajustados para processar a cada $10$ *frames* visando redução de sobrecarga computacional. A tabela abaixo resume os atributos operacionais dos modelos.

| Modelo Analítico | Tolerância à Oclusão | Custo Computacional | Precisão Identitária |
| :--- | :--- | :--- | :--- |
| Visão Clássica (Haar + HSV) | Baixa (Falsos Positivos frequentes) | Muito Baixo | Baixa |
| ***Deep Learning* (YuNet + SFace)** | **Alta (Resistente à Rotação)** | **Médio/Alto** | **Altíssima** |

### 3.2 Análise Crítica
A abordagem em Visão Clássica demonstrou-se suscetível à falhas de "falsos positivos", uma vez que histogramas de cores (HSV) apenas medem a distribuição de píxeis de cor e não guardam relação com a topografia do rosto da pessoa. Um indivíduo vestindo uma cor de camisa idêntica ao alvo pode acionar a detecção. 

Por outro lado, o uso das redes convolucionais (YuNet + SFace) garantiu um *tracking* idêntico e robusto independente da iluminação ambiente. A similaridade de cosseno demonstrou extrema exatidão, superando inteiramente as abordagens prévias. O isolamento lógico dos *timestamps* permitiu uma indexação não-supervisionada eficiente.

### 3.3 Limitações Práticas e Exploração de Modelos *Transformer* (Trabalhos Futuros)
Durante o desenvolvimento do motor de Visão Computacional, buscou-se inicialmente implementar uma arquitetura de vanguarda baseada em *Transformers* para Estimativa de Pose, especificamente o **RF-DETR-Pose** (*LibreYOLO*). O objetivo era substituir as *bounding boxes* por *keypoints* biomecânicos (Nariz e Ombros) para obter maior fluidez cinematográfica no corte do vídeo.

Contudo, a experimentação com este modelo *State-of-the-Art* (SOTA) revelou gargalos críticos do mundo real. Primeiramente, a instalação do pacote forçou o rebaixamento (*downgrade*) não autorizado do ecossistema PyTorch, corrompendo as dependências de outros módulos de IA da aplicação. Em segundo lugar, ao executar a inferência, a *API* oficial da biblioteca rejeitou os pesos do modelo com um erro de domínio (*"Task 'pose' is not supported by this model family"*), evidenciando que o modelo foi treinado em uma ramificação experimental (*branch* não-publicada) do código do autor.

Este evento documenta um desafio clássico na engenharia de Visão Computacional atual: a lacuna de reprodutibilidade entre os pesos fornecidos em repositórios abertos (como *Hugging Face*) e a estabilidade das bibliotecas oficiais. Esse impedimento técnico justificou o pivô da equipe para os modelos convolucionais consolidados e determinísticos do OpenCV DNN (YuNet/SFace), ressaltando a importância de adotar arquiteturas maduras em ambientes de produção.

---

## 4. Conclusão
O desenvolvimento deste projeto confirma a superioridade das Redes Neurais Convolucionais sobre métodos clássicos no tratamento de ruídos do mundo real (iluminação, pose e resolução variada). Através da arquitetura implementada no sistema de varredura (`detect_faces_core.pyx`), a aplicação computacional logrou pleno sucesso na automação da busca e corte por identidade, demonstrando alto grau de utilidade técnica e acadêmica na resolução de problemas de indexação e re-edição de mídia digital.

---

## 5. Repositório de Código
O código aberto detalhado neste relatório acadêmico foca exclusivamente no motor de IA e Visão Computacional. O ecossistema comercial completo (Seletor) encontra-se em repositório privado para proteção de propriedade intelectual (disponível para a avaliação do professor e membros autorizados).

* **Módulo de Visão Computacional (Público):** [https://github.com/Jacsonrn/auto-framing-engine](https://github.com/Jacsonrn/auto-framing-engine)
* **Ecossistema Completo do Seletor (Privado):** [https://github.com/Jacsonrn/seletortiktok](https://github.com/Jacsonrn/seletortiktok)
* **Video:** [https://drive.google.com/file/d/1PXMj6cyuXhkwRSMHPCRup0RCrU9doSwy/view?usp=sharing](https://drive.google.com/file/d/1PXMj6cyuXhkwRSMHPCRup0RCrU9doSwy/view?usp=sharing)

## 6. Referências e Bibliotecas
* Goodfellow, I., Bengio, Y., & Courville, A. *Deep learning*. MIT press, 2016.
* LeCun, Y., Bengio, Y., & Hinton, G. Deep learning. *Nature*, 2015.
