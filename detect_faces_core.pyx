import sys
import cv2
import os
import time
import numpy as np

# Nao precisamos mais de face_recognition ou dlib
# Usaremos apenas OpenCV que ja esta instalado (opencv-python)

def baixar_modelo_se_necessario(url, destino):
    if not os.path.exists(destino):
        print(f">> Python Vision: Baixando modelo {os.path.basename(destino)}...")
        try:
            import requests
            response = requests.get(url, stream=True)
            if response.status_code == 200:
                with open(destino, 'wb') as f:
                    for chunk in response.iter_content(1024):
                        f.write(chunk)
            else:
                print(f"ERRO ao baixar modelo: {response.status_code}")
        except ImportError:
            print("ERRO: Biblioteca 'requests' necessaria para baixar modelos.")

def detectar_trechos(video_path, ref_img_path, output_file, frame_skip=10):
    if not os.path.exists(video_path):
        print(f"Video nao encontrado: {video_path}")
        return
    
    # Configura modelos do OpenCV (YuNet para deteccao, SFace para reconhecimento)
    # Esses modelos sao pequenos e portateis
    model_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "models")
    if not os.path.exists(model_dir): os.makedirs(model_dir)
    
    face_det_model = os.path.join(model_dir, "face_detection_yunet_2023mar.onnx")
    face_rec_model = os.path.join(model_dir, "face_recognition_sface_2021dec.onnx")
    
    # URLs oficiais do OpenCV Zoo
    url_det = "https://github.com/opencv/opencv_zoo/raw/main/models/face_detection_yunet/face_detection_yunet_2023mar.onnx"
    url_rec = "https://github.com/opencv/opencv_zoo/raw/main/models/face_recognition_sface/face_recognition_sface_2021dec.onnx"
    
    usar_dnn = False
    try:
        baixar_modelo_se_necessario(url_det, face_det_model)
        baixar_modelo_se_necessario(url_rec, face_rec_model)
        
        if os.path.exists(face_det_model) and os.path.exists(face_rec_model):
            usar_dnn = True
            # Inicializa detectores DNN
            detector = cv2.FaceDetectorYN.create(
                face_det_model, "", (320, 320), 0.6, 0.3, 5000
            )
            recognizer = cv2.FaceRecognizerSF.create(
                face_rec_model, ""
            )
    except Exception as e:
        print(f"ERRO ao configurar modelos DNN: {e}")

    if not usar_dnn:
        print(">> Python Vision: Usando Haar Cascade como fallback (menos preciso)...")
        face_cascade = cv2.CascadeClassifier(cv2.data.haarcascades + 'haarcascade_frontalface_default.xml')

    print(f">> Python Vision: Carregando referencia: {ref_img_path}")
    
    # 1. Processa Imagem de Referencia
    ref_img = cv2.imread(ref_img_path)
    if ref_img is None:
        print("ERRO: Nao foi possivel ler a imagem de referencia.")
        return

    ref_feat = None
    
    if usar_dnn:
        # Detecta rosto na referencia
        h, w, _ = ref_img.shape
        detector.setInputSize((w, h))
        _, faces = detector.detect(ref_img)
        
        if faces is not None:
            # Alinha e extrai features do primeiro rosto
            face_align = recognizer.alignCrop(ref_img, faces[0])
            ref_feat = recognizer.feature(face_align)
        else:
            print("AVISO: Nenhum rosto detectado na imagem de referencia (DNN).")
            return
    else:
        # Fallback Haar: Apenas converte para cinza e detecta
        gray_ref = cv2.cvtColor(ref_img, cv2.COLOR_BGR2GRAY)
        faces = face_cascade.detectMultiScale(gray_ref, 1.1, 4)
        if len(faces) > 0:
            # Para Haar, usamos histograma de cor como "feature" simples
            (x, y, w, h) = faces[0]
            roi = ref_img[y:y+h, x:x+w]
            hsv_roi = cv2.cvtColor(roi, cv2.COLOR_BGR2HSV)
            ref_feat = cv2.calcHist([hsv_roi], [0, 1], None, [180, 256], [0, 180, 0, 256])
            cv2.normalize(ref_feat, ref_feat, 0, 255, cv2.NORM_MINMAX)
        else:
            print("AVISO: Nenhum rosto detectado na referencia (Haar).")
            return

    # 2. Processa Video
    cap = cv2.VideoCapture(video_path)
    if not cap.isOpened():
        print("ERRO: Nao foi possivel abrir o video.")
        return

    fps = cap.get(cv2.CAP_PROP_FPS)
    total_frames = int(cap.get(cv2.CAP_PROP_FRAME_COUNT))
    duration = total_frames / fps
    
    print(f">> Python Vision: Video de {duration:.1f}s. Processando...")

    timestamps_found = []
    frame_count = 0
    process_count = 0
    
    while True:
        ret, frame = cap.read()
        if not ret: break
        
        if frame_count % frame_skip == 0:
            # Reduz frame para velocidade
            small_frame = cv2.resize(frame, (0, 0), fx=0.5, fy=0.5)
            h, w, _ = small_frame.shape
            
            encontrou = False
            
            if usar_dnn:
                detector.setInputSize((w, h))
                _, faces = detector.detect(small_frame)
                
                if faces is not None:
                    for face in faces:
                        # Alinha e extrai features
                        face_align = recognizer.alignCrop(small_frame, face)
                        feat = recognizer.feature(face_align)
                        
                        # Compara (Cosseno Similarity)
                        score = recognizer.match(ref_feat, feat, cv2.FaceRecognizerSF_FR_COSINE)
                        
                        # Limiar recomendado para SFace Cosine é ~0.363
                        if score >= 0.363:
                            encontrou = True
                            break
            else:
                # Fallback Haar + Histograma
                gray = cv2.cvtColor(small_frame, cv2.COLOR_BGR2GRAY)
                faces = face_cascade.detectMultiScale(gray, 1.1, 4)
                
                for (x, y, fw, fh) in faces:
                    roi = small_frame[y:y+fh, x:x+fw]
                    hsv_roi = cv2.cvtColor(roi, cv2.COLOR_BGR2HSV)
                    curr_hist = cv2.calcHist([hsv_roi], [0, 1], None, [180, 256], [0, 180, 0, 256])
                    cv2.normalize(curr_hist, curr_hist, 0, 255, cv2.NORM_MINMAX)
                    
                    # Comparacao de histograma (Correlation)
                    score = cv2.compareHist(ref_feat, curr_hist, cv2.HISTCMP_CORREL)
                    
                    if score > 0.5: # Limiar empirico
                        encontrou = True
                        break

            if encontrou:
                timestamps_found.append(frame_count / fps)
            
            process_count += 1
            if process_count % 50 == 0:
                print(f"   ... {int((frame_count/total_frames)*100)}%")

        frame_count += 1

    cap.release()

    # 3. Agrupa e Salva
    if not timestamps_found:
        print(">> Python Vision: Personagem nao encontrado.")
        return

    segments = []
    gap_tolerance = 2.0
    start_seg = timestamps_found[0]
    last_time = timestamps_found[0]
    
    for t in timestamps_found[1:]:
        if t - last_time <= gap_tolerance:
            last_time = t
        else:
            segments.append((start_seg, last_time))
            start_seg = t
            last_time = t
    segments.append((start_seg, last_time))

    with open(output_file, "w") as f:
        for start, end in segments:
            s = max(0.0, start - 0.5)
            e = min(duration, end + 0.5)
            if (e - s) > 1.0:
                f.write(f"{s:.2f}|{e:.2f}\n")
                print(f"   -> Segmento: {s:.2f}s - {e:.2f}s")

def main():
    if len(sys.argv) < 4:
        print("Uso: python detect_faces.py <video> <ref_img> <output_txt> [frame_skip]")
    else:
        vid = sys.argv[1]
        img = sys.argv[2]
        out = sys.argv[3]
        skip = int(sys.argv[4]) if len(sys.argv) > 4 else 10
        detectar_trechos(vid, img, out, skip)